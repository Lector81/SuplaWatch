#include "tts.h"
#include "config.h"
#include "eventlog.h"
#include "groq_tls.h"
#include "http_body.h"
#include "storage.h"
#include "tts_name.h"
#include "audio.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <SD.h>

static const size_t MAX_MP3 = 224 * 1024;      // ok. 19 s

bool ttsReady() {
  CfgLock lock;
  return (cfg.tts == TTS_AZURE && cfg.azKey.length() >= 16 && cfg.azRegion.length()) || (cfg.tts == TTS_ELEVEN && cfg.elKey.length() >= 16);
}

// ---- miejsce zapisu: karta SD (gdy wybrana i dostepna) albo pamiec urzadzenia ----
static bool sdBroken = false;      // karta nie przyjela zapisu - do ponownego zamontowania uzywamy pamieci urzadzenia
void ttsSdReset() { sdBroken = false; }

static bool useSd() { return cfg.ttsSd && !sdBroken && audioSdReady(); }

static String pathOf(const char *text, bool sd) {
  CfgLock lock;
  uint64_t h = ttsHash(cfg.tts == TTS_AZURE ? "az" : "el", cfg.tts == TTS_AZURE ? cfg.azVoice.c_str() : cfg.elVoice.c_str(), text);
  char b[80];
  if (sd) ttsSdName(h, text, b, sizeof(b));
  else ttsFlashName(h, b, sizeof(b));
  return String(b);
}

bool ttsCached(const char *text) {
  if (useSd()) return SD.exists(pathOf(text, true));
  return storageReady() && LittleFS.exists(pathOf(text, false));
}

static File openFrom(fs::FS &fs, const String &path) {
  if (!fs.exists(path)) return File();
  File f = fs.open(path, "r");
  return f && f.size() && f.size() <= MAX_MP3 ? f : File();
}

File ttsOpen(const char *text) {
  File f = useSd() ? openFrom(SD, pathOf(text, true)) : File();
  if (!f && storageReady()) f = openFrom(LittleFS, pathOf(text, false));   // nagranie sprzed zmiany miejsca zapisu
  return f;
}

void ttsForget(const char *text) {
  String p = pathOf(text, true);
  if (useSd() && SD.exists(p)) SD.remove(p);
  p = pathOf(text, false);
  if (storageReady() && LittleFS.exists(p)) LittleFS.remove(p);
}

static void makeRoom() {   // tylko pamiec urzadzenia (karty nigdy nie czyscimy); historia temperatury zostaje
  if (LittleFS.totalBytes() - LittleFS.usedBytes() > MAX_MP3 + 32 * 1024) return;
  logf("tts: pamiec komunikatow pelna, usuwam nagrania");
  for (;;) {
    String victim;
    File dir = LittleFS.open("/");
    for (File f = dir.openNextFile(); f && !victim.length(); f = dir.openNextFile())
      if (String(f.name()).endsWith(".mp3")) victim = f.name();
    dir.close();
    if (!victim.length()) return;
    if (!victim.startsWith("/")) victim = "/" + victim;
    if (!LittleFS.remove(victim)) return;
  }
}

static String escaped(const char *s, bool xml) {
  String o;
  for (; *s; s++) {
    char c = *s;
    if ((uint8_t)c < 0x20) o += ' ';
    else if (xml && c == '&') o += "&amp;";
    else if (xml && c == '<') o += "&lt;";
    else if (xml && c == '>') o += "&gt;";
    else if (!xml && (c == '"' || c == '\\')) { o += '\\'; o += c; }
    else o += c;
  }
  return o;
}

struct Rx { File *f; HttpBody *h; size_t n; String msg; bool failed; };
static bool onBody(const uint8_t *d, int n, void *c) {
  Rx *r = (Rx *)c;
  if (r->h->status != 200) {     // tresc bledu do dziennika
    for (int i = 0; i < n && r->msg.length() < 90; i++) r->msg += d[i] >= 0x20 ? (char)d[i] : ' ';
    return true;
  }
  r->n += n;
  if (r->n > MAX_MP3) return false;
  r->failed = r->f->write(d, n) != (size_t)n;
  return !r->failed;
}

bool ttsFetch(const char *text, String &err) {
  if (!ttsReady()) { err = "synteza mowy nie jest skonfigurowana"; return false; }
  if (WiFi.status() != WL_CONNECTED) { err = "brak Wi-Fi"; return false; }
  bool sd = useSd();
  if (sd && !SD.exists("/tts") && !SD.mkdir("/tts")) {
    logf("tts: karta SD nie przyjmuje zapisu, uzywam pamieci urzadzenia");
    sdBroken = true;
    sd = false;
  }
  if (!sd) {
    if (!storageReady()) { err = "brak pamieci na komunikaty"; return false; }
    makeRoom();
  }
  fs::FS &fs = sd ? (fs::FS &)SD : (fs::FS &)LittleFS;
  const char *tmp = sd ? "/tts/tmp.mp3" : "/tmp.mp3";

  String host, req, body, p;
  {
  CfgLock lock;   // adres, klucz i nazwa pliku z tej samej wersji ustawien
  p = pathOf(text, sd);
  if (cfg.tts == TTS_AZURE) {
    host = cfg.azRegion + ".tts.speech.microsoft.com";
    body = "<speak version='1.0' xml:lang='pl-PL'><voice name='" + cfg.azVoice + "'>" + escaped(text, true) + "</voice></speak>";
    req = "POST /cognitiveservices/v1 HTTP/1.1\r\nOcp-Apim-Subscription-Key: " + cfg.azKey +
          "\r\nContent-Type: application/ssml+xml\r\nX-Microsoft-OutputFormat: audio-24khz-96kbitrate-mono-mp3\r\n";
  } else {
    host = "api.elevenlabs.io";
    body = "{\"text\":\"" + escaped(text, false) + "\",\"model_id\":\"eleven_multilingual_v2\"}";
    req = "POST /v1/text-to-speech/" + cfg.elVoice + "?output_format=mp3_44100_64 HTTP/1.1\r\nxi-api-key: " + cfg.elKey + "\r\nContent-Type: application/json\r\n";
  }
  }
  req += "Host: " + host + "\r\nUser-Agent: SuplaWatch\r\nContent-Length: " + String(body.length()) + "\r\nConnection: close\r\n\r\n";

  uint32_t t0 = millis();
  GroqTls c;
  if (!c.connect(host.c_str(), 443)) { err = "brak polaczenia z " + host + " (blad " + String(c.lastError()) + ")"; return false; }
  if (!c.print(req) || !c.print(body) || !c.flush()) { err = "blad wysylania"; return false; }
  File f = fs.open(tmp, "w");
  if (!f) { sdBroken |= sd; err = sd ? "blad zapisu na karcie SD" : "blad zapisu"; return false; }
  HttpBody h;
  Rx rx = {&f, &h, 0, "", false};
  uint8_t buf[512];
  int n;
  bool ok = true;
  while (ok && !h.done() && millis() - t0 < 25000 && (n = c.read(buf, sizeof(buf))) > 0) ok = h.feed(buf, n, onBody, &rx);
  c.stop();
  f.close();
  ok = ok && h.endOk() && h.status == 200 && rx.n > 500;
  if (!ok) {
    fs.remove(tmp);
    if (rx.failed) { sdBroken |= sd; err = sd ? "blad zapisu na karcie SD" : "blad zapisu"; return false; }
    if (h.status == 401) err = "klucz lub region odrzucony (401)";
    else if (h.status == 429) err = "przekroczony limit uslugi (429)";
    else if (h.status && h.status != 200) err = "odpowiedz " + String(h.status) + ": " + rx.msg;
    else err = "niepelna odpowiedz";
    return false;
  }
  if (fs.exists(p)) fs.remove(p);
  if (!fs.rename(tmp, p)) { sdBroken |= sd; err = sd ? "blad zapisu na karcie SD" : "blad zapisu"; return false; }
  logf("tts: pobrano %u B w %lu ms (%s): %s", (unsigned)rx.n, (unsigned long)(millis() - t0), sd ? "SD" : "flash", text);
  return true;
}
