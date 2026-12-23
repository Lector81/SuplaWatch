#include <Arduino.h>
// Supla Watch - panel dotykowy i glosowy SUPLA dla Waveshare ESP32-C6-Touch-LCD-1.83
// - lista wybranych kanalow SUPLA ze stanem na zywo, przytrzymanie palca steruje kanalem
// - komendy glosowe, komunikaty MP3 przy zmianie stanu bram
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
#include "tts.h"
#include "storage.h"
#include "history.h"
#include "ota.h"
#include "version.h"
#include "voice.h"

static const int BOOT_BTN = 9;                       // wcisniety = stan niski
static const uint32_t PASS_RESET_MS = 10000;         // przytrzymanie BOOT usuwajace haslo do strony

static bool apMode = false;
static bool everConnected = false;                   // od startu bylo juz polaczenie z SUPLA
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

// Zapas na wypadek braku syntezy mowy: komunikaty MP3 z karty lub firmware, gdy na liscie jest jedna brama danego rodzaju
static String clipFor(const SuplaUsed &u, ChanEvent prev, ChanEvent now) {
  if (u.kind != CK_GATE) return "";
  int same = 0;
  for (int i = 0; i < cfg.chCount; i++) {
    SuplaUsed o;
    if (suplaUsedGet(i, o) && o.func == u.func) same++;
  }
  if (same != 1) return "";
  const char *what = now == CE_ON ? "otwarta" : now == CE_OFF ? "zamknieta" : prev == CE_OFF ? "otwiera_sie" : "zamyka_sie";
  return String(u.func == 20 ? "wjazdowa_" : "garazowa_") + what;
}

// Pobiera na zapas zdania, ktorych jeszcze nie ma w pamieci - po jednym, gdy panel nic nie mowi
static void prepareSpeech() {
  static int next = 0;
  static uint32_t lastTry = 0, gen = 0;
  if (gen != cfgGen) { gen = cfgGen; next = 0; }
  if (next >= cfg.chCount * 3 || millis() < 30000 || millis() - lastTry < 3000) return;
  if (!cfg.soundOn || !ttsReady() || suplaStatus.link != SL_OK || !audioIdle()) return;
  lastTry = millis();
  while (next < cfg.chCount * 3) {
    int i = next / 3, k = next % 3;
    next++;
    SuplaUsed u;
    if (!cfg.ch[i].announce || !suplaUsedGet(i, u) || !u.known || !chanSpeaks(u.func)) continue;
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
          if (t.length()) audioSay(t.c_str(), clipFor(u, last[i], e).c_str());
        }
      }
      last[i] = e;
    }
  }
  // furtka lub brama bez czujnika: o skutku nic nie wiadomo, potwierdzamy samo wyslanie polecenia
  uint32_t sent = suplaTakeSent();
  for (int i = 0; sent && i < cfg.chCount; i++) {
    SuplaUsed u;
    if ((sent >> i & 1) && cfg.ch[i].announce && suplaUsedGet(i, u)) audioSay(sentText(u).c_str(), "");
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

// BOOT: krotko = strona aktualizacji (ponownie = powrot), 10 s = usuniecie hasla do strony
static void bootButton() {
  static uint32_t lastEdge = 0;
  static bool wasOpen = false;
  bool down = digitalRead(BOOT_BTN) == LOW;
  if (down == (bootDownAt != 0) || millis() - lastEdge < 40) {
    if (bootDownAt > 1 && millis() - bootDownAt >= PASS_RESET_MS) {
      configClearWebPass();
      logf("haslo do strony usuniete klawiszem BOOT");
      bootDownAt = 1;   // wykonane, czekaj na puszczenie klawisza
    }
    return;
  }
  lastEdge = millis();
  if (down) {
    bootDownAt = millis() | 2;
    wasOpen = uiUpdateOpen();
    uiShowUpdate(true);
  } else {
    if (wasOpen && bootDownAt != 1 && millis() - bootDownAt < 1500) uiShowUpdate(false);
    bootDownAt = 0;
  }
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
  m.title = "SUPLA";
  String addr = wifi ? "http://" + WiFi.localIP().toString() : String("http://192.168.4.1");

  if (apMode && !wifi) {
    m.rows[0] = {"POŁĄCZ TELEFON Z SIECIĄ", WiFi.softAPSSID(), C_YELLOW};
    m.rows[1] = {"I OTWÓRZ STRONĘ", addr, C_YELLOW};
    if (configHasWifi()) m.rows[2] = {"WI-FI", "brak połączenia z " + cfg.wifiSsid, C_RED};
  } else {
    m.rows[0] = {"WI-FI", wifi ? WiFi.SSID() : configHasWifi() ? "łączenie z " + cfg.wifiSsid : String("uruchamianie..."), wifi ? (uint16_t)C_GREEN : (uint16_t)C_YELLOW};
    m.rows[1] = {"ADRES PANELU", wifi ? addr : String("-"), wifi ? (uint16_t)C_GREEN : (uint16_t)C_GREY};
    String srv = suplaStatus.link == SL_OK ? String("połączono") : suplaStatus.link == SL_ERROR ? suplaLinkDetail()
               : suplaStatus.link == SL_NO_CONFIG && wifi ? String("wpisz dane SUPLA na stronie") : wifi ? String("łączenie...") : String("czeka na Wi-Fi");
    m.rows[2] = {"SERWER SUPLA", srv, wifi ? m.linkColor : (uint16_t)C_GREY};
  }
  if (bootDownAt == 1) m.hint = "Hasło do strony usunięte";
  else if (bootDownAt && millis() - bootDownAt > 2000)
    m.hint = "Trzymaj " + String((PASS_RESET_MS - min(millis() - bootDownAt, PASS_RESET_MS)) / 1000 + 1) + " s, aby usunąć hasło";
  else m.hint = "Supla Watch " APP_VERSION " by Lector";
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
  uiRender(m);
}

void setup() {
  Serial.begin(115200);
  logInit();
  configLoad();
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
  prepareSpeech();
  historyTick();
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
