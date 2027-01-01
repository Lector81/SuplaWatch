#include <Arduino.h>
// Supla Watch - panel dotykowy i glosowy SUPLA dla Waveshare ESP32-C6-Touch-LCD-1.83
// - lista wybranych kanalow SUPLA ze stanem na zywo, przytrzymanie palca steruje kanalem
// - komendy glosowe, mowione komunikaty przy zmianie stanu kanalow
// - konfiguracja przez strone WWW (nic nie jest wpisane na stale)

#include <WiFi.h>
#include <esp_wifi.h>
#include <time.h>
#include "config.h"
#include "eventlog.h"
#include "supla_api.h"
#include "ui.h"
#include "touch.h"
#include "webui.h"
#include "audio.h"
#include "alarms.h"
#include "tts.h"
#include "storage.h"
#include "history.h"
#include "ota.h"
#include "version.h"
#include "voice.h"
#include "weather.h"
#include "printer.h"
#include "weather_say.h"
#include "greeting.h"
#include "openwarn.h"
#include <esp_timer.h>

static const int BOOT_BTN = 9;                       // wcisniety = stan niski
static const uint32_t PASS_RESET_MS = 10000;         // przytrzymanie BOOT odblokowujace nadanie nowego hasla
static const uint32_t ERASE_MS = 20000;              // przytrzymanie BOOT kasujace wszystko

static bool apMode = false;
static bool everConnected = false;                   // od startu bylo juz polaczenie z SUPLA
static bool eraseNow = false;
static uint32_t bootDownAt = 0;                      // 0 = klawisz puszczony

static String clockText() {
  time_t t = time(nullptr);
  if (t < 1700000000) return "";
  struct tm tmv;
  char buf[8];
  localtime_r(&t, &tmv);
  strftime(buf, sizeof(buf), "%H:%M", &tmv);
  return String(buf);
}

static void setNotice(const String &msg) {
  logf("komunikat: %s", msg.c_str());
  uiToast(msg);
}

static void render();

static String htmlEsc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"' || c == '\'') o += "&quot;";
    else o += c;
  }
  return o;
}

static void startPortal(bool keepStation) {
  char name[28];
  uint32_t id = (uint32_t)(ESP.getEfuseMac() >> 24);
  snprintf(name, sizeof(name), "SuplaWatch-%04X", (unsigned)(id & 0xFFFF));
  WiFi.mode(keepStation ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(name);  // siec otwarta, wylacznie do konfiguracji
  apMode = true;
  logf("portal konfiguracyjny: siec %s, 192.168.4.1", name);
}

static void tuneWifi() {
  WiFi.setSleep(WIFI_PS_MIN_MODEM);
  esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);  // kanal 20 MHz zamiast 40 MHz
}

static void connectWifi() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_STA);
  tuneWifi();
  render();

  // lista sieci jako podpowiedz na stronie konfiguracji
  String opts;
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 20; i++) opts += "<option value=\"" + htmlEsc(WiFi.SSID(i)) + "\">";
  webSetScan(opts);
  WiFi.scanDelete();

  if (configHasWifi()) {
    WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 30000) { render(); delay(250); }
  }
  if (WiFi.status() == WL_CONNECTED) {
    logf("Wi-Fi polaczono: %s", WiFi.localIP().toString().c_str());
  } else {
    startPortal(configHasWifi());
  }
}

// Gdy Wi-Fi polaczy sie pozniej niz przy starcie, wylacza portal konfiguracyjny.
static void leavePortalIfConnected() {
  static uint32_t okSince = 0;
  if (!apMode) return;
  if (!configHasWifi() || WiFi.status() != WL_CONNECTED) { okSince = 0; return; }
  if (okSince == 0) okSince = millis();
  if (millis() - okSince < 5000) return;  // poczekaj, az polaczenie sie ustabilizuje
  logf("Wi-Fi polaczone (%s) - wylaczam siec konfiguracyjna", WiFi.localIP().toString().c_str());
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  tuneWifi();
  webSetPortal(false);
  apMode = false;
}

// Zdanie po zmianie stanu kanalu: wlasna tresc z konfiguracji albo automatyczna
static String speechText(int i, const SuplaUsed &u, ChanEvent prev, ChanEvent now) {
  if (now == CE_ON && cfg.ch[i].sayOn.length()) return cfg.ch[i].sayOn;
  if (now == CE_OFF && cfg.ch[i].sayOff.length()) return cfg.ch[i].sayOff;
  char t[136];
  announceText(u.func, u.name, prev, now, t, sizeof(t));
  return String(t);
}
static String sentText(const SuplaUsed &u) { return String(u.name) + ": wysłano polecenie."; }

static String stillOpenText(const SuplaUsed &u) {
  char t[136];
  announceStillOpen(u.name, t, sizeof(t));
  return String(t);
}

// Pobiera na zapas zdania, ktorych jeszcze nie ma w pamieci - po jednym, gdy panel nic nie mowi
static void prepareSpeech() {
  static int next = 0;
  static uint32_t lastTry = 0, gen = 0;
  if (gen != cfgGen) { gen = cfgGen; next = 0; }
  if (next >= cfg.chCount * 4 || millis() < 30000 || millis() - lastTry < 3000) return;
  if (!cfg.soundOn || !ttsReady() || suplaStatus.link != SL_OK || !audioIdle()) return;
  lastTry = millis();
  while (next < cfg.chCount * 4) {
    int i = next / 4, k = next % 4;
    next++;
    SuplaUsed u;
    if (!(k == 3 ? cfg.ch[i].warn : cfg.ch[i].announce) || !suplaUsedGet(i, u) || !u.known || !chanSpeaks(u.func)) continue;
    if (k == 3) {
      if (!chanWarns(u.func) || u.event == CE_NONE) continue;
      audioPrepare(stillOpenText(u).c_str());
      return;
    }
    bool noState = (u.kind == CK_GATE || u.kind == CK_LOCK) && u.event == CE_NONE;
    if (noState && k > 0) continue;
    String t = noState ? sentText(u) : k == 0 ? speechText(i, u, CE_OFF, CE_ON) : k == 1 ? speechText(i, u, CE_ON, CE_OFF) : String();
    if (t.length()) { audioPrepare(t.c_str()); return; }
  }
}

// Komunikaty: zmiana stanu kanalow, stan polaczenia, glos, wynik komend
static void notifyChanges() {
  static ChanEvent last[MAX_USED] = {CE_NONE};
  static uint32_t lastRev = 0, lastCmdSeq = 0, gen = 0;
  if (gen != cfgGen) {     // inna lista kanalow: zapamietaj stany od nowa, bez komunikatow
    gen = cfgGen;
    for (ChanEvent &e : last) e = CE_NONE;
    lastRev = suplaStatus.rev - 1;
  }

  if (suplaStatus.rev != lastRev) {
    lastRev = suplaStatus.rev;
    for (int i = 0; i < cfg.chCount; i++) {
      SuplaUsed u;
      suplaUsedGet(i, u);
      ChanEvent e = u.event;
      if (e == CE_NONE || e == last[i]) continue;
      if (last[i] != CE_NONE) {
        if (u.kind == CK_GATE || u.kind == CK_LOCK) setNotice(String(u.name) + ": " + u.state);
        if (cfg.ch[i].announce) {
          String t = speechText(i, u, last[i], e);
          if (t.length()) audioSay(t.c_str());
        }
      }
      last[i] = e;
    }
  }
  // furtka lub brama bez czujnika: o skutku nic nie wiadomo, potwierdzamy samo wyslanie polecenia
  uint32_t sent = suplaTakeSent();
  for (int i = 0; sent && i < cfg.chCount; i++) {
    SuplaUsed u;
    if ((sent >> i & 1) && cfg.ch[i].announce && suplaUsedGet(i, u)) audioSay(sentText(u).c_str());
  }

  // utrata polaczenia: komunikat przy kazdej nowej przyczynie (potem i tak wraca ekran stanu)
  static String lastDetail;
  if (suplaStatus.link == SL_OK) {
    lastDetail = "";
    if (!everConnected) { everConnected = true; configMarkSetupDone(); }
  } else if (suplaStatus.link == SL_ERROR) {
    String d = suplaLinkDetail();
    if (d != lastDetail) { lastDetail = d; setNotice("SUPLA: " + d); }
  }

  String vn;
  if (voiceNoticeTake(vn)) setNotice(vn);

  uint32_t seq = suplaStatus.cmdSeq;
  if (seq != lastCmdSeq) {
    lastCmdSeq = seq;
    setNotice(String((const char *)suplaStatus.cmdMsg));
  }
}

// ---- Ostrzezenie o otwarciu: sygnal i zdanie co minute, az do zamkniecia albo dotkniecia ekranu ----
static OpenWarn openWarn;
static uint32_t upSec() { return (uint32_t)(esp_timer_get_time() / 1000000); }

static bool quietNow() {
  time_t t = time(nullptr);
  if (!cfg.warnQuiet || t < 1700000000) return false;      // godzina jeszcze nieznana: lepiej ostrzec
  struct tm tmv;
  localtime_r(&t, &tmv);
  return inQuiet(tmv.tm_hour * 60 + tmv.tm_min, cfg.warnFrom, cfg.warnTo);
}

// ---- Powitanie, gdy wybrana roleta dojedzie do konca ----
static void greetTick() {
  static ShutterWatch watch;
  static uint32_t last = 0;
  if (millis() - last < 250) return;
  last = millis();
  time_t now = time(nullptr);
  if (!cfg.greetChan || now < 1700000000) return;      // bez godziny nie ma czego powiedziec
  int pos = suplaLevel(cfg.greetChan);
  if (!watch.feed(cfg.greetChan, pos, cfg.greetWhen, cfg.greetOnce, ymdAfter(now, 0))) return;
  logf("powitanie: roleta %s", pos < 50 ? "otwarta" : "zamknieta");
  weatherAsk(WQ_GREET);
}

static void warnTick() {
  static uint32_t last = 0, soundAt = 0;
  static int active = 0;
  uint32_t now = upSec();
  bool muted = uiWarnTouched();
  if (muted) { openWarn.mute(now, cfg.warnMin); logf("ostrzezenie wyciszone"); }
  if (!muted && millis() - last < 250) return;
  last = millis();
  int n = 0;
  for (int i = 0; i < cfg.chCount; i++) {
    SuplaUsed u;
    bool ok = suplaUsedGet(i, u) && u.known && suplaStatus.link == SL_OK && chanWarns(u.func);
    openWarn.feed(i, cfg.chCount, cfg.ch[i].id, cfg.ch[i].warn, ok ? u.event : CE_NONE, now);
    n += openWarn.active(i, now, cfg.warnMin);
  }
  if (!n && active) audioWarnStop();
  bool more = n > active;                                  // doszedl kolejny kanal: nie czekaj do nastepnej minuty
  if (more) logf("ostrzezenie: za dlugo otwarte, kanalow: %d", n);
  active = n;
  if (!n || quietNow() || alarms.ringing() >= 0) return;   // budzik ma pierwszenstwo, ostrzezenie pokaze sie po nim
  if (more) uiWake();
  if ((!more && soundAt && now - soundAt < 60) || !audioIdle()) { if (more) soundAt = 0; return; }
  soundAt = now | 1;
  uiWake();
  audioWarn(cfg.warnSound);
  for (int i = 0, said = 0; ttsReady() && i < cfg.chCount && said < 3; i++) {
    SuplaUsed u;
    if (openWarn.active(i, now, cfg.warnMin) && suplaUsedGet(i, u)) { audioWarnSay(stillOpenText(u).c_str()); said++; }
  }
}

static void fillWarn(UiModel &m) {
  uint32_t now = upSec();
  for (int i = 0; i < cfg.chCount; i++) {
    SuplaUsed u;
    if (!openWarn.active(i, now, cfg.warnMin) || !suplaUsedGet(i, u)) continue;
    if (m.warnCount < 3) {
      uint32_t t = openWarn.minutes(i, now);
      char b[24];
      if (t < 60) snprintf(b, sizeof(b), "od %u min", (unsigned)t);
      else snprintf(b, sizeof(b), "od %u h %02u min", (unsigned)(t / 60), (unsigned)(t % 60));
      m.warn[m.warnCount].name = u.name;
      m.warn[m.warnCount].since = b;
      m.warn[m.warnCount].icon = u.icon;
    }
    m.warnCount++;
  }
}

// ---- Drukarki 3D: powiadomienie o koncu wydruku i o problemie, do nacisniecia OK albo startu kolejnego wydruku ----
static PrEvent prShown = PE_NONE;
static PrinterData prData;
static uint32_t prSinceMs = 0;
static char prDoneAt[6] = "";
static void printerAlertTick() {
  printerTick();
  if (uiPrinterOk()) prShown = PE_NONE;
  static uint32_t seen = 0;
  if (seen == printerRev()) return;
  seen = printerRev();
  PrinterData p;
  for (int i = 0; prShown != PE_NONE && i < printerCount(); i++) {      // sprawa nieaktualna: drukuje dalej albo juz co innego
    if (!printerGet(i, p) || strcmp(p.name, prData.name)) continue;
    if (p.state == PS_PREPARE || (p.state == PS_RUN && !p.err[0])) prShown = PE_NONE;
  }
  if (!printerCount()) prShown = PE_NONE;
  PrEvent e = printerTake(p);
  if (e == PE_NONE || !cfg.prAlert) return;
  prShown = e;
  prData = p;
  prSinceMs = millis();
  time_t t = time(nullptr);
  struct tm now;
  localtime_r(&t, &now);
  prDoneAt[0] = 0;
  if (now.tm_year > 120) snprintf(prDoneAt, sizeof(prDoneAt), "%02d:%02d", now.tm_hour % 24, now.tm_min % 60);
  logf("drukarka %s: %s", p.name, e == PE_DONE ? "wydruk gotowy" : e == PE_FAILED ? "wydruk przerwany" : "problem");
  if (quietNow()) return;
  uiWake();
  audioWarn(e == PE_DONE ? 0 : cfg.warnSound);
  if (ttsReady()) audioWarnSay(e == PE_DONE ? "Wydruk gotowy." : e == PE_FAILED ? "Wydruk został przerwany." : "Drukarka czeka na Ciebie.");
}

static void printerPinTick() {
  static PrEvent last = PE_NONE;
  if (last == prShown) return;
  last = prShown;
  printerPin(prShown == PE_NONE ? nullptr : prData.name);
}

static void fillPrinter(UiModel &m) {
  PrinterData p;
  for (int i = 0; cfg.prSaver && !m.prOn && i < printerCount(); i++) {
    if (!printerGet(i, p) || (p.state != PS_RUN && p.state != PS_PAUSE)) continue;
    char t[24];
    minutesText(t, sizeof(t), p.minutes);
    m.prOn = true;
    m.prPct = p.pct;
    m.prLeft = p.state == PS_PAUSE ? "pauza" : t;
    m.prEnd = p.end[0] ? String("koniec ") + p.end : String();
    m.prFile = p.file[0] ? p.file : p.name;
  }
  m.prEvent = prShown;
  if (prShown == PE_NONE) return;
  char t[64];
  m.prName = prData.name;
  m.prRing = prShown == PE_DONE ? 100 : prData.pct;
  m.prWhat = prData.file[0] ? prData.file : "Wydruk";
  if (prShown == PE_DONE) {
    if (prDoneAt[0]) m.prNote = String("skończone o ") + prDoneAt;
    for (int i = 0; i < printerCount(); i++)
      if (printerGet(i, p) && !strcmp(p.name, prData.name) && p.bed >= 35) m.prHot = String("stół stygnie: ") + (int)p.bed + "°";
  } else if (prShown == PE_FAILED) {
    m.prNote = m.prWhat;
    m.prWhat = "Druk przerwany";
    m.prSince = String("przy ") + (int)prData.pct + "%";
  } else {
    printerReason(prData, t, sizeof(t));
    m.prWhat = t;
    printerSpool(prData, t, sizeof(t));
    m.prNote = t;
    minutesText(t, sizeof(t), (int)((millis() - prSinceMs) / 60000));
    if (millis() - prSinceMs >= 60000) m.prSince = String(prData.state == PS_PAUSE ? "stoi od " : "od ") + t;
  }
}

// BOOT: krotko = strona aktualizacji (ponownie = powrot), 10 s = odblokowanie zmiany hasla do strony (webAllowReset),
// 20 s = skasowanie wszystkich ustawien
static uint32_t resetShownAt = 0;                    // kiedy puszczono klawisz po odblokowaniu zmiany hasla
static bool passUnlocked = false;

static void factoryReset() {
  logf("ustawienia skasowane klawiszem BOOT");
  configErase();
  storageErase();
  delay(1500);
  ESP.restart();
}

static void bootButton() {
  static uint32_t lastEdge = 0;
  static bool wasOpen = false;
  bool down = digitalRead(BOOT_BTN) == LOW;
  if (down == (bootDownAt != 0) || millis() - lastEdge < 40) {
    if (!bootDownAt || otaActive()) return;          // w trakcie aktualizacji niczego nie kasuj
    uint32_t held = millis() - bootDownAt;
    if (!passUnlocked && held >= PASS_RESET_MS && cfg.webKey.length()) { passUnlocked = true; webAllowReset(); }
    if (held >= ERASE_MS) { eraseNow = true; render(); factoryReset(); }
    return;
  }
  lastEdge = millis();
  if (down) {
    bootDownAt = millis() | 1;
    wasOpen = uiUpdateOpen() && !resetShownAt;
    resetShownAt = 0;
    passUnlocked = false;
    uiShowUpdate(true);
  } else {
    if (passUnlocked) resetShownAt = millis() | 1;
    else if (wasOpen && millis() - bootDownAt < 1500) uiShowUpdate(false);
    bootDownAt = 0;
  }
}

// Sila Wi-Fi w kreskach 1-4: usredniona i z zapasem 2 dB przy zmianie, zeby nie skakala na granicy
static int wifiBars() {
  static float avg = 0;
  static int bars = 0;
  static const int LIMIT[] = {-76, -68, -60};        // od tylu dBm sa 2, 3 i 4 kreski
  if (WiFi.status() != WL_CONNECTED) { avg = 0; bars = 0; return -1; }
  int now = WiFi.RSSI();
  if (now >= 0) return bars ? bars : 1;              // brak odczytu
  avg = avg ? avg * 0.9f + now * 0.1f : now;
  int up = 1, down = 1;
  for (int l : LIMIT) { up += avg >= l + (bars ? 2 : 0); down += avg >= l - 2; }
  if (!bars || up > bars) bars = up;
  else if (down < bars) bars = down;
  return bars;
}

static void render() {
  UiModel m;
  bool wifi = WiFi.status() == WL_CONNECTED;
  switch (suplaStatus.link) {
    case SL_NO_CONFIG: m.linkText = "brak konfiguracji"; m.linkColor = C_ORANGE; break;
    case SL_NO_WIFI: m.linkText = "brak Wi-Fi"; m.linkColor = C_RED; break;
    case SL_CONNECTING: m.linkText = "łączenie..."; m.linkColor = C_YELLOW; break;
    case SL_OK: m.linkText = "SUPLA"; m.linkColor = C_GREEN; break;
    default: m.linkText = "brak połączenia"; m.linkColor = C_RED; break;
  }
  m.clock = clockText();
  time_t t = time(nullptr);
  if (m.clock.length()) {
    struct tm tmv;
    localtime_r(&t, &tmv);
    m.date = String(dayName(tmv.tm_wday)) + ", " + String(tmv.tm_mday) + " " + monthName(tmv.tm_mon);
  }
  m.wxSensor = cfg.wxChan != 0;
  if (m.wxSensor) {
    float t = 0;
    char name[48];
    m.wxOn = true;
    m.wxOk = suplaTemperature(cfg.wxChan, t, name, sizeof(name));
    m.wx.temp10 = (int16_t)lroundf(constrain(t, -99.9f, 999.9f) * 10);
    m.city = name;
  } else {
    m.wxOn = weatherGet(m.wx);
    m.city = cfg.wxCity;
  }
  m.title = "SUPLA";
  String addr = wifi ? "http://" + WiFi.localIP().toString() : String("http://192.168.4.1");

  if (apMode && !wifi) {
    m.rows[0] = {"POŁĄCZ TELEFON Z SIECIĄ", WiFi.softAPSSID(), C_YELLOW};
    m.rows[1] = {"I OTWÓRZ STRONĘ", addr, C_YELLOW};
    if (configHasWifi()) m.rows[2] = {"WI-FI", "brak połączenia z " + cfg.wifiSsid, C_RED};
  } else {
    m.rows[0] = {"WI-FI", wifi ? WiFi.SSID() : configHasWifi() ? "łączenie z " + cfg.wifiSsid : String("uruchamianie..."), wifi ? (uint16_t)C_GREEN : (uint16_t)C_YELLOW};
    m.rows[0].bars = wifiBars();
    m.rows[1] = {"ADRES PANELU", wifi ? addr : String("-"), wifi ? (uint16_t)C_GREEN : (uint16_t)C_GREY};
    String srv = suplaStatus.link == SL_OK ? String("połączono") : suplaStatus.link == SL_ERROR ? suplaLinkDetail()
               : suplaStatus.link == SL_NO_CONFIG && wifi ? String("wpisz dane SUPLA na stronie") : wifi ? String("łączenie...") : String("czeka na Wi-Fi");
    m.rows[2] = {"SERWER SUPLA", srv, wifi ? m.linkColor : (uint16_t)C_GREY};
  }
  uint32_t held = bootDownAt && !otaActive() ? millis() - bootDownAt : 0;
  if (eraseNow) {
    m.holdDanger = true;
    m.holdTitle = "Kasuję ustawienia";
    m.holdText = "Panel uruchomi się ponownie jak nowy.";
  } else if (held >= PASS_RESET_MS) {
    m.holdDanger = true;
    m.holdTitle = passUnlocked ? "Puść klawisz!" : "Uwaga!";
    m.holdLeft = (ERASE_MS - min(held, ERASE_MS)) / 1000 + 1;
    m.holdText = String(passUnlocked ? "Zmiana hasła jest odblokowana. " : "") + "Dalsze trzymanie skasuje WSZYSTKIE ustawienia panelu.";
  } else if (held > 2000 && cfg.webKey.length()) {
    m.holdTitle = "Nowe hasło do strony";
    m.holdLeft = (PASS_RESET_MS - held) / 1000 + 1;
    m.holdText = "Trzymaj, aby odblokować nadanie nowego hasła.";
  } else if (resetShownAt) {
    if (millis() - resetShownAt > 40000) { resetShownAt = 0; uiShowUpdate(false); }
    else {
      m.holdTitle = "Nowe hasło do strony";
      m.holdText = "W ciągu 15 minut otwórz " + addr + " i przygotuj numer oraz hasło identyfikatora dostępu z SUPLA Cloud.";
    }
  }
  m.hint = "Supla Watch " APP_VERSION " by Lector";
  m.empty = "Wybierz kanały na stronie " + addr;

  // Ekran stanu zostaje do polaczenia z SUPLA (i jeszcze 2 s, zeby dalo sie je zauwazyc).
  // Wraca, gdy polaczenie zniknie na dluzej niz 3 s - krotkie zaniki nie przelaczaja ekranu.
  static bool waiting = true;
  static uint32_t since = 0;      // od kiedy trwa stan przeciwny do pokazywanego
  bool ok = suplaStatus.link == SL_OK;
  if (ok != waiting) since = 0;
  else if (!since) since = millis() | 1;
  else if (millis() - since >= (waiting ? 2000u : 3000u)) { waiting = !waiting; since = 0; }
  m.showStatus = waiting;
  fillWarn(m);
  fillPrinter(m);
  uiRender(m);
}

void setup() {
  Serial.begin(115200);
  logInit();
  configLoad();
  alarmsLoad();
  pinMode(BOOT_BTN, INPUT_PULLUP);
  audioPreInit();  // przed ekranem: karta SD i wyswietlacz dziela magistrale SPI
  uiBegin();
  suplaBegin();    // przed pierwszym rysowaniem: ekran pyta o stan polaczenia
  render();
  storageBegin();  // przed zadaniami, ktore z niej korzystaja
  audioBegin();
  touchBegin();    // po audioBegin(): wspolna magistrala I2C
  voiceBegin();
  connectWifi();
  webBegin(apMode);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");
  uiWake();
  logf("%s uruchomiony, kanalow: %d, wolna pamiec %u", FW_MARKER, cfg.chCount, (unsigned)ESP.getFreeHeap());
}

void loop() {
  webLoop();
  leavePortalIfConnected();
  bootButton();
  notifyChanges();
  alarmsTick();
  warnTick();
  printerAlertTick();
  printerPinTick();
  prepareSpeech();
  historyTick();
  weatherTick();
  greetTick();
  String wxSay, wxNote;
  if (weatherAnswer(wxSay, wxNote)) {
    setNotice(wxNote);
    if (wxSay.length() && ttsReady()) audioSayOnce(wxSay.c_str());
  }
  otaConfirmTick();

  static uint32_t lastUi = 0;
  if (millis() - lastUi > 200) {
    lastUi = millis();
    render();
  }
  int x = 0, y = 0;
  bool down = touchRead(x, y);
  UiAction act;
  if (uiTick(down, x, y, act)) suplaSend(act.op, act.used, act.param);
  delay(5);
}
