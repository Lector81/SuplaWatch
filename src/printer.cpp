#include "printer.h"
#include "config.h"
#include "eventlog.h"
#include "http_body.h"
#include <WiFi.h>

// Wlasne zadanie, zeby laczenie z nieodpowiadajacym serwerem nie wstrzymywalo ekranu ani dzwieku.
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static PrinterData data[MAX_PRINTERS], lastOn[MAX_PRINTERS];   // lastOn: ostatni odczyt, gdy drukarka byla online
static uint32_t onAt[MAX_PRINTERS];                            // kiedy ostatnio byla online
static char pinned[40] = "";
static PrinterData evData;
static volatile PrEvent ev = PE_NONE;
static volatile int count = 0;
static volatile uint32_t rev = 1, okAt = 0;
static const char *volatile lastErr = "";
static volatile bool running = false, enabled = false;
static const uint32_t EVERY_MS = 10000, RETRY_MS = 20000, KEEP_MS = 60000;
static const int BODY_MAX = 6144, BODY_STEP = 1024;            // bufor rosnie w miare potrzeby: jedna drukarka to ok. 1 KB

uint32_t printerRev() { return rev; }
const char *printerError() { return lastErr; }
int printerCount() { return !enabled ? 0 : count > 0 ? count : 1; }

bool printerGet(int i, PrinterData &p) {
  portENTER_CRITICAL(&mux);
  bool ok = enabled && i >= 0 && i < count && okAt && millis() - okAt < KEEP_MS;
  if (ok) p = data[i];
  portEXIT_CRITICAL(&mux);
  return ok;
}

void printerPin(const char *name) { snprintf(pinned, sizeof(pinned), "%s", name ? name : ""); }

bool printerVisible(int i) {
  PrinterData p, on;
  // Bez danych nie wiadomo, czy drukarka jest wlaczona: karta zostaje i pokazuje "brak danych", zamiast znikac bez slowa.
  if (!printerGet(i, p)) return cfg.prShow != PV_PRINTING && i < printerCount();
  portENTER_CRITICAL(&mux);
  on = lastOn[i];
  uint32_t off = (millis() - onAt[i]) / 1000;
  portEXIT_CRITICAL(&mux);
  return printerShows(cfg.prShow, p, on, off, pinned[0] && !strcmp(pinned, p.name));
}

PrEvent printerTake(PrinterData &p) {
  portENTER_CRITICAL(&mux);
  PrEvent e = ev;
  if (e != PE_NONE) p = evData;
  ev = PE_NONE;
  portEXIT_CRITICAL(&mux);
  return e;
}

struct PrBody { char *s; int n, size; bool noMem; };
static bool onBody(const uint8_t *d, int n, void *ctx) {
  PrBody *b = (PrBody *)ctx;
  if (b->n + n >= BODY_MAX) return false;
  while (b->n + n >= b->size) {
    char *s = (char *)realloc(b->s, b->size + BODY_STEP);
    if (!s) { b->noMem = true; return false; }
    b->s = s;
    b->size += BODY_STEP;
  }
  memcpy(b->s + b->n, d, n);
  b->s[b->n += n] = 0;
  return true;
}

static const char *fetch(const char *host, uint16_t port) {
  PrBody b = {(char *)malloc(BODY_STEP), 0, BODY_STEP, false};
  PrinterData *p = (PrinterData *)malloc(sizeof(PrinterData) * MAX_PRINTERS);
  const char *err = "";
  int n = -1;
  if (!b.s || !p) err = "brak pamięci";
  else {
    b.s[0] = 0;
    WiFiClient c;
    HttpBody h;
    if (!c.connect(host, port, 4000)) err = "brak połączenia z menedżerem drukarek";
    else {
      char pt[8] = "";
      if (port != 80) snprintf(pt, sizeof(pt), ":%u", port);
      c.printf("GET /monitor.json HTTP/1.1\r\nHost: %s%s\r\nUser-Agent: SuplaWatch\r\nConnection: close\r\n\r\n", host, pt);
      uint8_t buf[256];
      uint32_t t0 = millis();
      bool ok = true;
      while (ok && !h.done() && millis() - t0 < 5000) {
        int k = c.available() ? c.read(buf, sizeof(buf)) : 0;
        if (k > 0) ok = h.feed(buf, k, onBody, &b);
        else if (!c.connected()) break;
        else delay(10);
      }
      if (b.noMem) err = "brak pamięci";
      else if (h.status >= 301 && h.status <= 308) err = "ten adres działa tylko przez https, wpisz adres domowy, np. 192.168.1.10:8088";
      else if (h.status == 404) err = "pod tym adresem nie ma danych drukarek, sprawdź w menedżerze opcję Publiczny monitor.json";
      else if (h.status != 200) err = h.status ? "menedżer drukarek odrzucił zapytanie" : "menedżer drukarek nie odpowiada";
      else if ((n = printersParse(b.s, p, MAX_PRINTERS)) < 0) err = "niezrozumiała odpowiedź menedżera drukarek";
    }
    c.stop();
  }
  if (!*err) {
    portENTER_CRITICAL(&mux);
    bool diff = n != count || !okAt || millis() - okAt >= KEEP_MS;
    for (int i = 0; i < n; i++) {
      // Ta sama nazwa na tym samym miejscu = ta sama drukarka; pierwszy odczyt niczego nie oglasza.
      if (i < count && okAt && !strcmp(data[i].name, p[i].name)) {
        PrEvent e = printerEvent(lastOn[i], p[i]);
        if (e != PE_NONE) { ev = e; evData = p[i]; }
      } else lastOn[i].state = PS_OFFLINE;
      if (p[i].state != PS_OFFLINE) { lastOn[i] = p[i]; onAt[i] = millis(); }
      if (memcmp(&data[i], &p[i], sizeof(PrinterData))) { data[i] = p[i]; diff = true; }
    }
    count = n;
    okAt = millis();                         // bez "| 1": chwila z przyszlosci wygladalaby na przestarzale dane
    if (diff) rev = rev + 1;
    portEXIT_CRITICAL(&mux);
  }
  free(p);
  free(b.s);
  return err;
}

static void printerTask(void *) {
  uint32_t gen = cfgGen - 1, next = millis();
  char host[64] = "";
  uint16_t port = 0;
  for (;;) {
    if (gen != cfgGen) {
      gen = cfgGen;
      char h[64] = "";
      uint16_t pt = 0;
      { CfgLock l; if (!printerAddr(cfg.prAddr.c_str(), h, sizeof(h), pt)) h[0] = 0; }
      if (strcmp(h, host) || pt != port) {      // inny adres: zaczynamy od nowa
        portENTER_CRITICAL(&mux);
        count = 0;
        okAt = 0;
        ev = PE_NONE;
        rev = rev + 1;
        portEXIT_CRITICAL(&mux);
        lastErr = "";
        strcpy(host, h);
        port = pt;
        next = millis();
      }
    }
    if (!host[0]) break;
    if ((int32_t)(millis() - next) >= 0 && WiFi.status() == WL_CONNECTED) {
      const char *e = fetch(host, port);
      if (strcmp(e, lastErr)) { logf("drukarki: %s (%s:%u, wolna pamiec %u)", *e ? e : "odczyt dziala", host, port, (unsigned)ESP.getFreeHeap()); rev = rev + 1; }
      lastErr = e;
      next = millis() + (*e ? RETRY_MS : EVERY_MS);
    }
    static bool fresh = false;                  // dane wlasnie sie zestarzaly: odswiez ekran
    bool f = okAt && millis() - okAt < KEEP_MS;
    if (f != fresh) { fresh = f; rev = rev + 1; }
    delay(200);
  }
  running = false;
  vTaskDelete(nullptr);
}

void printerTick() {
  static uint32_t gen = 0;
  static bool want = false, first = true;
  if (gen != cfgGen || first) {
    first = false;
    gen = cfgGen;
    char h[64];
    uint16_t p;
    want = printerAddr(cfg.prAddr.c_str(), h, sizeof(h), p);
    if (enabled != want) { enabled = want; rev = rev + 1; }
  }
  if (!want || running) return;
  running = true;
  if (xTaskCreate(printerTask, "drukarki", 5120, nullptr, 1, nullptr) != pdPASS) {
    running = false;
    if (!*lastErr) { lastErr = "brak pamięci"; logf("drukarki: brak pamieci na zadanie"); rev = rev + 1; }
  }
}
