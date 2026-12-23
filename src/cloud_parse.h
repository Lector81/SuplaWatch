#pragma once
// Odczyt odpowiedzi SUPLA Cloud: adres zaszyty w tokenie i lista pomiarow. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Token ma postac "losowe.BASE64(https://svrX.supla.org)". Zwraca false, gdy adresu nie ma lub nie jest to https.
inline bool cloudHostFromToken(const char *token, char *host, int hostLen, uint16_t &port) {
  const char *p = strrchr(token, '.');
  if (!p) return false;
  char url[128];
  int n = 0, bits = 0;
  uint32_t acc = 0;
  for (p++; *p && *p != '='; p++) {
    int v = *p >= 'A' && *p <= 'Z' ? *p - 'A' : *p >= 'a' && *p <= 'z' ? *p - 'a' + 26 : *p >= '0' && *p <= '9' ? *p - '0' + 52
          : *p == '+' || *p == '-' ? 62 : *p == '/' || *p == '_' ? 63 : -1;
    if (v < 0) return false;
    acc = acc << 6 | v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (n >= (int)sizeof(url) - 1) return false;
      url[n++] = (char)(acc >> bits & 0xFF);
    }
  }
  url[n] = 0;
  if (strncmp(url, "https://", 8) != 0) return false;
  int k = 0;
  const char *h = url + 8;
  for (; *h && *h != '/' && *h != ':'; h++) {
    bool ok = (*h >= 'a' && *h <= 'z') || (*h >= 'A' && *h <= 'Z') || (*h >= '0' && *h <= '9') || *h == '.' || *h == '-';
    if (!ok || k >= hostLen - 1) return false;
    host[k++] = *h;
  }
  host[k] = 0;
  port = *h == ':' ? (uint16_t)atoi(h + 1) : 443;
  return k > 0 && port > 0;
}

// Strumien [{"date_timestamp":1700000000,"temperature":21.5,...},...] - po jednym pomiarze, bez trzymania calosci w pamieci
class CloudRows {
 public:
  typedef void (*Row)(uint32_t t, float temperature, void *ctx);
  int rows = 0;            // wszystkie wiersze, takze bez pomiaru
  uint32_t lastTime = 0;

  void feed(const char *d, int n, Row cb, void *ctx) {
    for (int i = 0; i < n; i++) {
      char c = d[i];
      if (c == '{') { len_ = 0; in_ = true; }
      else if (c == '}' && in_) {
        in_ = false;
        buf_[len_] = 0;
        rows++;
        double t, v;
        if (number("\"date_timestamp\"", t) && t > 0) {
          lastTime = (uint32_t)t;
          if (number("\"temperature\"", v) && v > -273 && v < 1000) cb(lastTime, (float)v, ctx);
        }
      } else if (in_ && len_ < (int)sizeof(buf_) - 1) buf_[len_++] = c;
    }
  }

 private:
  char buf_[160];
  int len_ = 0;
  bool in_ = false;

  bool number(const char *key, double &out) const {     // liczba moze byc w cudzyslowie; null = brak
    const char *p = strstr(buf_, key);
    if (!p) return false;
    p += strlen(key);
    while (*p == ' ' || *p == ':' || *p == '"') p++;
    char *end;
    out = strtod(p, &end);
    return end != p;
  }
};
