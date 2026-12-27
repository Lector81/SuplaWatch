#include "weather.h"
#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "http_body.h"
#include "supla_api.h"
#include "weather_say.h"
#include "greeting.h"
#include "place_find.h"
#include <WiFi.h>

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
// [0] = miejscowosc z ustawien, [1] = inna, o ktora ktos zapytal glosem
struct Slot {
  WeatherData data;
  WeatherDay days[7];
  int dayCount;
  uint32_t at;                                 // 0 = brak danych
  int16_t lat, lon;                            // dla jakiego miejsca sa dane
};
static Slot slot[2];
static Place guest;                            // miejsce z pytania; zmieniane tylko, gdy nic nie czeka na odpowiedz
static volatile uint8_t job = 0;               // ktore dane pobiera weatherFetch()
static volatile bool busy = false;
static volatile uint32_t nextAt = 0;
static const char *volatile lastErr = "";
static const uint32_t EVERY_MS = 20 * 60000, RETRY_MS = 3 * 60000, KEEP_MS = 2 * 3600000;

const char *weatherError() { return lastErr; }

static bool slotGet(int i, int16_t lat, int16_t lon, WeatherData &w, uint32_t &age) {
  portENTER_CRITICAL(&mux);
  const Slot &s = slot[i];
  age = millis() - s.at;
  bool ok = s.at && s.lat == lat && s.lon == lon && age < KEEP_MS;
  w = s.data;
  portEXIT_CRITICAL(&mux);
  return ok;
}

bool weatherGet(WeatherData &w) {
  uint32_t age;
  return cfg.wxCity.length() && slotGet(0, cfg.wxLat, cfg.wxLon, w, age);
}

void weatherTick() {
  static uint32_t gen = 0;
  if (gen != cfgGen) { gen = cfgGen; nextAt = millis(); }      // moze zmieniono miejscowosc
  if (busy || cfg.wxChan || !cfg.wxCity.length() || (int32_t)(millis() - nextAt) < 0 || WiFi.status() != WL_CONNECTED || !audioIdle()) return;
  WeatherData w;
  static uint32_t last = 0;
  if (last && millis() - last < 60000 && weatherGet(w)) { nextAt = millis() + EVERY_MS; return; }   // zapis innych ustawien
  last = millis() | 1;
  busy = true;
  job = 0;
  if (!audioWeather()) { busy = false; nextAt = millis() + 5000; }
}

// ---- Odpowiedz na pytanie glosowe ----
static volatile int8_t asked = WQ_NONE;
static volatile uint32_t askedAt = 0;
static volatile bool away = false;             // pytanie o inne miasto
void weatherAsk(int8_t what, const Place *p) {
  if (asked != WQ_NONE) return;                // poprzednia odpowiedz jeszcze sie przygotowuje
  away = p && foldPl(p->name.c_str()) != foldPl(cfg.wxCity.c_str());
  if (away) guest = *p;
  askedAt = millis();
  asked = what;
}

static bool dayGet(const Slot &s, int32_t ymd, WeatherDay &d) {
  bool ok = false;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < s.dayCount && !ok; i++) if (s.days[i].ymd == ymd) { d = s.days[i]; ok = true; }
  portEXIT_CRITICAL(&mux);
  return ok;
}

bool weatherAnswer(String &say, String &note) {
  static bool tried = false;
  int8_t q = asked;
  if (q == WQ_NONE) return false;
  auto done = [&](const char *s, const char *n) { say = s; note = n; asked = WQ_NONE; tried = false; return true; };
  if (q == WQ_WHEN) return done("", "Głos: zapytaj o jutro albo o dzień tygodnia");
  if (q == WQ_WHERE) return done("Nie znam takiej miejscowości.", "Głos: nie znam takiej miejscowości");
  bool other = away;
  std::string s, n;
  float t = 0;
  char name[48] = "";
  bool sensor = !other && cfg.wxChan && suplaTemperature(cfg.wxChan, t, name, sizeof(name));
  time_t now = time(nullptr);
  struct tm tmv;
  localtime_r(&now, &tmv);
  std::string hi, hiNote;                    // powitanie: zawsze z data i godzina, pogoda tylko gdy jest znana
  if (q == WQ_GREET) {
    hi = greeting(tmv.tm_wday, tmv.tm_hour, tmv.tm_min) + " ";
    hiNote = hi.substr(0, hi.find('.')) + "! ";
  }
  if (!other && !cfg.wxCity.length()) {
    if (sensor && (q == WQ_NOW || q == WQ_GREET)) {
      int t10 = (int)lroundf(t * 10);
      char v[12];
      weatherTemp(v, sizeof(v), t10);
      return done((hi + name + ": " + degreesText(t10) + ".").c_str(), (hiNote + name + ": " + v + "°").c_str());
    }
    return q == WQ_GREET ? done(hi.c_str(), hiNote.c_str()) : done("", "Głos: ustaw miejscowość na stronie Ekran i dźwięk");
  }
  bool working = busy;                       // przed sprawdzeniem danych: pobranie moze sie wlasnie skonczyc
  WeatherData w;
  uint32_t age;
  bool have = other ? slotGet(1, guest.lat, guest.lon, w, age) : slotGet(0, cfg.wxLat, cfg.wxLon, w, age), fresh = have && age < EVERY_MS + 120000;
  if (!fresh && millis() - askedAt < 20000) {
    if (working) return false;
    if (!tried) {
      if (WiFi.status() != WL_CONNECTED || !audioIdle()) return false;
      busy = true;
      job = other;
      tried = audioWeather();
      if (!tried) busy = false;
      return false;
    }
  }
  if (!have && q == WQ_GREET) return done(hi.c_str(), hiNote.c_str());
  if (!have) return done("Nie udało się pobrać pogody.", "Nie udało się pobrać pogody");
  std::string where = other ? cityIn(guest.name.c_str()) : cfg.wxIn.length() ? cfg.wxIn.c_str() : cityIn(cfg.wxCity.c_str());
  if (q == WQ_NOW || q == WQ_GREET) {
    sayNow(where.c_str(), w.code, w.day, w.temp10, s, n);
    if (sensor) {                            // wlasny czujnik: jego odczyt jest wazniejszy niz wyliczona temperatura
      int t10 = (int)lroundf(t * 10);
      char v[12];
      weatherTemp(v, sizeof(v), t10);
      s = sayWeather(where.c_str(), w.code, w.day) + " " + name + ": " + degreesText(t10) + ".";
      n = std::string("Teraz ") + v + "°, " + skyText(w.code, w.day);
    }
  } else {
    WeatherDay d;
    if (!dayGet(slot[other], ymdAfter(now, q), d)) return done("Nie mam prognozy na ten dzień.", "Brak prognozy na ten dzień");
    sayDay(where.c_str(), q, tmv.tm_wday, d, s, n);
  }
  if (other) hiNote = guest.name + ": ";
  return done((hi + s).c_str(), (hiNote + n).c_str());
}

void weatherSkipped() {
  nextAt = millis() + RETRY_MS;
  busy = false;
}

struct Body { char s[2400]; int n; };
static bool onBody(const uint8_t *d, int n, void *ctx) {
  Body *b = (Body *)ctx;
  for (int i = 0; i < n && b->n < (int)sizeof(b->s) - 1; i++) b->s[b->n++] = (char)d[i];
  return true;
}

void weatherFetch() {
  static const char HOST[] = "api.open-meteo.com";
  const uint8_t j = job;
  int16_t lat = guest.lat, lon = guest.lon;
  if (!j) { CfgLock l; lat = cfg.wxLat; lon = cfg.wxLon; }
  char req[320];
  snprintf(req, sizeof(req),
           "GET /v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min"
           "&forecast_days=7&timezone=auto HTTP/1.1\r\nHost: %s\r\nUser-Agent: SuplaWatch\r\nConnection: close\r\n\r\n", lat / 100.0, lon / 100.0, HOST);
  const char *err = "";
  Body *b = (Body *)calloc(1, sizeof(Body));
  WiFiClient c;
  HttpBody h;
  WeatherData w;
  WeatherDay d[7];
  int dn = 0;
  if (!b) err = "brak pamięci";
  else if (!c.connect(HOST, 80, 6000)) err = "brak połączenia z serwisem pogody";
  else {
    c.print(req);
    uint8_t buf[256];
    uint32_t t0 = millis();
    bool ok = true;
    while (ok && !h.done() && millis() - t0 < 8000) {
      int n = c.available() ? c.read(buf, sizeof(buf)) : 0;
      if (n > 0) ok = h.feed(buf, n, onBody, b);
      else if (!c.connected()) break;
      else delay(10);
    }
    if (h.status != 200) err = h.status ? "serwis pogody odrzucił zapytanie" : "serwis pogody nie odpowiada";
    else if (!weatherParse(b->s, w)) err = "niezrozumiała odpowiedź serwisu pogody";
    else dn = weatherDays(b->s, d, 7);
  }
  c.stop();
  free(b);
  if (!*err) {
    portENTER_CRITICAL(&mux);
    Slot &s = slot[j];
    s.data = w;
    for (int i = 0; i < dn; i++) s.days[i] = d[i];
    s.dayCount = dn;
    s.at = millis() | 1;
    s.lat = lat;
    s.lon = lon;
    portEXIT_CRITICAL(&mux);
    char t[12];
    weatherTemp(t, sizeof(t), w.temp10);
    logf("pogoda%s%s: %s st. C, kod %d", j ? " " : "", j ? guest.name.c_str() : "", t, w.code);
  } else logf("pogoda: %s (HTTP %d)", err, h.status);
  if (!j) {
    lastErr = err;
    nextAt = millis() + (*err ? RETRY_MS : EVERY_MS);
  }
  busy = false;
}
