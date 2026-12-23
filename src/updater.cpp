#include "updater.h"
#include "audio.h"
#include "eventlog.h"
#include "groq_tls.h"
#include "http_body.h"
#include "ota.h"
#include "update_info.h"
#include "update_key.h"
#include "version.h"
#include <WiFi.h>
extern "C" {
#include "bearssl.h"
}

static volatile UpdState state = UP_IDLE;
static volatile uint32_t rev = 0;
static volatile int percent = 0;
static SemaphoreHandle_t mux = xSemaphoreCreateMutex();
static UpdateInfo info;            // zweryfikowany opis najnowszej wersji
static String message;

UpdState updaterState() { return state; }
uint32_t updaterRev() { return rev; }
int updaterPercent() { return percent; }
String updaterVersion() { xSemaphoreTake(mux, portMAX_DELAY); String s = info.version; xSemaphoreGive(mux); return s; }
String updaterMessage() { xSemaphoreTake(mux, portMAX_DELAY); String s = message; xSemaphoreGive(mux); return s; }

static void set(UpdState s, const String &msg = "") {
  xSemaphoreTake(mux, portMAX_DELAY);
  message = msg;
  xSemaphoreGive(mux);
  state = s;
  rev = rev + 1;
  if (s == UP_ERROR) logf("aktualizacja: %s", msg.c_str());
}

void updaterCheck() {
  if (state == UP_CHECKING || state == UP_DOWNLOADING || state == UP_DONE || otaActive()) return;
  if (WiFi.status() != WL_CONNECTED) { set(UP_ERROR, "Brak połączenia z Wi-Fi."); return; }
  set(UP_CHECKING);
  if (!audioUpdate(false)) set(UP_ERROR, "Panel jest zajęty. Spróbuj ponownie.");
}

void updaterInstall() {
  if (state != UP_AVAILABLE || otaActive()) return;
  percent = 0;
  set(UP_DOWNLOADING);
  if (!audioUpdate(true)) set(UP_ERROR, "Panel jest zajęty. Spróbuj ponownie.");
}

// Pobiera plik, idac za przekierowaniami (GitHub odsyla na inny serwer). sink dostaje tylko tresc pliku, od bajtu `from`.
enum Got : uint8_t { GOT_ALL, GOT_RETRY, GOT_REFUSED };      // RETRY = klopot z siecia, REFUSED = ponawianie nic nie da
struct Rx { HttpBody *h; HttpBody::Sink sink; void *ctx; uint32_t skip; bool refused; };
static bool onBody(const uint8_t *d, int n, void *c) {
  Rx *r = (Rx *)c;
  if (r->h->status != 200 && r->h->status != 206) return true;
  if (r->h->status == 200 && r->skip) {        // serwer nie umie wznawiac i przysyla plik od poczatku
    int k = (uint32_t)n < r->skip ? n : (int)r->skip;
    r->skip -= k;
    d += k;
    n -= k;
  }
  if (n > 0 && !r->sink(d, n, r->ctx)) r->refused = true;
  return !r->refused;
}

static Got request(String url, HttpBody::Sink sink, void *ctx, uint32_t from, String &err) {
  const int LOC = 2048;                       // adresy plikow GitHuba maja ponad 1000 znakow
  char *loc = (char *)malloc(LOC);
  uint8_t *buf = (uint8_t *)malloc(1024);
  Got res = GOT_RETRY;
  err = "";
  if (!loc || !buf) err = "Za mało pamięci.";
  else for (int hop = 0; hop < 6; hop++) {
    char host[100];
    uint16_t port;
    const char *path;
    if (!updSplitUrl(url.c_str(), host, sizeof(host), port, path)) { err = "Nieprawidłowy adres."; res = GOT_REFUSED; break; }
    GroqTls c;
    if (!c.connect(host, port)) {
      int e = c.lastError();
      err = e == -104 ? String("Nie można znaleźć adresu ") + host + " (DNS)." : String("Brak połączenia z ") + host + " (" + String(e) + ").";
      break;
    }
    String range = from ? "Range: bytes=" + String((int)from) + "-\r\n" : String("");
    if (!c.print(String("GET ") + path) ||
        !c.print(String(" HTTP/1.1\r\nHost: ") + host + "\r\nUser-Agent: SuplaWatch\r\nAccept: */*\r\n" + range + "Connection: close\r\n\r\n") || !c.flush()) {
      err = "Błąd wysyłania."; break;
    }
    HttpBody h;
    h.location = loc;
    h.locationMax = LOC;
    loc[0] = 0;
    Rx rx = {&h, sink, ctx, from, false};
    int n;
    bool good = true;
    while (good && !h.done() && (n = c.read(buf, 1024)) > 0) {      // read() sam konczy po 30 s ciszy
      good = h.feed(buf, n, onBody, &rx);
      if (h.status >= 300 && h.status < 400 && h.headersDone()) break;       // tresc przekierowania nas nie interesuje
    }
    if (h.status >= 300 && h.status < 400 && loc[0]) {
      url = loc[0] == '/' ? String("https://") + host + ":" + String((int)port) + loc : String(loc);
      continue;
    }
    if (rx.refused) { err = "Błąd odbioru."; res = GOT_REFUSED; }
    else if (h.status == 404) { err = "Na serwerze nie ma pliku aktualizacji."; res = GOT_REFUSED; }
    else if (h.status && h.status != 200 && h.status != 206) { err = "Serwer odpowiedział błędem " + String(h.status) + "."; res = h.status >= 500 || h.status == 429 ? GOT_RETRY : GOT_REFUSED; }
    else if (!good || !h.endOk()) err = "Pobieranie zostało przerwane.";
    else res = GOT_ALL;
    break;
  }
  if (res != GOT_ALL && !err.length()) { err = "Za dużo przekierowań."; res = GOT_REFUSED; }
  free(loc);
  free(buf);
  return res;
}

// Po klopotach z siecia probuje ponownie od miejsca przerwania (*got). Licznik prob zeruje sie, gdy cos przybylo.
static bool download(const String &url, HttpBody::Sink sink, void *ctx, const uint32_t *got, int tries, String &err) {
  uint32_t last = 0;
  for (int fail = 0;;) {
    uint32_t from = got ? *got : 0;
    Got g = request(url, sink, ctx, from, err);
    if (g == GOT_ALL) return true;
    if (g == GOT_REFUSED) return false;
    uint32_t now = got ? *got : 0;
    fail = now > last ? 1 : fail + 1;
    last = now;
    logf("aktualizacja: %s Pobrano %u B, proba %d/%d, wolna pamiec %u, sygnal %d dBm", err.c_str(), (unsigned)now, fail, tries,
         (unsigned)ESP.getFreeHeap(), (int)WiFi.RSSI());
    if (fail >= tries) return false;
    delay(2000 * fail);
    for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(500);      // Wi-Fi laczy sie samo
  }
}

static bool signatureOk(const char *text, const UpdateInfo &u) {
  br_sha256_context sc;
  uint8_t hash[32];
  br_sha256_init(&sc);
  br_sha256_update(&sc, text, u.signedLen);
  br_sha256_out(&sc, hash);
  br_ec_public_key pk;
  pk.curve = BR_EC_secp256r1;
  pk.q = const_cast<unsigned char *>(UPDATE_PUBKEY);
  pk.qlen = sizeof(UPDATE_PUBKEY);
  return br_ecdsa_vrfy_asn1_get_default()(br_ec_get_default(), hash, sizeof(hash), &pk, u.sig, u.sigLen) == 1;
}

struct TextBuf { char t[512]; int n; };
static bool onText(const uint8_t *d, int n, void *c) {
  TextBuf *b = (TextBuf *)c;
  if (n >= 10 && !memcmp(d, "SuplaWatch", 10)) b->n = 0;     // ponowna proba przysyla opis od poczatku
  if (b->n + n >= (int)sizeof(b->t)) return false;
  memcpy(b->t + b->n, d, n);
  b->n += n;
  b->t[b->n] = 0;
  return true;
}

struct FwRx { br_sha256_context sha; uint32_t got, size; };
static bool onFw(const uint8_t *d, int n, void *c) {
  FwRx *f = (FwRx *)c;
  if (f->got + n > f->size) return false;
  br_sha256_update(&f->sha, d, n);
  f->got += n;
  int p = (int)((uint64_t)f->got * 100 / f->size);
  if (p != percent) { percent = p; rev = rev + 1; }
  return otaWrite(d, n);
}

static String fileUrl(const char *name) {
  char base[200] = "";
  updBaseUrl(UPDATE_URL, base, sizeof(base));
  return String(base) + "/" + name;
}

void updaterRun(bool install) {
  String err;
  if (!install) {
    TextBuf b;
    b.n = 0;
    b.t[0] = 0;
    UpdateInfo u;
    if (!download(fileUrl("suplawatch.txt"), onText, &b, nullptr, 3, err)) { set(UP_ERROR, err); return; }
    if (!updParse(b.t, u)) { set(UP_ERROR, "Nieprawidłowy opis wersji na serwerze."); return; }
    if (!signatureOk(b.t, u)) { set(UP_ERROR, "Podpis wersji się nie zgadza. Nie instaluję."); return; }
    xSemaphoreTake(mux, portMAX_DELAY);
    info = u;
    xSemaphoreGive(mux);
    logf("aktualizacja: na serwerze %s, zainstalowana %s", u.version, APP_VERSION);
    set(verCompare(u.version, APP_VERSION) > 0 ? UP_AVAILABLE : UP_CURRENT);
    return;
  }
  UpdateInfo u = info;
  FwRx f;
  br_sha256_init(&f.sha);
  f.got = 0;
  f.size = u.size;
  otaBegin(u.size, true);
  if (!otaActive()) { set(UP_ERROR, "Trwa inna aktualizacja."); return; }
  WiFi.setSleep(WIFI_PS_NONE);          // oszczedzanie energii kilkukrotnie spowalnia pobieranie
  bool ok = download(fileUrl("SuplaWatch.bin"), onFw, &f, &f.got, 8, err);
  WiFi.setSleep(WIFI_PS_MIN_MODEM);
  if (!ok) {
    if (otaError().length()) err = otaError();
    otaAbort(err.c_str());
    set(UP_ERROR, err);
    return;
  }
  uint8_t hash[32];
  br_sha256_out(&f.sha, hash);
  if (f.got != f.size || memcmp(hash, u.sha256, 32) != 0) {      // sprawdzane PRZED przelaczeniem na nowa wersje
    otaAbort("Plik różni się od podpisanego.");
    set(UP_ERROR, "Plik różni się od podpisanego.");
    return;
  }
  if (!otaEnd()) { set(UP_ERROR, otaError()); return; }
  percent = 100;
  set(UP_DONE);
  delay(2500);          // ekran i strona zdaza pokazac wynik
  ESP.restart();
}
