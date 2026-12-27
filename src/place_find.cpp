#include "place_find.h"
#include "cities.h"
#include "weather_say.h"
#include <vector>
#include <string.h>
using std::string;

string foldPl(const char *s) {
  static const char *const FROM[] = {"ą", "ć", "ę", "ł", "ń", "ó", "ś", "ź", "ż", "Ą", "Ć", "Ę", "Ł", "Ń", "Ó", "Ś", "Ź", "Ż"};
  string o;
  while (*s) {
    int k = -1;
    if ((uint8_t)*s >= 0xC3) for (int i = 0; i < 18 && k < 0; i++) if (!strncmp(s, FROM[i], 2)) k = i;
    if (k >= 0) { o += "acelnoszz"[k % 9]; s += 2; }
    else { char c = *s++; o += c >= 'A' && c <= 'Z' ? (char)(c + 32) : c == '-' ? ' ' : c; }
  }
  return o;
}

static bool starts(const string &s, const char *p) { return !s.compare(0, strlen(p), p); }

// Slowa po "w", "na", ktore nie sa miejscem
static bool notPlace(const string &w) {
  for (const char *x : {"jutro", "srode", "srody", "sroda", "piatek", "piatki", "sobote", "soboty", "sobota", "dniu", "dzien", "domu", "tym", "ten", "te", "tej", "nocy", "noc", "ciagu", "moim", "naszym", "miescie", "chwili", "ogole", "okolicy", "razie", "zewnatrz", "dworze", "polu"})
    if (w == x) return true;
  for (const char *x : {"niedziel", "poniedzial", "wtor", "czwart", "weekend", "tydzien", "tygod", "jutrz", "pojutrz", "dzis", "wieczor", "poludni", "popoludni", "przyszl", "nadchodz", "najbliz", "kolejn", "nastepn", "poran", "poranek", "ran"})
    if (starts(w, x) && !(starts(w, "ran") && w.size() > 4)) return true;
  return false;
}

// Najwyzej jedna litera roznicy
static bool near1(const string &a, const string &b) {
  size_t n = a.size(), m = b.size(), i = 0;
  if (n > m + 1 || m > n + 1) return false;
  while (i < n && i < m && a[i] == b[i]) i++;
  size_t x = i + (n >= m), y = i + (m >= n);
  while (x < n && y < m && a[x] == b[y]) x++, y++;
  return x >= n && y >= m;
}

// Czy tekst zaczyna sie od calych slow w; end = za dopasowaniem
static bool words(const string &t, const string &w) { return t.size() >= w.size() && !t.compare(0, w.size(), w) && (t.size() == w.size() || t[w.size()] == ' '); }

// rank: 4 = cala nazwa, 3 = pierwszy wyraz duzego miasta, 2 = cala nazwa malej miejscowosci, 1 = prawie taka sama
struct Hit { int idx = -1, rank = 0; size_t len = 0; const char *name = nullptr; };

// t = tekst po "w"; loc = szukamy miejscownika (inaczej mianownika duzego miasta)
static Hit search(const string &t, bool loc) {
  Hit h;
  if (t.size() < 3) return h;
  size_t sp = t.find(' ');
  string first = t.substr(0, sp), next = sp == string::npos ? "" : t.substr(sp + 1, t.find(' ', sp + 1) - sp - 1);
  bool alone = next.empty() || notPlace(next) || next == "w" || next == "we" || next == "na" || next == "bedzie" || next == "jest" || starts(next, "pogod");
  const char *name = kCityNames;
  int limit = loc ? kCityCount : kCityBig;
  for (int i = 0; i < limit; name += strlen(name) + 1, i++) {
    string s2 = foldPl(string(name, strnlen(name, 4)).c_str());        // najpierw dwie litery: odmiana calej listy trwalaby za dlugo
    if (s2[0] != t[0] || s2[1] != t[1]) continue;
    string f = foldPl(name);
    if (loc) { f = foldPl(cityIn(name).c_str()); f = f.substr(f.find(' ') + 1); }
    int rank = 0;
    size_t len = 0;
    if (words(t, f)) { rank = i < kCityMid ? 4 : 2; len = f.size(); }
    else if (loc && alone && i < kCityBig) {                       // "w Gorzowie" = Gorzow Wielkopolski
      size_t q = f.find(' ');
      if (q != string::npos && q >= 5 && f.substr(0, q) == first && !(starts(first, "now") || starts(first, "star") || starts(first, "wielk") || starts(first, "zielon") || starts(first, "bial") || starts(first, "czarn"))) { rank = 3; len = q; }
    }
    if (!rank && loc && i < kCityMid && f.size() >= 6) {           // przeslyszenie o jedna litere
      size_t e = 0;
      for (char c : f) if (c == ' ') e++;
      size_t p = 0;
      for (size_t k = 0; k <= e && p != string::npos; k++) p = t.find(' ', p + (k > 0));
      string cut = t.substr(0, p);
      if (near1(cut, f)) { rank = 1; len = cut.size(); }
    }
    if (!rank) continue;
    bool whole = rank == 4 || rank == 2, had = h.rank == 4 || h.rank == 2;
    if (whole && had ? len > h.len : rank > h.rank) { h.idx = i; h.rank = rank; h.len = len; h.name = name; }
  }
  return h;
}

PlaceResult placeFind(const char *norm, Place &p, string &rest) {
  string t;                                   // pojedyncze odstepy
  for (const char *c = norm; *c; c++) if (*c != ' ') t += *c; else if (t.size() && t.back() != ' ') t += ' ';
  while (t.size() && t.back() == ' ') t.pop_back();
  rest = t;
  auto take = [&](size_t from, size_t at, const Hit &h) {
    p.name = h.name;
    p.lat = kCityPos[h.idx][0];
    p.lon = kCityPos[h.idx][1];
    rest = t.substr(0, from) + t.substr(at + h.len);
    return PLACE_OK;
  };
  bool unknown = false;
  for (size_t i = 0, e; i < t.size(); i = e + 1) {
    e = t.find(' ', i);
    if (e == string::npos) break;
    string w = t.substr(i, e - i), after = t.substr(e + 1);
    if (w != "w" && w != "we" && w != "na" && w != "dla") continue;
    if (notPlace(after.substr(0, after.find(' ')))) continue;
    if (w != "dla") {
      Hit h = search(after, true);
      if (h.idx >= 0 && (w != "na" || h.rank == 4 || h.rank == 2)) return take(i, e + 1, h);
    }
    if (w != "na") unknown = true;
  }
  if (unknown) return PLACE_UNKNOWN;
  for (size_t i = 0, e; i < t.size(); i = e + 1) {      // "pogoda Warszawa jutro"
    e = t.find(' ', i);
    if (e == string::npos) e = t.size();
    if (e - i < 4) continue;
    Hit h = search(t.substr(i), false);
    if (h.idx >= 0) return take(i, i, h);
  }
  return PLACE_NONE;
}
