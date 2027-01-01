#pragma once
// Drukarki 3D: odczyt /monitor.json z Bambu Lab Menager. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int MAX_PRINTERS = 3, MAX_SLOTS = 4, MAX_STEPS = 4;
enum PrState : uint8_t { PS_OFFLINE, PS_IDLE, PS_PREPARE, PS_RUN, PS_PAUSE, PS_FINISH, PS_FAILED };
enum PrEvent : uint8_t { PE_NONE, PE_DONE, PE_FAILED, PE_PROBLEM };

struct PrSlot {
  char type[12];
  uint16_t color;        // RGB565
  int8_t left;           // procent, -1 = nieznany
  bool active, empty;
};
struct PrinterData {
  char name[40], file[72], stage[48], end[6], err[24];     // end: "21:57"
  PrState state;
  uint8_t pct, slots;
  uint16_t minutes, layer, layers;
  int16_t nozzle, nozzleSet, bed, bedSet;
  PrSlot slot[MAX_SLOTS];
  PrSlot ext;                                               // szpula zewnetrzna, bez AMS; ilosci drukarka nie zna
  int8_t fan;                                               // procent, -1 = menedzer nie podaje
  char speed[12], nozzleMm[6], wifi[12];
  uint8_t steps;                                            // kroki przygotowania: 2 = zrobiony, 1 = trwa, 0 = przed nami
  struct Step { char name[40]; uint8_t st; } step[MAX_STEPS];
  const PrSlot *used() const {                              // z ktorej szpuli drukuje, nullptr = nie wiadomo
    if (ext.active) return &ext;
    for (int i = 0; i < slots; i++) if (slot[i].active) return &slot[i];
    return nullptr;
  }
  bool printing() const { return state == PS_PREPARE || state == PS_RUN || state == PS_PAUSE; }
};

// ---- Minimalny czytnik JSON: wskaznik na wartosc, nullptr = blad ----
inline const char *jws(const char *p) { while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; return p; }
inline const char *jskip(const char *p, int depth = 0) {       // za wartosc
  p = jws(p);
  if (*p == '"') {
    for (p++; *p && *p != '"'; p++) if (*p == '\\' && !*++p) return nullptr;
    return *p ? p + 1 : nullptr;
  }
  if (*p == '{' || *p == '[') {
    char end = *p == '{' ? '}' : ']';
    if (depth > 8) return nullptr;
    p = jws(p + 1);
    if (*p == end) return p + 1;
    for (;;) {
      if (end == '}') {
        if (*p != '"' || !(p = jskip(p, depth + 1))) return nullptr;
        p = jws(p);
        if (*p++ != ':') return nullptr;
      }
      if (!(p = jskip(p, depth + 1))) return nullptr;
      p = jws(p);
      if (*p == end) return p + 1;
      if (*p++ != ',') return nullptr;
      p = jws(p);
    }
  }
  const char *s = p;
  while (*p && !strchr(",]} \n\r\t", *p)) p++;
  return p > s ? p : nullptr;
}
inline const char *jget(const char *obj, const char *key) {
  if (!obj || *(obj = jws(obj)) != '{') return nullptr;
  size_t n = strlen(key);
  for (const char *p = jws(obj + 1); *p == '"';) {
    bool hit = !strncmp(p + 1, key, n) && p[n + 1] == '"';
    if (!(p = jskip(p))) return nullptr;
    p = jws(p);
    if (*p != ':') return nullptr;
    p = jws(p + 1);
    if (hit) return p;
    if (!(p = jskip(p))) return nullptr;
    p = jws(p);
    if (*p != ',') return nullptr;
    p = jws(p + 1);
  }
  return nullptr;
}
inline const char *jitem(const char *arr, int i) {
  if (!arr || *(arr = jws(arr)) != '[') return nullptr;
  const char *p = jws(arr + 1);
  for (; *p && *p != ']'; i--) {
    if (i == 0) return p;
    if (!(p = jskip(p))) return nullptr;
    p = jws(p);
    if (*p != ',') return nullptr;
    p = jws(p + 1);
  }
  return nullptr;
}
inline int jint(const char *p, int lo, int hi, int def = 0) {
  if (!p) return def;
  char *e;
  double v = strtod(p, &e);
  if (e == p || !(v == v)) return def;
  return v < lo ? lo : v > hi ? hi : (int)(v < 0 ? v - 0.5 : v + 0.5);
}
inline bool jtrue(const char *p) { return p && *p == 't'; }
// Tekst z zamiana \uXXXX na UTF-8; za dlugi jest ucinany na granicy znaku
inline void jstr(const char *p, char *out, size_t n) {
  size_t k = 0;
  if (p && *p == '"') {
    for (p++; *p && *p != '"';) {
      char b[4];
      int len = 1;
      if (*p == '\\') {
        p++;
        if (*p == 'u') {
          unsigned c = 0;
          int d = 0;
          for (p++; d < 4 && *p && strchr("0123456789abcdefABCDEF", *p); d++, p++) c = c * 16 + (*p <= '9' ? *p - '0' : (*p | 32) - 'a' + 10);
          if (d < 4) break;
          if (c >= 0xD800 && c < 0xE000) {     // emotikony: jeden znak zapytania za pare
            if (c >= 0xDC00) continue;
            c = '?';
          }
          if (c < 32) c = ' ';
          if (c < 0x80) b[0] = (char)c;
          else if (c < 0x800) { b[0] = (char)(0xC0 | c >> 6); b[1] = (char)(0x80 | (c & 63)); len = 2; }
          else { b[0] = (char)(0xE0 | c >> 12); b[1] = (char)(0x80 | (c >> 6 & 63)); b[2] = (char)(0x80 | (c & 63)); len = 3; }
        } else if (*p) { b[0] = strchr("nrtbf", *p) ? ' ' : *p; p++; }
        else break;
      } else {
        unsigned char c = (unsigned char)*p;
        len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        for (int i = 0; i < len; i++) { if (!*p) { len = i; break; } b[i] = *p++; }
      }
      if (k + len >= n) break;
      memcpy(out + k, b, len);
      k += len;
    }
  }
  out[k] = 0;
}

inline bool prIs(const char *p, const char *s) { size_t n = strlen(s); return p && *p == '"' && !strncmp(p + 1, s, n) && p[n + 1] == '"'; }

// Liczy sie sam status_pracy: wszystko poza OFFLINE i brakiem pola znaczy, ze drukarka jest wlaczona (IDLE = bezczynna).
inline PrState printerState(const char *s) {
  if (!s || *s != '"' || prIs(s, "OFFLINE")) return PS_OFFLINE;
  if (prIs(s, "RUNNING")) return PS_RUN;
  if (prIs(s, "PREPARE") || prIs(s, "SLICING")) return PS_PREPARE;
  if (prIs(s, "PAUSE")) return PS_PAUSE;
  if (prIs(s, "FINISH")) return PS_FINISH;
  if (prIs(s, "FAILED")) return PS_FAILED;
  return PS_IDLE;
}

inline void printerSlot(const char *s, PrSlot &t) {
  t.active = jtrue(jget(s, "aktywny"));
  t.empty = jtrue(jget(s, "pusty"));
  t.left = (int8_t)jint(jget(s, "pozostalo_procent"), -1, 100, -1);        // null = nieznane
  jstr(jget(s, "typ"), t.type, sizeof(t.type));
  char c[8];
  jstr(jget(s, "kolor"), c, sizeof(c));
  unsigned long v = c[0] == '#' ? strtoul(c + 1, nullptr, 16) : 0x808080;
  t.color = (uint16_t)((v >> 8 & 0xF800) | (v >> 5 & 0x07E0) | (v >> 3 & 0x001F));
}

// Liczba drukarek albo -1, gdy odpowiedz jest niepelna lub nie pochodzi z menedzera
inline int printersParse(const char *json, PrinterData *out, int max) {
  if (!jskip(json)) return -1;
  const char *arr = jget(json, "drukarki");
  if (!arr || *arr != '[') return -1;
  int n = 0;
  for (; n < max; n++) {
    const char *o = jitem(arr, n);
    if (!o) break;
    PrinterData &p = out[n];
    memset(&p, 0, sizeof(p));
    p.state = printerState(jget(o, "status_pracy"));
    jstr(jget(o, "nazwa"), p.name, sizeof(p.name));
    jstr(jget(o, "etap"), p.stage, sizeof(p.stage));
    const char *f = jget(o, "nazwa_pliku");
    if (!prIs(f, "Oczekiwanie na kod")) jstr(f, p.file, sizeof(p.file));
    for (char *c = p.file; *c; c++) if (*c == '_') *c = ' ';       // zeby dalo sie zawinac wiersz
    char e[20];
    jstr(jget(o, "przewidywany_koniec"), e, sizeof(e));             // "2027-01-01 21:57"
    if (strlen(e) == 16) memcpy(p.end, e + 11, 5);
    jstr(jget(o, "blad_druku"), p.err, sizeof(p.err));
    p.pct = (uint8_t)jint(jget(o, "postep_procent"), 0, 100);
    p.minutes = (uint16_t)jint(jget(o, "pozostalo_minut"), 0, 59999);
    p.layer = (uint16_t)jint(jget(o, "warstwa_aktualna"), 0, 65535);
    p.layers = (uint16_t)jint(jget(o, "warstwy_lacznie"), 0, 65535);
    p.nozzle = (int16_t)jint(jget(o, "temp_dyszy"), -99, 999);
    p.nozzleSet = (int16_t)jint(jget(o, "temp_dyszy_cel"), 0, 999);
    p.bed = (int16_t)jint(jget(o, "temp_stolu"), -99, 999);
    p.bedSet = (int16_t)jint(jget(o, "temp_stolu_cel"), 0, 999);
    const char *sl = jget(o, "filamenty");
    for (; p.slots < MAX_SLOTS; p.slots++) {
      const char *s = jitem(sl, p.slots);
      if (!s) break;
      printerSlot(s, p.slot[p.slots]);
    }
    printerSlot(jget(o, "zewnetrzna"), p.ext);
    p.fan = (int8_t)jint(jget(o, "nadmuch"), 0, 100, -1);
    jstr(jget(o, "predkosc"), p.speed, sizeof(p.speed));
    jstr(jget(o, "dysza_mm"), p.nozzleMm, sizeof(p.nozzleMm));
    for (char *c = p.nozzleMm; *c; c++) if (*c == '.') *c = ',';
    jstr(jget(o, "wifi"), p.wifi, sizeof(p.wifi));                          // "-45dBm"
    if (jtrue(jget(o, "przygotowanie")) && p.state == PS_RUN) p.state = PS_PREPARE;
    const char *st = jget(o, "kroki");
    for (; p.state == PS_PREPARE && p.steps < MAX_STEPS; p.steps++) {
      const char *s = jitem(st, p.steps);
      if (!s) break;
      jstr(jget(s, "n"), p.step[p.steps].name, sizeof(p.step[0].name));
      p.step[p.steps].st = (uint8_t)jint(jget(s, "s"), 0, 2);
    }
  }
  return n;
}

// Co zaszlo miedzy dwoma odczytami tej samej drukarki. Brak lacznosci pomijamy: "a" ma byc ostatnim odczytem, gdy byla online.
inline PrEvent printerEvent(const PrinterData &a, const PrinterData &b) {
  if (a.state == PS_OFFLINE || b.state == PS_OFFLINE) return PE_NONE;
  if (a.printing() && b.state == PS_FINISH) return PE_DONE;
  if (a.printing() && b.state == PS_FAILED) return PE_FAILED;
  bool user = strstr(b.stage, "użytkownik");                          // pauza z ekranu drukarki to nie problem
  if (b.state == PS_PAUSE && a.state != PS_PAUSE && !user) return PE_PROBLEM;
  if (b.printing() && b.err[0] && strcmp(a.err, b.err)) return PE_PROBLEM;
  return PE_NONE;
}

// Dlaczego drukarka stoi: "Pauza: koniec filamentu" -> "Koniec filamentu"
inline void printerReason(const PrinterData &p, char *o, size_t n) {
  if (p.state != PS_PAUSE) { snprintf(o, n, "Błąd %s", p.err); for (char *c = o; *c; c++) if (*c == '_') *c = ' '; return; }
  const char *s = !strncmp(p.stage, "Pauza: ", 7) ? p.stage + 7 : p.stage;
  snprintf(o, n, "%s", !strncmp(s, "Pauza", 5) || s != p.stage ? s : "Wstrzymany");
  if (o[0] >= 'a' && o[0] <= 'z') o[0] -= 32;
}
// "slot 2, PLA" albo "PLA, szpula zewnętrzna"; pusty tekst = nie wiadomo
inline void printerSpool(const PrinterData &p, char *o, size_t n) {
  const PrSlot *s = p.used();
  o[0] = 0;
  if (s == &p.ext) snprintf(o, n, "%s%sszpula zewnętrzna", s->type, s->type[0] ? ", " : "");
  else if (s) snprintf(o, n, "%s%sslot %d", s->type, s->type[0] ? ", " : "", (int)(s - p.slot) + 1);
}

// Kiedy karta drukarki jest na liscie. secOff = od ilu sekund drukarka jest offline; krotki zanik lacznosci karty nie chowa.
enum PrShow : uint8_t { PV_ALWAYS, PV_ONLINE, PV_PRINTING };
inline bool printerShows(uint8_t mode, const PrinterData &now, const PrinterData &lastOn, uint32_t secOff, bool pinned) {
  if (mode == PV_ALWAYS) return true;
  const PrinterData &p = now.state == PS_OFFLINE ? lastOn : now;
  if (p.state == PS_OFFLINE || (now.state == PS_OFFLINE && secOff >= 60)) return pinned;
  return mode == PV_ONLINE || p.printing() || pinned;
}

// 85 -> "1 h 25 min"
inline void minutesText(char *o, size_t n, int m) {
  if (m < 60) snprintf(o, n, "%d min", m);
  else snprintf(o, n, "%d h %02d min", m / 60, m % 60);
}

struct PrinterAddr { char host[64]; uint16_t port; bool tls; };
// "192.168.1.10" -> http, port 8088, na ktorym menedzer dziala w domu; nazwa z internetu, np. "druk.example.com" -> https, port 443.
// Przedrostek http:// albo https:// i port maja pierwszenstwo, sciezka (np. /monitor.json) jest pomijana. false = adres nie do uzycia.
inline bool printerAddr(const char *s, PrinterAddr &a) {
  bool plain = !strncmp(s, "http://", 7), secure = !strncmp(s, "https://", 8);
  s += plain ? 7 : secure ? 8 : 0;
  size_t k = strcspn(s, ":/");
  if (!k || k >= sizeof(a.host)) return false;
  bool letters = false, dot = false;
  for (size_t i = 0; i < k; i++) {
    char c = s[i], l = c | 32;
    if (l >= 'a' && l <= 'z') letters = true;
    else if (c == '.') dot = true;
    else if (c != '-' && (c < '0' || c > '9')) return false;
  }
  memset(&a, 0, sizeof(a));
  memcpy(a.host, s, k);
  const char *end = strrchr(a.host, '.');
  bool home = !letters || !dot || !strcmp(end, ".lan") || !strcmp(end, ".local") || !strcmp(end, ".home") || !strcmp(end, ".internal");
  long p = 0;
  if (s[k] == ':') {
    char *e;
    p = strtol(s + k + 1, &e, 10);
    if ((*e && *e != '/') || p < 1 || p > 65535) return false;
  }
  a.tls = secure || (!plain && (p == 443 || (!p && !home)));
  a.port = (uint16_t)(p ? p : a.tls ? 443 : home ? 8088 : 80);
  return true;
}
