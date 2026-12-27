// Klient SUPLA: panel rejestruje sie w SUPLA Cloud jak aplikacja na telefonie (protokol srpc, port 2016, TLS),
// dostaje liste kanalow dostepnych dla aplikacji i zmiany ich stanu na biezaco (bez odpytywania).
#include "supla_api.h"
#include "config.h"
#include "eventlog.h"
#include "supla_proto.h"
#include "cloud_parse.h"
#include "supla_common/proto.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

SuplaStatus suplaStatus = {SL_NO_CONFIG, 0, 0, 0, ""};

// log biblioteki srpc (wymagany przez supla_common/log.c)
extern "C" void serialPrintLn(const char *message) { Serial.println(message); }

static const uint16_t SUPLA_PORT = 2016;

static WiFiClientSecure tls;
static SuplaProto proto;
static QueueHandle_t cmdQ = nullptr;
static SemaphoreHandle_t mux = nullptr;   // chroni migawke kanalow i opis stanu
static SuplaChannel snap[SuplaProto::MAX_CHANNELS];
static int snapCount = 0;
static String detail = "";
static String diagText = "";
static volatile uint32_t lastRxMs = 0;

struct QCmd { ChanOp op; uint32_t id; int16_t param; };   // ID kanalu, nie pozycja: lista moze sie zmienic, zanim polecenie zostanie wykonane

static void setDetail(const String &s) {
  xSemaphoreTake(mux, portMAX_DELAY);
  detail = s;
  xSemaphoreGive(mux);
}

String suplaLinkDetail() {
  String s;
  xSemaphoreTake(mux, portMAX_DELAY);
  s = detail;
  xSemaphoreGive(mux);
  return s;
}

String suplaDiag() {
  String s;
  xSemaphoreTake(mux, portMAX_DELAY);
  s = "polaczenie: " + detail + "\nkanaly widoczne dla panelu: " + String(snapCount) + "\n";
  for (int i = 0; i < snapCount; i++) {
    s += "  id=" + String(snap[i].id) + " func=" + String(snap[i].func) + " online=" + String(snap[i].online) +
         " sensor=" + String(snap[i].hasSensor) + " sub0=" + String(snap[i].sub0) + " sub1=" + String(snap[i].sub1) +
         " '" + snap[i].caption + "'\n";
  }
  s += diagText;
  xSemaphoreGive(mux);
  return s;
}

int suplaChannelCount() {
  xSemaphoreTake(mux, portMAX_DELAY);
  int n = snapCount;
  xSemaphoreGive(mux);
  return n;
}

bool suplaChannelGet(int idx, SuplaChanInfo &out) {
  bool ok = false;
  xSemaphoreTake(mux, portMAX_DELAY);
  if (idx >= 0 && idx < snapCount) {
    out.id = snap[idx].id;
    out.func = snap[idx].func;
    out.online = snap[idx].online;
    out.child = snap[idx].parentId != 0;
    ChanColor col;
    chanStateText(snap[idx], false, out.state, sizeof(out.state), col);
    snprintf(out.caption, sizeof(out.caption), "%s", snap[idx].caption);
    ok = true;
  }
  xSemaphoreGive(mux);
  return ok;
}

int suplaLevel(uint32_t id) {
  if (suplaStatus.link != SL_OK) return -1;
  int v = -1;
  xSemaphoreTake(mux, portMAX_DELAY);
  for (int i = 0; i < snapCount; i++) if ((uint32_t)snap[i].id == id) { v = chanLevel(snap[i]); break; }
  xSemaphoreGive(mux);
  return v;
}

bool suplaTemperature(uint32_t id, float &t, char *name, size_t n) {
  bool ok = false;
  name[0] = 0;
  xSemaphoreTake(mux, portMAX_DELAY);
  for (int i = 0; i < snapCount; i++)
    if ((uint32_t)snap[i].id == id) {
      snprintf(name, n, "%s", snap[i].caption[0] ? snap[i].caption : chanFuncName(snap[i].func));
      ok = chanTemperature(snap[i], t);
      break;
    }
  xSemaphoreGive(mux);
  return ok;
}

int suplaChannelMax() { return SuplaProto::MAX_CHANNELS; }

bool suplaUsedGet(int used, SuplaUsed &out) {
  memset(&out, 0, sizeof(out));
  CfgLock lock;
  if (used < 0 || used >= cfg.chCount) return false;
  const UsedChannel &u = cfg.ch[used];
  xSemaphoreTake(mux, portMAX_DELAY);
  const SuplaChannel *c = nullptr;
  for (int i = 0; i < snapCount && !c; i++)
    if ((uint32_t)snap[i].id == u.id) c = &snap[i];
  if (c) {
    out.known = true;
    out.func = c->func;
    out.kind = chanKind(c->func);
    if (out.kind == CK_GATE || out.kind == CK_LOCK) out.gate = chanGateState(c, u.invert);
    out.event = chanEvent(*c, u.invert);
    chanStateText(*c, u.invert, out.state, sizeof(out.state), out.color);
    chanBrief(*c, out.state, out.brief, sizeof(out.brief));
    out.icon = chanIcon(*c, u.invert);
    out.offline = !c->online;
    out.hasTemp = chanTemperature(*c, out.temp);
    out.tempId = c->func == 40 || c->func == 45 ? c->id : c->thermoId;
    out.pos = chanLevel(*c);
    out.screen = out.func == 40 || out.func == 45 || (u.screen >= 0 ? u.screen > 0 : chanScreenDefault(c->func));
    if (out.kind == CK_HVAC) {
      out.set = chanSetpoint(*c);
      out.mode = chanHvacMode(*c);
      for (int i = 0; i < snapCount && c->thermoId; i++)
        if (snap[i].id == c->thermoId) out.hasTemp = chanTemperature(snap[i], out.temp);
      if (c->online) {   // na liscie: pomiar, a gdy go nie ma - temperatura zadana
        if (out.hasTemp) snprintf(out.brief, sizeof(out.brief), "%.1f °C", out.temp);
        else if (out.set.ok && out.mode != HM_OFF) snprintf(out.brief, sizeof(out.brief), "%.1f °C", out.set.lo / 10.0);
        for (char *p = out.brief; *p; p++) if (*p == '.') *p = ',';
      }
    }
    snprintf(out.name, sizeof(out.name), "%s", c->caption[0] ? c->caption : chanFuncName(c->func));
  } else {
    snprintf(out.name, sizeof(out.name), "Kanał %lu", (unsigned long)u.id);
    out.icon = IC_SENSOR;
    snprintf(out.brief, sizeof(out.brief), "brak danych");
    out.offline = true;
  }
  xSemaphoreGive(mux);
  return true;
}

// ---- token do SUPLA Cloud ----
static char cloudTok[257] = "";
static uint32_t cloudTokAt = 0, cloudTokLife = 0;
static volatile bool tokenWanted = false;
static volatile uint32_t tokenAnswers = 0;

bool suplaCloudToken(String &token, String &host, uint16_t &port, String &err) {
  for (int attempt = 0; attempt < 2; attempt++) {
    char h[80];
    bool have = false;
    xSemaphoreTake(mux, portMAX_DELAY);
    if (cloudTok[0] && cloudTokLife > 20 && millis() - cloudTokAt < (cloudTokLife - 20) * 1000UL) {
      token = cloudTok;
      have = true;
    }
    xSemaphoreGive(mux);
    if (have) {
      if (!cloudHostFromToken(token.c_str(), h, sizeof(h), port)) { err = "token bez adresu SUPLA Cloud"; return false; }
      host = h;
      return true;
    }
    if (attempt) break;
    uint32_t before = tokenAnswers;
    tokenWanted = true;
    for (int i = 0; i < 80 && tokenAnswers == before; i++) vTaskDelay(pdMS_TO_TICKS(100));
  }
  err = "serwer SUPLA nie wydal tokenu";
  return false;
}

void suplaCloudTokenDrop() {
  xSemaphoreTake(mux, portMAX_DELAY);
  cloudTok[0] = 0;
  xSemaphoreGive(mux);
}

bool suplaBothReady() { return cfg.bothFirst > 0 && cfg.bothSecond > 0 && cfg.bothFirst != cfg.bothSecond; }

// ---- transport (TLS) dla klienta protokolu ----
static int ioRead(void *buf, int n, void *) {
  int avail = tls.available();
  if (avail <= 0) return tls.connected() ? -1 : 0;  // -1 = brak danych, 0 = polaczenie zamkniete
  int r = tls.read((uint8_t *)buf, avail < n ? avail : n);
  if (r > 0) lastRxMs = millis();
  return r > 0 ? r : -1;
}

static int ioWrite(const void *buf, int n, void *) {
  if (!tls.connected()) return 0;
  return (int)tls.write((const uint8_t *)buf, n);
}

static void publishSnapshot() {
  xSemaphoreTake(mux, portMAX_DELAY);
  snapCount = proto.channelCount();
  for (int i = 0; i < snapCount; i++) snap[i] = *proto.channelAt(i);
  xSemaphoreGive(mux);
  suplaStatus.rev = suplaStatus.rev + 1;
  if (suplaStatus.link == SL_OK) setDetail("zarejestrowano jako aplikacja, kanałów: " + String(snapCount));
}

static void setLink(SuplaLink l, int code, const String &text) {
  suplaStatus.http = code;
  suplaStatus.link = l;
  setDetail(text);
}

// ---- komendy ----
static void announce(const char *name, const char *text) {
  snprintf(suplaStatus.cmdMsg, sizeof(suplaStatus.cmdMsg), "%s: %s", name, text);
  logf("komenda: %s", suplaStatus.cmdMsg);
  suplaStatus.cmdSeq = suplaStatus.cmdSeq + 1;
}

static bool secondPending = false;   // "otworz obie": druga brama czeka na uplyw opoznienia
static uint32_t secondDueMs = 0, secondId = 0;

// Otwiera jedna z bram funkcji "obie", o ile czujnik nie pokazuje, ze jest juz otwarta. true = nie bylo bledu.
static bool openForBoth(uint32_t id, bool &sent) {
  sent = false;
  bool inv = false;
  {
    CfgLock lock;   // nie trzymaj blokady w trakcie wysylania - ekran tez z niej korzysta
    for (int i = 0; i < cfg.chCount; i++)
      if (cfg.ch[i].id == id) inv = cfg.ch[i].invert;
  }
  if (chanGateState(proto.find((int32_t)id), inv) == GS_OPEN) return true;
  sent = true;
  return proto.executeAction((int32_t)id, SP_ACTION_OPEN);
}

static void openSecondNow() {
  secondPending = false;
  bool sent;
  bool ok = openForBoth(secondId, sent);
  if (sent || !ok) announce("Druga brama", ok ? "wysłano otwórz" : "komenda nie powiodła się");
}

static void runBoth() {
  if (!suplaBothReady()) { announce("Obie bramy", "wybierz bramy w konfiguracji"); return; }
  bool sent;
  bool ok = openForBoth(cfg.bothFirst, sent);
  if (sent && cfg.bothDelaySec > 0) {
    char t[48];
    snprintf(t, sizeof(t), ok ? "otwieram, druga za %u s" : "błąd, druga za %u s", (unsigned)cfg.bothDelaySec);
    announce("Obie bramy", t);
    secondPending = true;
    secondId = cfg.bothSecond;
    secondDueMs = millis() + (uint32_t)cfg.bothDelaySec * 1000UL;
  } else {
    bool sent2;
    ok &= openForBoth(cfg.bothSecond, sent2);
    secondPending = false;
    announce("Obie bramy", !ok ? "komenda nie powiodła się" : (sent || sent2) ? "wysłano otwórz" : "już otwarte");
  }
}

static uint32_t sentMask = 0;
void suplaConfigChanged() {
  __atomic_store_n(&sentMask, 0, __ATOMIC_RELAXED);
  suplaStatus.rev = suplaStatus.rev + 1;
}
uint32_t suplaTakeSent() { return __atomic_exchange_n(&sentMask, 0, __ATOMIC_RELAXED); }

static void runCmd(const QCmd &q) {
  if (q.op == OP_BOTH) { runBoth(); return; }
  int used = -1;
  bool inv = false;
  SuplaUsed u;
  {
    CfgLock lock;
    for (int i = 0; i < cfg.chCount; i++) if (cfg.ch[i].id == q.id) used = i;
    if (!suplaUsedGet(used, u)) return;   // kanal usunieto z listy
    inv = cfg.ch[used].invert;
  }
  const SuplaChannel *c = proto.find((int32_t)q.id);
  if (!c) { announce(u.name, "kanał niedostępny"); return; }
  const char *why = "";
  int action = chanAction(*c, inv, q.op, why);
  if (!action) { announce(u.name, why); return; }
  bool sentOk;
  if (q.op == OP_SET && chanKind(c->func) == CK_SHUTTER) sentOk = proto.shutPartially(c->id, q.param);
  else if (q.op == OP_SET) sentOk = proto.setBrightness(c->id, q.param, c->func == 190, c->func == 185 || c->func == 205);
  else if (q.op == OP_TEMP) {
    Setpoint sp = chanSetpoint(*c);
    int hi = q.param + (sp.hi - sp.lo);   // w trybie grzanie + chlodzenie przesuwamy caly zakres
    sentOk = proto.setTemperature(c->id, !sp.cool, q.param * 10, sp.cool || sp.dual, (sp.dual ? hi : q.param) * 10);
  } else sentOk = proto.executeAction(c->id, action);
  if (!sentOk) { announce(u.name, "komenda nie powiodła się"); return; }
  if (u.event == CE_NONE) __atomic_fetch_or(&sentMask, 1u << used, __ATOMIC_RELAXED);
  char t[48];
  const char *what = action == ACTION_TURN_ON ? "włącz" : action == ACTION_TURN_OFF ? "wyłącz" : chanOpLabel(c->func, q.op);
  if (q.op == OP_SET) snprintf(t, sizeof(t), "ustawiam %d%%", q.param);
  else if (q.op == OP_TEMP) snprintf(t, sizeof(t), "ustawiam %s%d,%d °C", q.param < 0 ? "-" : "", abs(q.param) / 10, abs(q.param) % 10);
  else if (q.op == OP_MANUAL || q.op == OP_PROGRAM) snprintf(t, sizeof(t), q.op == OP_MANUAL ? "tryb ręczny" : "tryb programu");
  else snprintf(t, sizeof(t), "wysłano %s", q.op == OP_STOP ? "stop" : what);
  announce(u.name, t);
}

static void failQueuedCommands(const char *why) {
  QCmd c;
  while (xQueueReceive(cmdQ, &c, 0) == pdTRUE) {
    snprintf(suplaStatus.cmdMsg, sizeof(suplaStatus.cmdMsg), "Komenda: %s", why);
    suplaStatus.cmdSeq = suplaStatus.cmdSeq + 1;
  }
}

static String cleanHost() {
  String s = cfg.server;
  s.trim();
  s.replace("https://", "");
  s.replace("http://", "");
  int sl = s.indexOf('/');
  if (sl > 0) s = s.substring(0, sl);
  int col = s.indexOf(':');
  if (col > 0) s = s.substring(0, col);
  return s;
}

// ---- sprawdzenie identyfikatora dostepu (reset hasla do strony) ----
static volatile bool verifyWanted = false;
static volatile SuplaVerify verifyState = SV_IDLE;
static int verifyId = 0;
static String verifyPwd;

SuplaVerify suplaVerifyState() { return verifyState; }

bool suplaVerifyStart(int accessId, const String &password) {
  if (verifyState == SV_BUSY || accessId <= 0 || !password.length() || !configHasSupla()) return false;
  verifyId = accessId;
  verifyPwd = password;
  verifyState = SV_BUSY;
  verifyWanted = true;
  return true;
}

// Kanal, ktory ten panel na pewno widzi: po nim serwer rozpoznaje wlasciwe konto
static int32_t knownChannel() {
  xSemaphoreTake(mux, portMAX_DELAY);
  int32_t id = snapCount ? snap[0].id : 0;
  xSemaphoreGive(mux);
  CfgLock lock;
  return id ? id : cfg.chCount ? (int32_t)cfg.ch[0].id : 0;
}

static SuplaVerify verifyNow() {
  int32_t ch = knownChannel();
  if (!ch || WiFi.status() != WL_CONNECTED) return SV_NET;
  String host = cleanHost();
  for (int attempt = 0; attempt < 2; attempt++) {       // druga proba po uzgodnieniu starszej wersji protokolu
    tls.stop();
    tls.setInsecure();
    tls.setHandshakeTimeout(12);
    if (!tls.connect(host.c_str(), SUPLA_PORT)) return SV_NET;
    SuplaProtoIO io = {ioRead, ioWrite, nullptr};
    bool sent = proto.beginVerify(io, verifyId, verifyPwd.c_str(), cfg.guid, cfg.authKey, host.c_str(), ch);
    uint32_t t0 = millis();
    while (sent && !proto.verifyDone() && proto.state() != SP_VERSION_ERROR && millis() - t0 < 15000 && proto.iterate()) vTaskDelay(pdMS_TO_TICKS(20));
    bool done = proto.verifyDone(), version = proto.state() == SP_VERSION_ERROR;
    int code = proto.verifyCode();
    proto.end();
    tls.stop();
    if (done) { logf("SUPLA: sprawdzenie identyfikatora %d: kod %d", verifyId, code); return suplaVerifyResult(code); }
    if (!version) break;
  }
  return SV_NET;
}

// czeka, w tym czasie odrzuca komendy (brak polaczenia)
static void waitWithoutConnection(uint32_t ms, const char *why) {
  for (uint32_t t = 0; t < ms && !verifyWanted; t += 200) {
    failQueuedCommands(why);
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

static void clientTask(void *) {
  uint32_t backoff = 3000;
  for (;;) {
    if (verifyWanted) {
      verifyWanted = false;
      SuplaVerify v = verifyNow();
      verifyPwd = "";
      verifyState = v;
    }
    if (!configHasSupla()) {
      setLink(SL_NO_CONFIG, 0, "wpisz serwer i e-mail konta SUPLA w konfiguracji");
      waitWithoutConnection(600, "brak konfiguracji");
      continue;
    }
    if (WiFi.status() != WL_CONNECTED) {
      setLink(SL_NO_WIFI, 0, "brak Wi-Fi");
      waitWithoutConnection(600, "brak Wi-Fi");
      continue;
    }

    setLink(SL_CONNECTING, 0, "łączenie z serwerem SUPLA");
    String host = cleanHost();
    tls.stop();
    tls.setInsecure();  // bez weryfikacji certyfikatu serwera (patrz README)
    tls.setHandshakeTimeout(12);
    if (!tls.connect(host.c_str(), SUPLA_PORT)) {
      char eb[100] = "";
      tls.lastError(eb, sizeof(eb));
      String msg = "nie można połączyć z " + host + ":" + String(SUPLA_PORT) + " [" + eb + "]";
      logf("SUPLA: %s", msg.c_str());
      setLink(SL_ERROR, -1, msg);
      waitWithoutConnection(backoff, "brak połączenia z SUPLA");
      if (backoff < 60000) backoff *= 2;
      continue;
    }

    SuplaProtoIO io = {ioRead, ioWrite, nullptr};
    lastRxMs = millis();
    if (!proto.begin(io, cfg.email.c_str(), cfg.suplaPass.c_str(), cfg.guid, cfg.authKey, "Supla Watch ESP32-C6", host.c_str())) {
      setLink(SL_ERROR, -3, "błąd inicjalizacji klienta SUPLA");
      proto.end();
      tls.stop();
      waitWithoutConnection(backoff, "brak połączenia z SUPLA");
      continue;
    }

    uint32_t sessionStart = millis();
    uint32_t lastCounter = 0xFFFFFFFF, lastActionSeq = 0, lastTokenSeq = proto.tokenSeq();
    bool announced = false;
    String endReason = "połączenie zamknięte przez serwer";
    int endCode = -2;

    for (;;) {
      if (WiFi.status() != WL_CONNECTED) { endReason = "utracono Wi-Fi"; break; }
      if (verifyWanted) break;
      if (!proto.iterate()) break;

      SuplaProtoState st = proto.state();
      if (st == SP_REJECTED) {
        endCode = proto.resultCode();
        endReason = suplaProtoResultText(endCode);
        setLink(SL_ERROR, endCode, endReason);
        backoff = 30000;  // nie zasypuj serwera ponownymi probami
        break;
      }
      if (st == SP_VERSION_ERROR) { endReason = "uzgadnianie wersji protokołu z serwerem"; endCode = -4; backoff = 3000; break; }

      if (st == SP_REGISTERED) {
        if (!announced) {
          announced = true;
          backoff = 3000;
          setLink(SL_OK, 0, "zarejestrowano jako aplikacja, kanałów: " + String(proto.channelCount()));
          logf("SUPLA: zarejestrowano, kanalow: %d", proto.channelCount());
        }
        proto.pingIfNeeded(millis());

        QCmd c;
        while (xQueueReceive(cmdQ, &c, 0) == pdTRUE) runCmd(c);

        if (secondPending && (int32_t)(millis() - secondDueMs) >= 0) openSecondNow();

        if (tokenWanted) { tokenWanted = false; proto.requestToken(); }
        if (proto.tokenSeq() != lastTokenSeq) {
          lastTokenSeq = proto.tokenSeq();
          xSemaphoreTake(mux, portMAX_DELAY);
          snprintf(cloudTok, sizeof(cloudTok), "%s", proto.cloudToken());
          cloudTokAt = millis();
          cloudTokLife = proto.tokenLifetime() > 86400UL * 20 ? 86400UL * 20 : proto.tokenLifetime();   // bez przepelnienia licznika ms
          xSemaphoreGive(mux);
          tokenAnswers = tokenAnswers + 1;
        }

        if (proto.actionSeq() != lastActionSeq) {  // wynik akcji z serwera
          lastActionSeq = proto.actionSeq();
          if (proto.actionResult() != 3 /* SUPLA_RESULTCODE_TRUE */) {
            snprintf(suplaStatus.cmdMsg, sizeof(suplaStatus.cmdMsg), "Serwer odrzucił komendę (kod %d)", proto.actionResult());
            suplaStatus.cmdSeq = suplaStatus.cmdSeq + 1;
            logf("SUPLA: akcja odrzucona, kod %d", proto.actionResult());
          }
        }
        if (millis() - lastRxMs > (uint32_t)(proto.activityTimeout() + 30) * 1000UL) {
          endReason = "serwer przestał odpowiadać";
          break;
        }
      } else {
        failQueuedCommands("brak połączenia z SUPLA");
        if (millis() - sessionStart > 20000) { endReason = "brak odpowiedzi na rejestrację"; endCode = -5; break; }
      }

      // po ponownym polaczeniu nie kasuj listy na ekranie, zanim serwer przysle nowa
      if (st == SP_REGISTERED && proto.channelCount() > 0 && (proto.changeCounter() != lastCounter || suplaChannelCount() != proto.channelCount())) {
        lastCounter = proto.changeCounter();
        publishSnapshot();
      }
      vTaskDelay(pdMS_TO_TICKS(20));
    }

    if (secondPending) logf("SUPLA: anulowano oczekujace otwarcie drugiej bramy (rozlaczono)");
    secondPending = false;
    proto.end();
    tls.stop();
    if (verifyWanted) { setLink(SL_CONNECTING, 0, "sprawdzanie identyfikatora dostępu"); continue; }
    logf("SUPLA: rozlaczono - %s", endReason.c_str());
    setLink(SL_ERROR, endCode, endReason);
    waitWithoutConnection(backoff, "brak połączenia z SUPLA");
  }
}

void suplaBegin() {
  mux = xSemaphoreCreateMutex();
  cmdQ = xQueueCreate(8, sizeof(QCmd));
  suplaStatus.link = configHasSupla() ? SL_CONNECTING : SL_NO_CONFIG;
  xTaskCreate(clientTask, "supla", 16384, nullptr, 3, nullptr);
}

void suplaSend(ChanOp op, int used, int param) {
  CfgLock lock;
  if (op != OP_BOTH && (used < 0 || used >= cfg.chCount)) return;
  QCmd c = {op, op == OP_BOTH ? 0 : cfg.ch[used].id, (int16_t)param};
  if (cmdQ) xQueueSend(cmdQ, &c, 0);
}
