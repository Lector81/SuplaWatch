#include "weather.h"
#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "http_body.h"
#include <WiFi.h>

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static WeatherData data;
static uint32_t dataAt = 0;                    // 0 = brak danych
static int16_t dataLat = 0, dataLon = 0;       // dla jakiego miejsca sa dane
static volatile bool busy = false;
static volatile uint32_t nextAt = 0;
static const char *volatile lastErr = "";
static const uint32_t EVERY_MS = 20 * 60000, RETRY_MS = 3 * 60000, KEEP_MS = 2 * 3600000;

const char *weatherError() { return lastErr; }

bool weatherGet(WeatherData &w) {
  portENTER_CRITICAL(&mux);
  bool ok = dataAt && cfg.wxCity.length() && dataLat == cfg.wxLat && dataLon == cfg.wxLon && millis() - dataAt < KEEP_MS;
  w = data;
  portEXIT_CRITICAL(&mux);
  return ok;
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
  if (!audioWeather()) { busy = false; nextAt = millis() + 5000; }
}

void weatherSkipped() {
  nextAt = millis() + RETRY_MS;
  busy = false;
}

struct Body { char s[1200]; int n; };
static bool onBody(const uint8_t *d, int n, void *ctx) {
  Body *b = (Body *)ctx;
  for (int i = 0; i < n && b->n < (int)sizeof(b->s) - 1; i++) b->s[b->n++] = (char)d[i];
  return true;
}

void weatherFetch() {
  static const char HOST[] = "api.open-meteo.com";
  int16_t lat, lon;
  { CfgLock l; lat = cfg.wxLat; lon = cfg.wxLon; }
  char req[320];
  snprintf(req, sizeof(req),
           "GET /v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min"
           "&forecast_days=1&timezone=auto HTTP/1.1\r\nHost: %s\r\nUser-Agent: SuplaWatch\r\nConnection: close\r\n\r\n", lat / 100.0, lon / 100.0, HOST);
  const char *err = "";
  Body *b = (Body *)calloc(1, sizeof(Body));
  WiFiClient c;
  HttpBody h;
  WeatherData w;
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
  }
  c.stop();
  free(b);
  if (!*err) {
    portENTER_CRITICAL(&mux);
    data = w;
    dataAt = millis() | 1;
    dataLat = lat;
    dataLon = lon;
    portEXIT_CRITICAL(&mux);
    char t[12];
    weatherTemp(t, sizeof(t), w.temp10);
    logf("pogoda: %s st. C, kod %d", t, w.code);
  } else logf("pogoda: %s (HTTP %d)", err, h.status);
  lastErr = err;
  nextAt = millis() + (*err ? RETRY_MS : EVERY_MS);
  busy = false;
}
