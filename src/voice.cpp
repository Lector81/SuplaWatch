#include "voice.h"
#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "supla_api.h"
#include "voice_match.h"
#include "voice_alarm.h"
#include "weather.h"
#include "weather_say.h"
#include "place_find.h"
#include "alarms.h"
#include "ota.h"
#include <WiFi.h>
#include "groq_tls.h"

static const int FRAME = 512;                       // 32 ms przy 16 kHz
static const int RATE = 16000;
static const int PREROLL_FRAMES = 10;               // 320 ms przed wykryciem mowy
static const int TOTAL_SAMPLES = RATE * 7;          // stala dlugosc wysylanego nagrania: 7 s (reszta uzupelniana cisza)
static const int MIN_VOICED_MS = 900;               // krotszy dzwiek (suma glosnych ramek) uznajemy za szum i nie wysylamy do konca
static const int SEND_PREROLL = 6;                  // ile ostatnich ramek sprzed wykrycia wysylamy od razu (6 x 32 ms)
static const int GAIN = 3;                          // stale wzmocnienie nagrania
static const int HANGOVER_FRAMES = 22;              // ok. 700 ms ciszy konczy komende
static const uint32_t CONN_MAX_AGE_MS = 45000;     // wyprzedzajace polaczenie TLS odnawiane co 45 s (Groq)
static const uint32_t CONN_MAX_AGE_LOCAL_MS = 25000; // to samo dla wlasnego serwera w sieci lokalnej

static float noiseFloor = 15.0f;
static char statusText[96] = "start";
static char lastHeard[96] = "";
static char lastResult[96] = "";
static char noticeBuf[96] = "";
static volatile uint32_t noticeSeq = 0, noticeTaken = 0;
static uint32_t reqTimes[15] = {0};
static int reqIdx = 0;

static void setStatus(const char *s) { snprintf(statusText, sizeof(statusText), "%s", s); }

static void postNotice(const String &s) {
  snprintf(noticeBuf, sizeof(noticeBuf), "%s", s.c_str());
  noticeSeq = noticeSeq + 1;
}

bool voiceNoticeTake(String &out) {
  if (noticeSeq == noticeTaken) return false;
  noticeTaken = noticeSeq;
  out = String(noticeBuf);
  return true;
}

String voiceStatus() {
  String s = statusText;
  if (lastHeard[0]) s += String(", ostatnio uslyszano: \"") + lastHeard + "\"";
  if (lastResult[0]) s += String(" -> ") + lastResult;
  return s;
}

// ---------------- Rozpoznawanie mowy: Groq Whisper ----------------
static void le32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

static String jsonText(const String &resp) {
  int i = resp.indexOf("\"text\"");
  if (i < 0) return "";
  i = resp.indexOf('"', resp.indexOf(':', i) + 1);
  if (i < 0) return "";
  String out;
  for (i++; i < (int)resp.length(); i++) {
    char c = resp[i];
    if (c == '"') break;
    if (c == '\\' && i + 1 < (int)resp.length()) {
      char n = resp[++i];
      if (n == 'n' || n == 't') out += ' ';
      else if (n == 'u' && i + 4 < (int)resp.length()) {
        uint32_t cp = strtoul(resp.substring(i + 1, i + 5).c_str(), nullptr, 16);
        i += 4;
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
      } else out += n;
    } else out += c;
  }
  return out;
}

static int16_t ring[PREROLL_FRAMES][FRAME];
static int ringPos = 0;

static float frameRms(const int16_t *mono) {
  double sum = 0, sumsq = 0;
  for (int i = 0; i < FRAME; i++) { sum += mono[i]; sumsq += (double)mono[i] * mono[i]; }
  double mean = sum / FRAME;
  return sqrtf(max(0.0, sumsq / FRAME - mean * mean));
}

// ---------------- Polaczenie z Groq (otwierane z wyprzedzeniem, wysylanie strumieniowe) ----------------
static GroqTls *conn = nullptr;

// Wlasny serwer rozpoznawania mowy (HTTP w sieci lokalnej) zamiast Groq
static bool useLocalStt() { return cfg.sttUrl.length() > 0; }
static bool parseSttUrl(String &host, uint16_t &port) {
  CfgLock lock;
  String u = cfg.sttUrl;
  if (u.startsWith("http://")) u = u.substring(7);
  else if (u.startsWith("https://")) return false;   // TLS do wlasnego serwera nieobslugiwane
  int slash = u.indexOf('/');
  if (slash >= 0) u = u.substring(0, slash);
  int colon = u.indexOf(':');
  host = colon >= 0 ? u.substring(0, colon) : u;
  port = colon >= 0 ? (uint16_t)u.substring(colon + 1).toInt() : 80;
  return host.length() > 0 && port > 0;
}
static uint32_t connAt = 0, retryAt = 0;
static uint32_t connGen = 0;   // wersja ustawien, z ktora otwarto polaczenie

// Rezerwa pamieci: po rozlaczeniu od razu zajmujemy zwolniony obszar, zeby inne zadania go nie rozdrobnily.
// Tuz przed nowym polaczeniem TLS oddajemy go (TLS potrzebuje ok. 40 KB, w tym dwa bufory po ok. 16 KB w jednym kawalku).
static const size_t RESERVE_BYTES = 26 * 1024;
static uint8_t *reserveBlk = nullptr;

static void freeReserve() { if (reserveBlk) { free(reserveBlk); reserveBlk = nullptr; } }
static void grabReserve() {
  if (reserveBlk) return;
  reserveBlk = (uint8_t *)malloc(RESERVE_BYTES);
  if (!reserveBlk) logf("glos: nie udalo sie zarezerwowac pamieci (najwiekszy blok %u)", (unsigned)ESP.getMaxAllocHeap());
}

static void dropConn() {
  if (conn) { conn->stop(); delete conn; conn = nullptr; }
  if (!audioBusy() && cfg.voiceOn && !useLocalStt()) grabReserve();
}

bool voiceHoldsMemory() { return conn != nullptr || reserveBlk != nullptr; }

static bool connAlive() {
  return conn && connGen == cfgGen && conn->alive() && millis() - connAt < (useLocalStt() ? CONN_MAX_AGE_LOCAL_MS : CONN_MAX_AGE_MS);
}

static bool openConn() {
  if (conn) { conn->stop(); delete conn; conn = nullptr; }
  freeReserve();
  unsigned freeBefore = ESP.getFreeHeap(), blockBefore = ESP.getMaxAllocHeap();
  conn = new GroqTls();
  bool ok, local = useLocalStt();
  connGen = cfgGen;
  if (local) {
    String host;
    uint16_t port = 0;
    ok = parseSttUrl(host, port) && conn->connectPlain(host.c_str(), port);
  } else {
    ok = conn->connect("api.groq.com", 443);
  }
  if (!ok) {
    logf("glos: polaczenie z %s nieudane (blad %d, wolna pamiec przed: %u, blok %u)", local ? "serwerem STT" : "Groq", conn ? conn->lastError() : 0, freeBefore, blockBefore);
    dropConn();   // oddaje pamiec i zaraz zajmuje ja jako rezerwe
    return false;
  }
  connAt = millis();
  logf("glos: polaczenie z %s gotowe (wolna pamiec %u -> %u, najwiekszy blok %u)", useLocalStt() ? "serwerem STT" : "Groq", freeBefore, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  return true;
}

static bool sendPcm(const int16_t *in, int n) {
  static int16_t tmp[FRAME];
  for (int i = 0; i < n; i++) tmp[i] = (int16_t)constrain((int)in[i] * GAIN, -32768, 32767);
  // Kazda ramka od razu jako osobny, maly rekord TLS: duzy rekord (16 KB) blokowalby wysylanie, a wtedy mikrofon gubilby dzwiek
  return conn->write((const uint8_t *)tmp, n * 2) && conn->flush();
}

static uint32_t blockedUntilMs = 0;   // pauza po odmowie Groq (limit zapytan)
static bool blocked() {                // zeruje pauze po czasie (inaczej po 25 dniach pracy wlaczylaby sie sama)
  if (blockedUntilMs && (int32_t)(blockedUntilMs - millis()) <= 0) blockedUntilMs = 0;
  return blockedUntilMs != 0;
}
static uint32_t reqCount = 0;         // zapytania wyslane od startu panelu

static String headerValue(const String &resp, const char *name) {
  int end = resp.indexOf("\r\n\r\n");
  String head = end > 0 ? resp.substring(0, end) : resp;
  head.toLowerCase();
  String key = String("\r\n") + name + ":";
  int i = head.indexOf(key);
  if (i < 0) return "";
  int e = head.indexOf("\r\n", i + 2);
  String v = head.substring(i + key.length(), e < 0 ? head.length() : e);
  v.trim();
  return v;
}

static String errorMessage(const String &resp) {   // pole "message" z odpowiedzi JSON z bledem
  int i = resp.indexOf("\"message\"");
  if (i < 0) return "";
  i = resp.indexOf('"', resp.indexOf(':', i) + 1);
  if (i < 0) return "";
  int e = resp.indexOf('"', i + 1);
  return e < 0 ? "" : resp.substring(i + 1, e);
}

static String readResponse(String &err) {
  String resp;
  uint32_t t0 = millis();
  uint8_t rb[256];
  int rn;
  while (millis() - t0 < 40000 && (rn = conn->read(rb, sizeof(rb))) > 0)
    for (int i = 0; i < rn; i++) resp += (char)rb[i];
  if (!resp.startsWith("HTTP/1.1 200")) {
    int code = resp.length() > 12 ? resp.substring(9, 12).toInt() : 0;
    if (code == 401) err = useLocalStt() ? "serwer STT odrzucil haslo (401)" : "klucz Groq odrzucony (401) - sprawdz klucz w konfiguracji";
    else if (code == 429) {
      int ra = headerValue(resp, "retry-after").toInt();
      if (ra <= 0) ra = 60;
      if (ra > 3600) ra = 3600;
      blockedUntilMs = millis() + (uint32_t)ra * 1000UL;
      String m = errorMessage(resp);
      logf("glos: Groq 429: retry-after %d s, pozostalo zapytan %s z %s, tokenow %s z %s, sekund audio %s, komunikat: %s", ra,
           headerValue(resp, "x-ratelimit-remaining-requests").c_str(), headerValue(resp, "x-ratelimit-limit-requests").c_str(),
           headerValue(resp, "x-ratelimit-remaining-tokens").c_str(), headerValue(resp, "x-ratelimit-limit-tokens").c_str(),
           headerValue(resp, "x-ratelimit-remaining-audio-seconds").c_str(), m.c_str());
      err = "limit Groq (429), pauza " + String(ra) + " s: " + m.substring(0, 80);
    }
    else if (code == 0) err = "brak odpowiedzi serwera";
    else err = "odpowiedz serwera: " + String(code);
    return "";
  }
  return jsonText(resp);
}

// Budzik i przypomnienie: rozumie to zadanie glosu, a lista budzikow zmienia sie w zadaniu loop (alarms.cpp)
static VoiceAlarm alarmBox;
static volatile bool alarmNew = false;
bool voiceAlarmTake(VoiceAlarm &out) {
  if (!alarmNew) return false;
  out = alarmBox;
  alarmNew = false;
  return true;
}

// true = zdanie bylo o budziku lub przypomnieniu. Sprawdzane przed kanalami: "przypomnij za 10 minut: zamknij brame" nie moze zamknac bramy.
static bool handleAlarm(const String &text) {
  time_t now;
  bool clock = alarmsClock(now);
  VoiceAlarm va = voiceAlarmParse(text.c_str(), now);
  if (va.cmd == VA_NONE) return false;
  const char *kind = va.a.reminder ? "przypomnienie" : "budzik";
  char when[140] = "";
  if (va.cmd == VA_SET) alarmWhen(va.a, now, when, sizeof(when));
  const char *err = !clock ? "panel nie zna jeszcze godziny" : va.cmd == VA_NO_TIME ? "podaj godzinę, np. o 7:30" : va.cmd == VA_PAST ? "ten termin już minął" : nullptr;
  logf("glos: %s: %s %s \"%s\"", kind, err ? err : va.cmd == VA_CANCEL ? "wylacz" : when, cfg.voiceTest ? "(test)" : "", va.a.text);
  if (err || cfg.voiceTest) {
    snprintf(lastResult, sizeof(lastResult), "%s: %s", kind, err ? err : "TEST (nie wykonano)");
    postNotice(err ? String("Głos: ") + err : String("TEST głos: ") + kind + " " + (va.cmd == VA_CANCEL ? "wyłącz" : when));
    audioBeep(err ? 400 : 1200);
    return true;
  }
  snprintf(lastResult, sizeof(lastResult), "%s %s", kind, va.cmd == VA_CANCEL ? "wylacz" : when);
  if (!alarmNew) { alarmBox = va; alarmNew = true; }
  return true;
}

static void handleText(String text, uint32_t dt) {
  CfgLock lock;   // dopasowanie i wyslanie komendy na tej samej wersji listy kanalow
  text.trim();
  String heardAscii = voiceNormalize(text);
  heardAscii.trim();
  snprintf(lastHeard, sizeof(lastHeard), "%.90s", heardAscii.c_str());
  VoiceMatch m = voiceMatch(text);
  if (m.wake && handleAlarm(text)) return;
  if (m.wake && m.result != VM_OK) {
    time_t now = time(nullptr);
    struct tm tmv;
    localtime_r(&now, &tmv);
    int q = weatherQuestion(heardAscii.c_str(), tmv.tm_wday);
    if (q != WQ_NONE) {
      Place place;
      std::string rest;
      PlaceResult pr = placeFind(heardAscii.c_str(), place, rest);
      q = pr == PLACE_UNKNOWN ? (int)WQ_WHERE : weatherQuestion(rest.c_str(), tmv.tm_wday);
      logf("glos: \"%s\" (%lu ms) -> pytanie o pogode (%d) %s", text.c_str(), (unsigned long)dt, q, place.name.c_str());
      snprintf(lastResult, sizeof(lastResult), "pytanie o pogode");
      audioBeep(1200);
      weatherAsk(q, pr == PLACE_OK ? &place : nullptr);
      return;
    }
  }
  char label[64] = "";
  if (m.result == VM_OK) {
    if (m.op == OP_BOTH) snprintf(label, sizeof(label), "otwórz obie bramy");
    else {
      SuplaUsed u;
      suplaUsedGet(m.used, u);
      snprintf(label, sizeof(label), "%.40s - %s", u.name, chanOpLabel(u.func, m.op));
    }
  }
  logf("glos: \"%s\" (%lu ms, wolna pamiec %u) -> %s", text.c_str(), (unsigned long)dt, (unsigned)ESP.getFreeHeap(),
       !m.wake ? "bez slowa wywolawczego" : m.result == VM_OK ? label : m.result == VM_AMBIGUOUS ? "niejednoznaczne" : "nie rozumiem");
  if (!m.wake) { snprintf(lastResult, sizeof(lastResult), "ignoruje (brak slowa wywolawczego)"); return; }
  if (m.result == VM_OK) {
    if (cfg.voiceTest) {
      logf("glos: TRYB TESTOWY - nie wysylam komendy: %s", label);
      snprintf(lastResult, sizeof(lastResult), "TEST (nie wykonano): %s", label);
      postNotice(String("TEST głos: ") + label);
      audioBeep(1200);
      return;
    }
    suplaSend(m.op, m.used);
    snprintf(lastResult, sizeof(lastResult), "%s", label);
    postNotice(String("Głos: ") + label);
    audioBeep(1200);
  } else {
    bool amb = m.result == VM_AMBIGUOUS;
    snprintf(lastResult, sizeof(lastResult), amb ? "niejednoznaczne" : "nie rozumiem");
    postNotice(String("Głos: ") + (amb ? "niejednoznaczne: " : "nie rozumiem: ") + heardAscii.substring(0, 36));
    audioBeep(400);
  }
}

// Wysyla jedna komende: naglowki od razu, potem dzwiek na biezaco z mikrofonu (bez bufora nagrania).
// Dlugosc ciala jest stala (TOTAL_SAMPLES) - jesli komenda jest krotsza, reszte uzupelnia cisza.
static void streamUtterance(const int16_t *preroll, int prerollStart, const int16_t *firstUnused, float thr) {
  (void)firstUnused;
  const String B = "----gatepanel7d3a91";
  String prompt, hostHdr = "api.groq.com", auth;
  {
    // klucz musi pasowac do otwartego polaczenia - po zmianie ustawien lacze sie od nowa
    CfgLock lock;
    if (connGen != cfgGen) { dropConn(); return; }
    prompt = voicePrompt(400);   // Whisper przyjmuje ok. 224 tokeny podpowiedzi
    auth = cfg.groqKey;
    if (useLocalStt()) {
      String h;
      uint16_t p = 0;
      parseSttUrl(h, p);
      hostHdr = h + ":" + String((int)p);
      auth = cfg.sttToken;
    }
  }
  String head;
  auto field = [&](const char *name, const String &val) {
    head += "--" + B + "\r\nContent-Disposition: form-data; name=\"" + name + "\"\r\n\r\n" + val + "\r\n";
  };
  field("model", "whisper-large-v3-turbo");
  field("language", "pl");
  field("response_format", "json");
  field("temperature", "0");
  field("prompt", prompt);
  head += "--" + B + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"cmd.wav\"\r\nContent-Type: audio/wav\r\n\r\n";
  String tail = "\r\n--" + B + "--\r\n";
  const uint32_t dataLen = TOTAL_SAMPLES * 2;

  uint8_t w[44];
  memcpy(w, "RIFF", 4); le32(w + 4, 36 + dataLen); memcpy(w + 8, "WAVEfmt ", 8);
  le32(w + 16, 16); w[20] = 1; w[21] = 0; w[22] = 1; w[23] = 0;
  le32(w + 24, RATE); le32(w + 28, RATE * 2); w[32] = 2; w[33] = 0; w[34] = 16; w[35] = 0;
  memcpy(w + 36, "data", 4); le32(w + 40, dataLen);

  setStatus("slysze mowe");
  uint32_t t0 = millis();
  conn->print("POST /openai/v1/audio/transcriptions HTTP/1.1\r\nHost: " + hostHdr + "\r\n");
  if (auth.length()) conn->print("Authorization: Bearer " + auth + "\r\n");
  conn->print("Content-Type: multipart/form-data; boundary=" + B + "\r\n");
  conn->print("Content-Length: " + String(head.length() + 44 + dataLen + tail.length()) + "\r\nConnection: close\r\n\r\n");
  conn->print(head);
  bool ok = conn->write(w, 44);

  int sent = 0, voiced = 0;
  for (int k = PREROLL_FRAMES - SEND_PREROLL; k < PREROLL_FRAMES && ok; k++) {
    const int16_t *pf = preroll + ((prerollStart + k) % PREROLL_FRAMES) * FRAME;
    if (frameRms(pf) >= thr) voiced++;
    ok = sendPcm(pf, FRAME);
    sent += FRAME;
  }
  static int16_t fr[FRAME];
  int quiet = 0;
  while (ok && sent + FRAME <= TOTAL_SAMPLES) {
    if (!audioReadMic16k(fr)) break;
    ok = sendPcm(fr, FRAME);
    sent += FRAME;
    float r = frameRms(fr);
    if (r >= thr) voiced++;
    if (r < thr * 0.6f) quiet++; else quiet = 0;
    if (quiet >= HANGOVER_FRAMES) break;
  }
  if (ok && voiced * 32 < MIN_VOICED_MS) {
    // krotki halas (stuk, klasniecie, jedno slowo): konczymy bez wyslania reszty, serwer nie dostanie pelnego zapytania
    logf("glos: za krotki dzwiek (%d ms mowy) - przerywam wysylanie", voiced * 32);
    snprintf(lastResult, sizeof(lastResult), "pominieto krotki dzwiek (%d ms)", voiced * 32);
    dropConn();
    reqIdx = (reqIdx + 14) % 15;   // nie liczymy tego do limitu zapytan
    reqTimes[reqIdx] = 0;
    if (reqCount) reqCount--;
    return;
  }
  memset(fr, 0, sizeof(fr));
  while (ok && sent < TOTAL_SAMPLES) {
    int n = min(FRAME, TOTAL_SAMPLES - sent);
    ok = conn->write((const uint8_t *)fr, n * 2);
    sent += n;
  }
  if (ok) ok = conn->print(tail) && conn->flush();
  if (!ok) {
    logf("glos: blad wysylania nagrania");
    snprintf(lastResult, sizeof(lastResult), "blad wysylania");
    dropConn();
    return;
  }
  setStatus("rozpoznaje...");
  String err;
  String text = readResponse(err);
  uint32_t dt = millis() - t0;
  dropConn();   // polaczenie jednorazowe (Connection: close) - nowe otworzymy w stanie spoczynku
  if (err.length()) {
    logf("glos: blad rozpoznawania: %s", err.c_str());
    snprintf(lastResult, sizeof(lastResult), "blad: %.70s", err.c_str());
    return;
  }
  handleText(text, dt);
}

// ---------------- Nasluch ----------------
static bool voiceRunnable(const char *&why) {
  if (!cfg.voiceOn) { why = "wylaczone w konfiguracji"; return false; }
  if (!useLocalStt() && cfg.groqKey.length() < 20) { why = "brak klucza Groq lub adresu wlasnego serwera"; return false; }
  if (otaActive()) { why = "aktualizacja programu"; return false; }
  if (WiFi.status() != WL_CONNECTED || WiFi.getMode() != WIFI_MODE_STA) { why = "czeka na Wi-Fi"; return false; }
  if (suplaStatus.link != SL_OK) { why = "czeka na polaczenie z SUPLA"; return false; }
  if (!configHasChannels()) { why = "wybierz kanaly w konfiguracji"; return false; }
  return true;
}

static bool rateAllowed() {
  uint32_t now = millis();
  if (blocked()) {
    logf("glos: pauza po limicie Groq, jeszcze %lu s - pomijam nagranie", (unsigned long)((blockedUntilMs - now) / 1000));
    return false;
  }
  if (reqTimes[(reqIdx + 14) % 15] && now - reqTimes[(reqIdx + 14) % 15] < 2500) return false;   // min. 2,5 s miedzy zapytaniami
  if (reqTimes[reqIdx] && now - reqTimes[reqIdx] < 60000) return false;                         // maks. 15 zapytan na minute
  reqTimes[reqIdx] = now;
  reqIdx = (reqIdx + 1) % 15;
  reqCount++;
  logf("glos: zapytanie do Groq nr %u od startu", (unsigned)reqCount);
  return true;
}

static void voiceTask(void *) {
  static int16_t mono[FRAME];
  int loud = 0;
  bool wasRunnable = false;
  uint32_t gen = cfgGen;
  for (;;) {
    if (gen != cfgGen) {   // zmieniono ustawienia bez restartu
      gen = cfgGen;
      dropConn();
      freeReserve();
      retryAt = blockedUntilMs = 0;
      loud = 0;
    }
    const char *why = "";
    if (!voiceRunnable(why)) {
      setStatus(why);
      wasRunnable = false;
      dropConn();
      freeReserve();
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    if (!wasRunnable) {
      wasRunnable = true;
      loud = 0;
      logf("glos: start (wolna pamiec %u, najwiekszy blok %u)", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
    }
    // pauza po odmowie Groq (limit): nic nie wysylamy, nie trzymamy pamieci na polaczenie i nie spamujemy logu
    if (blocked()) {
      char sb[64];
      snprintf(sb, sizeof(sb), "pauza po limicie Groq, jeszcze %lu s", (unsigned long)((blockedUntilMs - millis()) / 1000));
      setStatus(sb);
      if (conn || reserveBlk) { dropConn(); freeReserve(); }
      loud = 0;
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (audioBusy() && (conn || reserveBlk)) { dropConn(); freeReserve(); }   // odtwarzanie komunikatu potrzebuje pamieci
    // wyprzedzajace polaczenie z Groq: gotowe, zanim padnie komenda
    if (!connAlive() && !audioBusy() && millis() >= retryAt) {
      setStatus("laczy z Groq...");
      if (!openConn()) retryAt = millis() + 20000;
      for (int i = 0; i < 4; i++) audioReadMic16k(mono);
      loud = 0;
    }
    if (!audioReadMic16k(mono)) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    if (connAlive()) setStatus("nasluchuje");
    if (audioBusy()) { loud = 0; continue; }   // glosnik gra - nie nasluchujemy wlasnego komunikatu

    float rms = frameRms(mono);
    float thr = max(80.0f, noiseFloor * 4.0f);
    memcpy(ring[ringPos], mono, sizeof(mono));
    ringPos = (ringPos + 1) % PREROLL_FRAMES;
    if (rms < thr) { noiseFloor = noiseFloor * 0.98f + rms * 0.02f; loud = 0; }
    else loud++;
    if (loud < 3) continue;
    loud = 0;
    if (!connAlive()) continue;           // brak gotowego polaczenia - komenda przepada (log w openConn)
    if (!rateAllowed()) { logf("glos: pomijam nagranie (limit zapytan)"); continue; }

    streamUtterance(&ring[0][0], ringPos, nullptr, thr);
    for (int i = 0; i < 12; i++) audioReadMic16k(mono);
  }
}

void voiceBegin() {
  xTaskCreate(voiceTask, "voice", 10240, nullptr, 1, nullptr);
}
