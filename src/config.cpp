#include "config.h"
#include "webauth.h"
#include <esp_random.h>
#include <Preferences.h>
#include <esp_random.h>

Config cfg;
volatile uint32_t cfgGen = 0;

static Preferences prefs;

static const char *key(char *buf, const char *what, int i) {
  snprintf(buf, 12, "c%d%s", i, what);
  return buf;
}

// Ustawienia z wersji z pilotem Zigbee (dwie bramy, piec komend) przenoszone sa raz na nowa liste kanalow.
static void migrateOld() {
  static const char *def[5] = {"otwórz bramę wjazdową", "zamknij bramę wjazdową", "otwórz bramy", "otwórz bramę garażową", "zamknij bramę garażową"};
  uint32_t gate = prefs.getUInt("chgate", 0), garage = prefs.getUInt("chgarage", 0);
  String vp[5];
  for (int i = 0; i < 5; i++) {
    char k[8];
    snprintf(k, sizeof(k), "vp%d", i);
    vp[i] = prefs.getString(k, def[i]);
  }
  auto add = [](uint32_t id, bool inv, const String &a, const String &b) {
    if (!id) return;
    UsedChannel &u = cfg.ch[cfg.chCount++];
    u.id = id; u.invert = inv; u.announce = true; u.phraseA = a; u.phraseB = b;
  };
  add(gate, prefs.getBool("invgate", false), vp[0], vp[1]);
  if (garage != gate) add(garage, prefs.getBool("invgarage", false), vp[3], vp[4]);
  if (gate && garage && garage != gate) {
    cfg.bothFirst = gate;
    cfg.bothSecond = garage;
    cfg.bothPhrase = vp[2];
  }
}

void configLoad() {
  prefs.begin("gatepanel", false);
  cfg.wifiSsid = prefs.getString("ssid", "");
  cfg.wifiPass = prefs.getString("wpass", "");
  cfg.server = prefs.getString("server", "");
  cfg.email = prefs.getString("email", "");
  cfg.suplaPass = prefs.getString("spass", "");
  // tozsamosc klienta SUPLA: losowana przy pierwszym uruchomieniu i zapamietana
  if (prefs.getBytes("guid", cfg.guid, 16) != 16 || prefs.getBytes("auth", cfg.authKey, 16) != 16) {
    esp_fill_random(cfg.guid, 16);
    esp_fill_random(cfg.authKey, 16);
    prefs.putBytes("guid", cfg.guid, 16);
    prefs.putBytes("auth", cfg.authKey, 16);
  }
  cfg.bothDelaySec = prefs.getUShort("gdelay", 10);
  if (cfg.bothDelaySec > 600) cfg.bothDelaySec = 600;
  cfg.touchAct = prefs.getBool("touch", true);
  cfg.brightness = constrain(prefs.getUChar("bright", 100), 10, 100);
  cfg.dimSec = prefs.getUShort("dims", 60);
  cfg.dimLevel = min((int)prefs.getUChar("diml", 8), 100);
  cfg.alSnooze = constrain((int)prefs.getUChar("alsn", 10), 1, 60);
  cfg.alVol = constrain((int)prefs.getUChar("alvo", 80), 10, 100);
  cfg.alSound = min((int)prefs.getUChar("also", 1), 2);
  cfg.rmSound = min((int)prefs.getUChar("rmso", 0), 2);
  cfg.saverSec = prefs.getUShort("savs", 0);
  cfg.wxCity = prefs.getString("wxc", "");
  cfg.wxLat = (int16_t)prefs.getInt("wxla", 0);
  cfg.wxLon = (int16_t)prefs.getInt("wxlo", 0);
  cfg.wxChan = prefs.getUInt("wxch", 0);
  cfg.wxIn = prefs.getString("wxin", "");
  cfg.greetChan = prefs.getUInt("grch", 0);
  cfg.greetWhen = prefs.getUChar("grwh", 1);
  cfg.greetOnce = prefs.getBool("gron", true);
  cfg.prAddr = prefs.getString("prad", "");
  cfg.prShow = min((int)prefs.getUChar("prsh", 1), 2);
  cfg.prSaver = prefs.getBool("prsv", true);
  cfg.prAlert = prefs.getBool("pral", true);
  cfg.chartDays = prefs.getUChar("cdays", 7);
  if (cfg.chartDays != 1 && cfg.chartDays != 30) cfg.chartDays = 7;
  cfg.warnMin = constrain((int)prefs.getUChar("wmin", 10), 1, 120);
  cfg.warnSound = min((int)prefs.getUChar("wsnd", 1), 2);
  cfg.warnQuiet = prefs.getBool("wq", false);
  cfg.warnFrom = prefs.getUShort("wqf", 22 * 60) % 1440;
  cfg.warnTo = prefs.getUShort("wqt", 6 * 60) % 1440;
  cfg.chCount = 0;
  if (prefs.isKey("chn")) {
    int n = prefs.getUChar("chn", 0);
    char k[12];
    for (int i = 0; i < n && i < MAX_USED; i++) {
      UsedChannel &u = cfg.ch[cfg.chCount++];
      u.id = prefs.getUInt(key(k, "id", i), 0);
      uint8_t f = prefs.getUChar(key(k, "f", i), 0);
      u.invert = f & 1;
      u.screen = f & 32 ? (f & 16 ? 1 : 0) : -1;
      u.warn = f & 64;
      u.announce = f & 14;   // bity 1-2: dawne komunikaty MP3
      u.sayOn = prefs.getString(key(k, "n", i), "");
      u.sayOff = prefs.getString(key(k, "o", i), "");
      u.phraseA = prefs.getString(key(k, "a", i), "");
      u.phraseB = prefs.getString(key(k, "b", i), "");
    }
    cfg.bothFirst = prefs.getUInt("both1", 0);
    cfg.bothSecond = prefs.getUInt("both2", 0);
    cfg.bothPhrase = prefs.getString("bothp", "");
  } else {
    migrateOld();
  }
  cfg.webKey = prefs.getString("webkey", "");
  // Wersje do 1.3.0 zapisywaly haslo jawnie. Zostaje do zatwierdzenia nowej wersji (configDropOldPass), zeby automatyczny powrot
  // do starej nie zostawil strony bez hasla. Jesli jest, to jest nowsze od klucza.
  String old = prefs.getString("webpass", "");
  if (old.length()) {
    uint8_t salt[16];
    char k[WEBKEY_LEN + 1];
    esp_fill_random(salt, sizeof(salt));
    webauthMake(old.c_str(), salt, k);
    cfg.webKey = k;
    prefs.putString("webkey", cfg.webKey);
  }
  cfg.soundOn = prefs.getBool("snd", true);
  cfg.volume = prefs.getUChar("vol", 70);
  if (cfg.volume > 100) cfg.volume = 100;
  cfg.tts = prefs.getUChar("tts", 0);
  cfg.ttsSd = prefs.getBool("ttssd", false);
  cfg.azKey = prefs.getString("azkey", "");
  cfg.azRegion = prefs.getString("azreg", "westeurope");
  cfg.azVoice = prefs.getString("azvoice", "pl-PL-ZofiaNeural");
  cfg.elKey = prefs.getString("elkey", "");
  cfg.elVoice = prefs.getString("elvoice", "JBFqnCBsd6RMkjVDRZzb");
  cfg.voiceOn = prefs.getBool("voice", false);
  cfg.voiceTest = prefs.getBool("vtest", false);
  cfg.groqKey = prefs.getString("groqkey", "");
  cfg.sttUrl = prefs.getString("sttu", "");
  cfg.sttToken = prefs.getString("sttt", "");
  cfg.voiceWake = prefs.getString("vwake", "OK Supla");
  cfg.setupDone = prefs.getBool("setup", false) || cfg.chCount > 0;
  prefs.end();
}

void configSave() {
  prefs.begin("gatepanel", false);
  prefs.putString("ssid", cfg.wifiSsid);
  prefs.putString("wpass", cfg.wifiPass);
  prefs.putString("server", cfg.server);
  prefs.putString("email", cfg.email);
  prefs.putString("spass", cfg.suplaPass);
  prefs.putUChar("chn", cfg.chCount);
  for (int i = 0; i < cfg.chCount; i++) {
    char k[12];
    const UsedChannel &u = cfg.ch[i];
    prefs.putUInt(key(k, "id", i), u.id);
    prefs.putUChar(key(k, "f", i), (u.invert ? 1 : 0) | (u.announce ? 8 : 0) | (u.screen >= 0 ? 32 : 0) | (u.screen > 0 ? 16 : 0) | (u.warn ? 64 : 0));
    prefs.putString(key(k, "n", i), u.sayOn);
    prefs.putString(key(k, "o", i), u.sayOff);
    prefs.putString(key(k, "a", i), u.phraseA);
    prefs.putString(key(k, "b", i), u.phraseB);
  }
  prefs.putUInt("both1", cfg.bothFirst);
  prefs.putUInt("both2", cfg.bothSecond);
  prefs.putString("bothp", cfg.bothPhrase);
  prefs.putUShort("gdelay", cfg.bothDelaySec);
  prefs.putBool("touch", cfg.touchAct);
  prefs.putString("prad", cfg.prAddr);
  prefs.putUChar("prsh", cfg.prShow);
  prefs.putBool("prsv", cfg.prSaver);
  prefs.putBool("pral", cfg.prAlert);
  prefs.putUChar("cdays", cfg.chartDays);
  prefs.putUChar("bright", cfg.brightness);
  prefs.putUShort("dims", cfg.dimSec);
  prefs.putUChar("diml", cfg.dimLevel);
  prefs.putUChar("alsn", cfg.alSnooze);
  prefs.putUChar("alvo", cfg.alVol);
  prefs.putUChar("also", cfg.alSound);
  prefs.putUChar("rmso", cfg.rmSound);
  prefs.putUShort("savs", cfg.saverSec);
  prefs.putString("wxc", cfg.wxCity);
  prefs.putInt("wxla", cfg.wxLat);
  prefs.putInt("wxlo", cfg.wxLon);
  prefs.putUInt("wxch", cfg.wxChan);
  prefs.putString("wxin", cfg.wxIn);
  prefs.putUInt("grch", cfg.greetChan);
  prefs.putUChar("grwh", cfg.greetWhen);
  prefs.putBool("gron", cfg.greetOnce);
  prefs.putUChar("wmin", cfg.warnMin);
  prefs.putUChar("wsnd", cfg.warnSound);
  prefs.putBool("wq", cfg.warnQuiet);
  prefs.putUShort("wqf", cfg.warnFrom);
  prefs.putUShort("wqt", cfg.warnTo);
  prefs.putBool("snd", cfg.soundOn);
  prefs.putUChar("vol", cfg.volume);
  prefs.putString("webkey", cfg.webKey);
  prefs.putUChar("tts", cfg.tts);
  prefs.putBool("ttssd", cfg.ttsSd);
  prefs.putString("azkey", cfg.azKey);
  prefs.putString("azreg", cfg.azRegion);
  prefs.putString("azvoice", cfg.azVoice);
  prefs.putString("elkey", cfg.elKey);
  prefs.putString("elvoice", cfg.elVoice);
  prefs.putBool("voice", cfg.voiceOn);
  prefs.putBool("vtest", cfg.voiceTest);
  prefs.putString("groqkey", cfg.groqKey);
  prefs.putString("sttu", cfg.sttUrl);
  prefs.putString("sttt", cfg.sttToken);
  prefs.putString("vwake", cfg.voiceWake);
  prefs.end();
}

void configMarkSetupDone() {
  if (cfg.setupDone) return;
  cfg.setupDone = true;
  prefs.begin("gatepanel", false);
  prefs.putBool("setup", true);
  prefs.end();
}

void configDropOldPass() {
  prefs.begin("gatepanel", false);
  if (prefs.getString("webpass", "").length()) prefs.putString("webpass", "");
  prefs.end();
}

void configErase() {
  prefs.begin("gatepanel", false);
  prefs.clear();
  prefs.end();
}

bool configHasWifi() { return cfg.wifiSsid.length() > 0; }

bool configHasSupla() {
  return cfg.server.length() > 0 && cfg.email.length() > 0;
}

bool configHasChannels() { return cfg.chCount > 0; }
