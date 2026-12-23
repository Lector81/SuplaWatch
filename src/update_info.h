#pragma once
// Opis najnowszej wersji (suplawatch.txt) i adresy. Bez zaleznosci od Arduino (tests/test_update.cpp).
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct UpdateInfo {
  char version[16];
  uint32_t size;
  uint8_t sha256[32];
  int signedLen;         // ile poczatkowych bajtow opisu obejmuje podpis
  uint8_t sig[80];
  int sigLen;
};

inline int updHex(const char *s, uint8_t *out, int max) {      // zwraca liczbe bajtow albo -1
  int n = 0;
  auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
  for (; v(s[0]) >= 0; s += 2) {
    if (n >= max || v(s[1]) < 0) return -1;
    out[n++] = (uint8_t)(v(s[0]) << 4 | v(s[1]));
  }
  return *s == '\n' || !*s ? n : -1;
}

// Format jest staly co do bajtu: SuplaWatch / version= / size= / sha256= / sig=
inline bool updParse(const char *t, UpdateInfo &u) {
  memset(&u, 0, sizeof(u));
  if (strncmp(t, "SuplaWatch\nversion=", 19) != 0) return false;
  const char *p = t + 19;
  int n = 0;
  while ((isdigit((unsigned char)*p) || *p == '.') && n < (int)sizeof(u.version) - 1) u.version[n++] = *p++;
  if (!n || strncmp(p, "\nsize=", 6) != 0) return false;
  char *e;
  u.size = strtoul(p + 6, &e, 10);
  if (strncmp(e, "\nsha256=", 8) != 0 || updHex(e + 8, u.sha256, 32) != 32) return false;
  p = strchr(e + 8, '\n');
  if (!p || strncmp(p + 1, "sig=", 4) != 0) return false;
  u.signedLen = (int)(p + 1 - t);
  u.sigLen = updHex(p + 5, u.sig, sizeof(u.sig));
  return u.sigLen > 8 && u.size > 100000 && u.size < 0x340000;
}

// >0 gdy a jest nowsza niz b; porownuje kolejne liczby, wiec 1.10.0 > 1.9.0
inline int verCompare(const char *a, const char *b) {
  while (*a || *b) {
    long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
    if (x != y) return x > y ? 1 : -1;
    while (*a && !isdigit((unsigned char)*a)) a++;
    while (*b && !isdigit((unsigned char)*b)) b++;
  }
  return 0;
}

// Adres z ustawien -> folder z plikami: "uzytkownik/repo" lub adres repozytorium = najnowsze wydanie na GitHubie, inaczej zwykly adres https
inline bool updBaseUrl(const char *in, char *out, int n) {
  while (*in == ' ') in++;
  if (!strncmp(in, "https://", 8)) in += 8;
  else if (strstr(in, "://")) return false;
  bool gh = !strncmp(in, "github.com/", 11);
  if (gh) in += 11;
  char p[160];
  snprintf(p, sizeof(p), "%s", in);
  int len = (int)strlen(p);
  while (len && (p[len - 1] == '/' || p[len - 1] == ' ')) p[--len] = 0;
  if (!len) return false;
  for (const char *c = p; *c; c++) if (!isalnum((unsigned char)*c) && !strchr("-._~/:", *c)) return false;
  const char *s = strchr(p, '/');
  bool pair = s && s > p && s[1] && !strchr(s + 1, '/');         // dokladnie dwa czlony
  bool host = memchr(p, '.', s ? s - p : len) != nullptr;        // nazwa uzytkownika GitHuba nie moze miec kropki
  if (gh ? !pair : (!host && !pair)) return false;
  if (pair && (gh || !host)) return snprintf(out, n, "https://github.com/%s/releases/latest/download", p) < n;
  return snprintf(out, n, "https://%s", p) < n;
}

// https://host[:port]/sciezka
inline bool updSplitUrl(const char *url, char *host, int hn, uint16_t &port, const char *&path) {
  if (strncmp(url, "https://", 8) != 0) return false;
  const char *h = url + 8;
  int k = 0;
  while (*h && *h != '/' && *h != ':' && *h != '?') {
    if ((!isalnum((unsigned char)*h) && *h != '.' && *h != '-') || k >= hn - 1) return false;
    host[k++] = *h++;
  }
  host[k] = 0;
  port = 443;
  if (*h == ':') port = (uint16_t)strtoul(h + 1, (char **)&h, 10);
  path = *h ? h : "/";
  for (const char *c = path; *c; c++) if ((uint8_t)*c <= ' ') return false;     // nic nie moze dopisac wlasnych naglowkow
  return k > 0 && port > 0 && *path == '/';
}
