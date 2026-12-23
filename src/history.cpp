#include "history.h"
#include "audio.h"
#include "cloud_parse.h"
#include "config.h"
#include "eventlog.h"
#include "groq_tls.h"
#include "histring.h"
#include "http_body.h"
#include "storage.h"
#include "supla_api.h"
#include <LittleFS.h>
#include <time.h>

static HistFile work;                      // bufor roboczy, chroniony przez mux
static SemaphoreHandle_t mux = nullptr;
static volatile uint32_t rev = 0, stateId = 0;
static volatile HistState state = HS_IDLE;

uint32_t historyRev() { return rev; }
HistState historyState(uint32_t id) { return stateId == id ? state : HS_IDLE; }
static void setState(uint32_t id, HistState s) { stateId = id; state = s; rev = rev + 1; }

struct Lock {
  Lock() { if (!mux) mux = xSemaphoreCreateMutex(); xSemaphoreTake(mux, portMAX_DELAY); }   // pierwsze uzycie: zadanie loop
  ~Lock() { xSemaphoreGive(mux); }
};

static String pathOf(uint32_t id) { return "/h" + String((unsigned long)id) + ".bin"; }

static void load(uint32_t id) {
  work.clear();
  if (!storageReady() || !LittleFS.exists(pathOf(id))) return;
  File f = LittleFS.open(pathOf(id), "r");
  if (!f || f.read((uint8_t *)&work, sizeof(work)) != sizeof(work) || !work.valid()) work.clear();
}
static void save(uint32_t id) {
  if (!storageReady()) return;
  File f = LittleFS.open(pathOf(id), "w");
  if (!f || f.write((const uint8_t *)&work, sizeof(work)) != sizeof(work)) logf("historia: blad zapisu kanalu %lu", (unsigned long)id);
}

void historyColumns(uint32_t id, uint32_t now, int days, int16_t *lo, int16_t *hi, int n) {
  Lock l;
  load(id);
  histColumns(work, now, days, lo, hi, n);
}

// ---------------- Wlasny zapis panelu (zapas) ----------------
struct Acc { uint32_t id, slot; float sum[3]; uint16_t n[3]; };    // trzy dziesieciominutowki jednego przedzialu
static Acc acc[MAX_USED];

static void store(const Acc &a) {
  Lock l;
  load(a.id);
  float sum = 0;
  int n = 0;
  for (int k = 0; k < 3; k++) {
    if (!a.n[k]) continue;
    if (work.fine.at(a.slot * 3 + k) == HIST_NONE) work.fine.put(a.slot * 3 + k, (int16_t)lroundf(a.sum[k] / a.n[k] * 10));
    sum += a.sum[k];
    n += a.n[k];
  }
  if (n && work.coarse.at(a.slot) == HIST_NONE) work.coarse.put(a.slot, (int16_t)lroundf(sum / n * 10));   // danych z chmury nie nadpisujemy
  save(a.id);
}

void historyTick() {
  static uint32_t lastMs = 0;
  static int next = 0;
  if (next == 0) {
    if (millis() - lastMs < 30000) return;
    lastMs = millis();
  }
  int i = next;                                   // jeden kanal na obieg petli: zapis do flash nie zatrzymuje dotyku na dlugo
  next = i + 1 < cfg.chCount ? i + 1 : 0;
  time_t now = time(nullptr);
  SuplaUsed u;
  if (now < 1700000000 || i >= cfg.chCount || !suplaUsedGet(i, u)) return;
  if (!u.tempId) return;                          // termometr albo termostat z przypisanym termometrem
  uint32_t slot = (uint32_t)now / HistFile::COARSE;
  Acc &a = acc[i];
  if (a.id != u.tempId) { a = Acc(); a.id = u.tempId; a.slot = slot; }
  if (a.slot != slot) {
    if (a.n[0] || a.n[1] || a.n[2]) store(a);
    a = Acc(); a.id = u.tempId; a.slot = slot;
  }
  if (u.hasTemp && suplaStatus.link == SL_OK) {
    int k = ((uint32_t)now % HistFile::COARSE) / HistFile::FINE;
    a.sum[k] += u.temp;
    a.n[k]++;
  }
}

// ---------------- SUPLA Cloud ----------------
static const uint32_t REFRESH_MS = 5 * 60000;     // nie pytaj czesciej o ten sam kanal i okres
struct Done { uint32_t id, at; uint8_t days; };
static Done done[MAX_USED];

void historyRequest(uint32_t id, int days) {
  for (const Done &d : done) if (d.id == id && d.days >= days && millis() - d.at < REFRESH_MS) return;
  if (state == HS_LOADING || suplaStatus.link != SL_OK || time(nullptr) < 1700000000) return;
  setState(id, HS_LOADING);
  if (!audioHistory(id, days)) setState(id, HS_FAILED);
}

struct Rx {
  HistFile *h;
  HttpBody *http;
  CloudRows rows;
  HistAvg<1440> c;
  HistAvg<144> f;
  String msg;
};
static void onRow(uint32_t t, float v, void *ctx) {
  Rx *r = (Rx *)ctx;
  int x = (int)lroundf(v * 10);
  r->c.add(r->h->coarse, t / HistFile::COARSE, x);
  r->f.add(r->h->fine, t / HistFile::FINE, x);
}
static bool onBody(const uint8_t *d, int n, void *ctx) {
  Rx *r = (Rx *)ctx;
  if (r->http->status == 200) r->rows.feed((const char *)d, n, onRow, r);
  else for (int i = 0; i < n && r->msg.length() < 80; i++) r->msg += d[i] >= 0x20 ? (char)d[i] : ' ';
  return true;
}

// Jedno zapytanie. Zwraca kod HTTP albo wartosc ujemna; rows = liczba otrzymanych wierszy
static int fetchPage(uint32_t id, uint32_t after, const String &token, const String &host, uint16_t port, Rx &rx, String &err) {
  GroqTls c;
  if (!c.connect(host.c_str(), port)) { err = "brak polaczenia z " + host + " (blad " + String(c.lastError()) + ")"; return -1; }
  String req = "GET /api/3/channels/" + String((unsigned long)id) + "/measurement-logs?order=ASC&limit=5000&afterTimestamp=" + String((unsigned long)after) +
               " HTTP/1.1\r\nHost: " + host + "\r\nAuthorization: Bearer " + token + "\r\nAccept: application/json\r\nUser-Agent: SuplaWatch\r\nConnection: close\r\n\r\n";
  if (!c.print(req) || !c.flush()) { err = "blad wysylania"; return -1; }
  HttpBody h;
  rx.http = &h;
  rx.msg = "";
  uint8_t buf[512];
  int n;
  bool ok = true;
  uint32_t t0 = millis();
  while (ok && !h.done() && millis() - t0 < 45000 && (n = c.read(buf, sizeof(buf))) > 0) ok = h.feed(buf, n, onBody, &rx);
  if (h.status != 200 && h.status) { err = "odpowiedz " + String(h.status) + ": " + rx.msg; return h.status; }
  if (!ok || !h.endOk()) { err = "niepelna odpowiedz"; return -1; }
  return h.status;
}

void historyFetch(uint32_t id, int days) {
  uint32_t t0 = millis(), now = (uint32_t)time(nullptr), want = now - (uint32_t)days * 86400, after;
  {
    Lock l;
    load(id);
    bool covered = work.cloudTo && work.cloudFrom <= want + 3600 && work.cloudTo >= want;
    after = covered ? work.cloudTo / HistFile::COARSE * HistFile::COARSE - 1 : want;   // ostatni przedzial jeszcze raz, bo mogl byc niepelny
  }
  HistFile *h = (HistFile *)malloc(sizeof(HistFile));
  String err;
  bool ok = false;
  uint32_t from = after, lastTime = 0;
  int total = 0;
  if (!h) err = "brak pamieci";
  else {
    h->clear();
    Rx rx = {h, nullptr, {}, {}, {}, ""};
    int retries = 0;
    for (int page = 0; page < 6; page++) {
      String token, host;
      uint16_t port = 443;
      if (!suplaCloudToken(token, host, port, err)) break;
      rx.rows.rows = 0;
      int code = fetchPage(id, after, token, host, port, rx, err);
      if (code == 401 && retries++ == 0) { suplaCloudTokenDrop(); continue; }   // token wygasl: popros o nowy, jak aplikacja
      if (code != 200) break;
      total += rx.rows.rows;
      if (rx.rows.lastTime) lastTime = rx.rows.lastTime;
      ok = true;
      if (rx.rows.rows < 5000 || rx.rows.lastTime <= after) break;             // to byla ostatnia strona
      after = rx.rows.lastTime;
    }
    rx.c.flush(h->coarse);
    rx.f.flush(h->fine);
  }
  if (ok) {
    Lock l;
    load(id);
    histMerge(work.coarse, h->coarse);
    histMerge(work.fine, h->fine);
    if (!work.cloudTo || from < work.cloudFrom || from > work.cloudTo) work.cloudFrom = from;
    if (lastTime > work.cloudTo) work.cloudTo = lastTime;
    else if (!work.cloudTo) work.cloudTo = from + 1;
    save(id);
    Done *slot = &done[0];
    for (Done &d : done) { if (d.id == id || !d.id) { slot = &d; break; } if (d.at < slot->at) slot = &d; }
    *slot = {id, millis(), (uint8_t)days};
    logf("historia: kanal %lu, %d pomiarow z SUPLA Cloud w %lu ms", (unsigned long)id, total, (unsigned long)(millis() - t0));
  } else logf("historia: kanal %lu: %s", (unsigned long)id, err.c_str());
  free(h);
  setState(id, ok ? HS_IDLE : HS_FAILED);
}
