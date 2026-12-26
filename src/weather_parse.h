#pragma once
// Pogoda: odczyt odpowiedzi Open-Meteo i nazwy pogody. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct WeatherData {
  int16_t temp10 = 0;                  // dziesiate czesci stopnia
  int16_t lo = 0, hi = 0;              // stopnie
  uint8_t code = 0;                    // kod WMO
  bool day = true, range = false;      // range: znane lo i hi
};

struct WeatherDay { int32_t ymd; int16_t lo, hi; uint8_t code; };      // ymd: 20261228

// Odpowiedz ma tez czesci "current_units" i "daily_units" z tymi samymi nazwami pol, dlatego szukamy wewnatrz wlasciwej czesci.
inline bool weatherNumber(const char *json, const char *part, const char *key, float &out) {
  const char *p = strstr(json, part);
  if (!p) return false;
  const char *end = strchr(p, '}');
  p = strstr(p, key);
  if (!p || (end && p > end)) return false;
  p += strlen(key);
  while (*p == ' ' || *p == ':' || *p == '[') p++;
  char *e;
  out = strtof(p, &e);
  return e != p && out > -100 && out < 100;
}

inline bool weatherParse(const char *json, WeatherData &w) {
  float t, c, d = 1, lo, hi;
  if (!weatherNumber(json, "\"current\":", "\"temperature_2m\"", t) || !weatherNumber(json, "\"current\":", "\"weather_code\"", c) || c < 0) return false;
  weatherNumber(json, "\"current\":", "\"is_day\"", d);
  w.temp10 = (int16_t)lroundf(t * 10);
  w.code = (uint8_t)c;
  w.day = d != 0;
  w.range = weatherNumber(json, "\"daily\":", "\"temperature_2m_min\"", lo) && weatherNumber(json, "\"daily\":", "\"temperature_2m_max\"", hi);
  if (w.range) { w.lo = (int16_t)lroundf(lo); w.hi = (int16_t)lroundf(hi); }
  return true;
}

// Element nr idx listy liczb z czesci "daily"
inline bool weatherListNumber(const char *json, const char *key, int idx, float &out) {
  const char *p = strstr(json, "\"daily\":");
  if (!p || !(p = strstr(p, key)) || !(p = strchr(p, '['))) return false;
  const char *end = strchr(p, ']');
  for (p++; idx > 0 && p && (p = strchr(p, ',')); idx--) p++;
  if (!p || !end || p >= end) return false;
  char *e;
  out = strtof(p, &e);
  return e != p && out > -100 && out < 100;
}

// Prognoza na kolejne dni; zwraca ich liczbe
inline int weatherDays(const char *json, WeatherDay *d, int max) {
  const char *p = strstr(json, "\"daily\":");
  if (!p || !(p = strstr(p, "\"time\""))) return 0;
  const char *end = strchr(p, ']');
  int n = 0;
  for (int i = 0; i < max; i++) {
    int y, m, day;
    float lo, hi, c;
    if (!(p = strstr(p, "\"20")) || (end && p > end) || sscanf(p, "\"%4d-%2d-%2d", &y, &m, &day) != 3) break;
    p++;
    if (!weatherListNumber(json, "\"temperature_2m_min\"", i, lo) || !weatherListNumber(json, "\"temperature_2m_max\"", i, hi) || !weatherListNumber(json, "\"weather_code\"", i, c) || c < 0) continue;
    d[n++] = {(int32_t)(y * 10000 + m * 100 + day), (int16_t)lroundf(lo), (int16_t)lroundf(hi), (uint8_t)c};
  }
  return n;
}

// 55 -> "5,5", -4 -> "-0,4"
inline void weatherTemp(char *out, size_t n, int t10) {
  snprintf(out, n, "%s%d,%d", t10 < 0 ? "-" : "", abs(t10) / 10, abs(t10) % 10);
}

enum WxIcon : uint8_t { WX_CLEAR, WX_PARTLY, WX_CLOUD, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };
inline WxIcon weatherIcon(int c) {
  if (c <= 1) return WX_CLEAR;
  if (c == 2) return WX_PARTLY;
  if (c == 3) return WX_CLOUD;
  if (c == 45 || c == 48) return WX_FOG;
  if (c >= 95) return WX_STORM;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WX_SNOW;
  return c >= 51 ? WX_RAIN : WX_CLOUD;
}
inline const char *weatherText(int c) {
  switch (c) {
    case 0: return "bezchmurnie";
    case 1: return "prawie bezchmurnie";
    case 2: return "częściowe zachmurzenie";
    case 3: return "pochmurno";
    case 45: case 48: return "mgła";
    case 51: case 53: case 55: return "mżawka";
    case 56: case 57: return "marznąca mżawka";
    case 61: return "słaby deszcz";
    case 63: return "deszcz";
    case 65: return "ulewny deszcz";
    case 66: case 67: return "marznący deszcz";
    case 71: return "słaby śnieg";
    case 73: return "śnieg";
    case 75: return "intensywny śnieg";
    case 77: return "śnieg ziarnisty";
    case 80: case 81: return "przelotny deszcz";
    case 82: return "ulewa";
    case 85: case 86: return "przelotny śnieg";
    case 95: return "burza";
    case 96: case 99: return "burza z gradem";
    default: return "";
  }
}

// "sobota, 26 grudnia"
inline const char *dayName(int wday) {
  static const char *const d[] = {"niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota"};
  return d[wday >= 0 && wday < 7 ? wday : 0];
}
inline const char *monthName(int mon) {
  static const char *const m[] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca", "sierpnia", "września", "października", "listopada", "grudnia"};
  return m[mon >= 0 && mon < 12 ? mon : 0];
}
