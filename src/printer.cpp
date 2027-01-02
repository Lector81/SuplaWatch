#include "printer.h"
#include "config.h"
#include "eventlog.h"
#include "groq_tls.h"
#include "http_body.h"
#include <WiFi.h>

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static PrinterData data[MAX_PRINTERS], lastOn[MAX_PRINTERS];   // lastOn: ostatni odczyt, gdy drukarka byla online
static uint32_t onAt[MAX_PRINTERS];                            // kiedy ostatnio byla online
static char pinned[MAX_PRINTERS][40];                          // drukarki z nieprzeczytanym powiadomieniem
static PrinterData evData[MAX_PRINTERS];                       // zdarzenia czekaja osobno: dwie drukarki moga skonczyc w tym samym odczycie
static PrEvent ev[MAX_PRINTERS];
static volatile int count = 0;
static volatile uint32_t rev = 1, okAt = 0;
static const char *volatile lastErr = "";
static volatile bool running = false, enabled = false;         // running: dziala zadanie odczytu
static PrinterAddr addr = {};                                 // zmienia go tylko printerTick(), pod blokada mux
static volatile uint32_t epoch = 0;                           // rosnie z kazda zmiana adresu: spozniony odczyt starego sie nie liczy
static volatile uint32_t nextAt = 0;
static const uint32_t EVERY_MS = 10000, RETRY_MS = 20000, KEEP_MS = 60000;      // KEEP: jak dlugo wolno pokazywac ostatni odczyt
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

void printerPin(int slot, const char *name) { snprintf(pinned[slot], sizeof(pinned[slot]), "%s", name); }

bool printerVisible(int i) {
  PrinterData p, on;
  // Bez danych nie wiadomo, czy drukarka jest wlaczona: karta zostaje i pokazuje "brak danych", zamiast znikac bez slowa.
  if (!printerGet(i, p)) return cfg.prShow != PV_PRINTING && i < printerCount();
  portENTER_CRITICAL(&mux);
  on = lastOn[i];
  uint32_t off = (millis() - onAt[i]) / 1000;
  portEXIT_CRITICAL(&mux);
  bool pin = false;
  for (int k = 0; k < MAX_PRINTERS; k++) pin |= pinned[k][0] && !strcmp(pinned[k], p.name);
  return printerShows(cfg.prShow, p, on, off, pin);
}

PrEvent printerTake(int &idx, PrinterData &p) {
  PrEvent e = PE_NONE;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < MAX_PRINTERS && e == PE_NONE; i++) {
    if (ev[i] == PE_NONE) continue;
    e = ev[i];
    p = evData[i];
    idx = i;
    ev[i] = PE_NONE;
  }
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

static void readPrinters() {
  PrinterAddr a;
  portENTER_CRITICAL(&mux);
  a = addr;
  uint32_t ep = epoch;
  portEXIT_CRITICAL(&mux);
  PrBody b = {(char *)malloc(BODY_STEP), 0, BODY_STEP, false};
  PrinterData *p = (PrinterData *)malloc(sizeof(PrinterData) * MAX_PRINTERS);
  const char *err = "";
  int n = -1, code = 0;
  if (!b.s || !p) err = "brak pamięci";
  else {
    b.s[0] = 0;
    GroqTls c;
    HttpBody h;
    if (!c.connectPlain(a.host, a.port)) {
      code = c.lastError();
      err = "brak połączenia z menedżerem drukarek";
    } else {
      char pt[8] = "";
      if (a.port != 80) snprintf(pt, sizeof(pt), ":%u", a.port);
      String req = String("GET /monitor.json HTTP/1.1\r\nHost: ") + a.host + pt + "\r\nUser-Agent: SuplaWatch\r\nAccept: application/json\r\nConnection: close\r\n\r\n";
      uint8_t buf[256];
      uint32_t t0 = millis();
      int k;
      bool ok = c.print(req) && c.flush();
      while (ok && !h.done() && millis() - t0 < 15000 && (k = c.read(buf, sizeof(buf))) > 0) ok = h.feed(buf, k, onBody, &b);
      code = h.status;
      if (b.noMem) err = "brak pamięci";
      else if (code >= 301 && code <= 308) err = "ten adres przekierowuje na inną stronę, sprawdź port";
      else if (code == 403 || code == 503) err = "menedżer nie wpuszcza panelu, sprawdź w nim opcję Publiczny monitor.json";
      else if (code == 404) err = "pod tym adresem nie ma danych drukarek, sprawdź w menedżerze opcję Publiczny monitor.json";
      else if (code != 200) err = code ? "menedżer drukarek odrzucił zapytanie" : "menedżer drukarek nie odpowiada";
      else if ((n = printersParse(b.s, p, MAX_PRINTERS)) < 0) err = "niezrozumiała odpowiedź menedżera drukarek";
    }
    c.stop();
  }
  bool stale = ep != epoch;
  if (!*err && !stale) {
    portENTER_CRITICAL(&mux);
    bool diff = n != count || !okAt || millis() - okAt >= KEEP_MS;
    for (int i = 0; i < n; i++) {
      // Ta sama nazwa na tym samym miejscu = ta sama drukarka; pierwszy odczyt niczego nie oglasza.
      if (i < count && okAt && !strcmp(data[i].name, p[i].name)) {
        PrEvent e = printerEvent(lastOn[i], p[i]);
        if (e != PE_NONE) { ev[i] = e; evData[i] = p[i]; }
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
  if (stale) return;
  static uint32_t loggedEp = 0;
  if (strcmp(err, lastErr) || loggedEp != ep) {
    loggedEp = ep;
    logf("drukarki: %s (%s:%u, kod %d, wolna pamiec %u)", *err ? err : "odczyt dziala", a.host, a.port, code, (unsigned)ESP.getFreeHeap());
    rev = rev + 1;
  }
  lastErr = err;
  nextAt = millis() + (*err ? RETRY_MS : EVERY_MS);
}

// Wlasne zadanie, zeby laczenie z nieodpowiadajacym serwerem nie wstrzymywalo ekranu ani dzwieku
static void printerTask(void *) {
  while (enabled) {
    if ((int32_t)(millis() - nextAt) >= 0 && WiFi.status() == WL_CONNECTED) readPrinters();
    delay(200);
  }
  running = false;
  vTaskDelete(nullptr);
}

void printerTick() {
  static uint32_t gen = 0;
  static bool first = true, fresh = false;
  if (gen != cfgGen || first) {
    first = false;
    gen = cfgGen;
    PrinterAddr a = {};
    bool want = printerAddr(cfg.prAddr.c_str(), a);
    if (want != enabled || strcmp(a.host, addr.host) || a.port != addr.port) {      // inny adres: od nowa
      portENTER_CRITICAL(&mux);
      addr = a;
      enabled = want;
      epoch = epoch + 1;
      count = 0;
      okAt = 0;
      for (PrEvent &e : ev) e = PE_NONE;
      rev = rev + 1;
      portEXIT_CRITICAL(&mux);
      lastErr = "";
      nextAt = millis();
    }
  }
  bool f = okAt && millis() - okAt < KEEP_MS;      // dane wlasnie sie zestarzaly: odswiez ekran
  if (f != fresh) { fresh = f; rev = rev + 1; }
  if (!enabled || running) return;
  running = true;
  if (xTaskCreate(printerTask, "drukarki", 5120, nullptr, 1, nullptr) != pdPASS) {
    running = false;
    if (!*lastErr) { lastErr = "brak pamięci"; logf("drukarki: brak pamieci na zadanie"); rev = rev + 1; }
  }
}
