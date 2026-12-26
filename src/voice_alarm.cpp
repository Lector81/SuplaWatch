#include "voice_alarm.h"
#include <string>
#include <vector>
using std::string;

namespace {
struct Tok { string s; int word; bool num; int v; };        // s: male litery bez polskich znakow
struct Word { string raw; bool used; };

string fold(const string &w) {
  string o;
  for (size_t i = 0; i < w.size(); i++) {
    uint8_t c = w[i], d = i + 1 < w.size() ? (uint8_t)w[i + 1] : 0;
    if (c == 0xC4) { i++; o += d == 0x84 || d == 0x85 ? "a" : d == 0x86 || d == 0x87 ? "c" : d == 0x98 || d == 0x99 ? "e" : ""; }
    else if (c == 0xC5) { i++; o += d == 0x81 || d == 0x82 ? "l" : d == 0x83 || d == 0x84 ? "n" : d == 0x9A || d == 0x9B ? "s" : d >= 0xB9 && d <= 0xBC ? "z" : ""; }
    else if (c == 0xC3) { i++; o += d == 0x93 || d == 0xB3 ? "o" : ""; }
    else if (c >= 'A' && c <= 'Z') o += (char)(c + 32);
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += (char)c;
    else if (c < 0x80) o += ' ';
  }
  return o;
}

bool starts(const string &s, const char *p) { return s.compare(0, strlen(p), p) == 0; }
template <typename... A> bool any(const string &s, A... a) { for (const char *p : {a...}) if (s == p) return true; return false; }

// Najwyzej jedna litera roznicy: rozpoznawanie mowy zapisuje czasem "buzik" zamiast "budzik"
bool near1(const string &a, const char *b) {
  size_t n = a.size(), m = strlen(b), i = 0;
  if (n > m + 1 || m > n + 1) return false;
  while (i < n && i < m && a[i] == b[i]) i++;
  size_t x = i + (n >= m), y = i + (m >= n);
  while (x < n && y < m && a[x] == b[y]) x++, y++;
  return x >= n && y >= m;
}
// 0 = nie, 1 = budzik, 2 = przypomnienie. "Alarm" tylko po "ustaw", bo moze to byc tez kanal SUPLA.
int triggerWord(const string &s, const string &prev) {
  if (starts(s, "przypomn") || starts(s, "przypomin") || near1(s, "przypomnij") || near1(s, "przypomnienie")) return 2;
  if (starts(s, "obudz") || starts(s, "zbudz") || starts(s, "budzik") || starts(s, "pobudk")) return 1;
  for (const char *w : {"budzik", "budziki", "budzika", "obudz"}) if (near1(s, w)) return 1;
  return starts(s, "alarm") && (starts(prev, "ustaw") || starts(prev, "nastaw")) ? 1 : 0;
}

struct P {
  std::vector<Word> w;
  std::vector<Tok> t;
  int n = 0;
  const string &at(int i) const { static const string e; return i >= 0 && i < n ? t[i].s : e; }
  bool isNum(int i) const { return i >= 0 && i < n && t[i].num; }
  void use(int a, int b) { for (int i = a; i < b; i++) if (i >= 0 && i < n) w[t[i].word].used = true; }

  explicit P(const char *text) {
    string cur;
    for (const char *p = text;; p++) {
      if (*p && *p != ' ' && *p != '\n' && *p != '\t') { cur += *p; continue; }
      if (cur.size()) {
        w.push_back({cur, false});
        string f = fold(cur), part;
        for (size_t i = 0; i <= f.size(); i++) {
          bool dig = i < f.size() && f[i] >= '0' && f[i] <= '9', wasDig = part.size() && part[0] >= '0' && part[0] <= '9';
          if (i < f.size() && f[i] != ' ' && (part.empty() || dig == wasDig)) { part += f[i]; continue; }   // "7h" to dwa slowa
          if (part.size()) t.push_back({part, (int)w.size() - 1, wasDig, wasDig ? atoi(part.substr(0, 5).c_str()) : 0});
          part = i < f.size() && f[i] != ' ' ? string(1, f[i]) : string();
        }
        cur.clear();
      }
      if (!*p) break;
    }
    n = (int)t.size();
  }

  // Liczba: cyfry albo slowa do 59. Zwraca ile slow zajela, 0 = to nie liczba
  int number(int i, int &v) const {
    if (isNum(i)) { v = t[i].v; return 1; }
    static const struct { const char *s; int v; } W[] = {{"zero", 0}, {"jeden", 1}, {"jedna", 1}, {"jedno", 1}, {"dwa", 2}, {"dwie", 2}, {"trzy", 3}, {"cztery", 4}, {"piec", 5}, {"szesc", 6},
      {"siedem", 7}, {"osiem", 8}, {"dziewiec", 9}, {"dziesiec", 10}, {"jedenascie", 11}, {"dwanascie", 12}, {"trzynascie", 13}, {"czternascie", 14}, {"pietnascie", 15}, {"szesnascie", 16},
      {"siedemnascie", 17}, {"osiemnascie", 18}, {"dziewietnascie", 19}, {"dwadziescia", 20}, {"trzydziesci", 30}, {"czterdziesci", 40}, {"piecdziesiat", 50}};
    for (auto &x : W) {
      if (at(i) != x.s) continue;
      v = x.v;
      if (v < 20) return 1;
      for (auto &u : W) if (u.v > 0 && u.v < 10 && at(i + 1) == u.s) { v += u.v; return 2; }
      return 1;
    }
    return 0;
  }

  // Godzina slowem: "siodmej", "siodma", "dwudziestej pierwszej"
  int hourWord(int i, int &h) const {
    static const struct { const char *s; int v; } W[] = {{"pierwsz", 1}, {"drug", 2}, {"trzeci", 3}, {"czwart", 4}, {"piat", 5}, {"szost", 6}, {"siodm", 7}, {"osm", 8}, {"dziewiat", 9}, {"dziesiat", 10},
      {"jedenast", 11}, {"dwunast", 12}, {"trzynast", 13}, {"czternast", 14}, {"pietnast", 15}, {"szesnast", 16}, {"siedemnast", 17}, {"osiemnast", 18}, {"dziewietnast", 19}, {"dwudziest", 20}};
    for (auto &x : W) {
      if (!starts(at(i), x.s)) continue;
      string e = at(i).substr(strlen(x.s));
      if (!any(e, "a", "ej", "iej")) continue;
      h = x.v;
      if (h == 20) for (int k = 0; k < 4; k++) {
        string r = at(i + 1);
        if (starts(r, W[k].s) && any(r.substr(strlen(W[k].s)), "a", "ej", "iej")) { h = k == 3 ? 24 : 21 + k; return 2; }
      }
      return 1;
    }
    return 0;
  }

  struct Time { int from = 0, to = 0, min = -1, score = -1; bool exact = false; };   // exact: pora dnia pewna
  bool filler(int i) const { return i >= n || any(at(i), "o", "zeby", "zebym", "ze", "aby", "abym", "i", "jutro", "pojutrze", "dzis", "dzisiaj", "codziennie", "w", "we", "mi", "mnie", "prosze", "co", "na", "od"); }

  Time timeAt(int i, bool alarm) const {
    Time r;
    int k = i, h, m = 0, c, v;
    bool prep = false, detail = false;
    if (any(at(k), "o", "na") && k + 1 < n) { prep = true; k++; }
    if (starts(at(k), "godzin") && at(k) != "godziny" && k + 1 < n) { prep = true; k++; }
    if (any(at(k), "polnocy", "polnoc")) { r.min = 0; r.exact = true; k++; }
    else if (at(k) == "poludnie" && any(at(k - 1), "w", "o", "na")) { r.min = 720; r.exact = true; k++; if (at(i) == "poludnie") i--; }
    else if (any(at(k), "wpol", "pol") && at(k + 1) == "do" && (c = hour(k + 2, h))) { r.min = h * 60 - 30; k += 2 + c; detail = true; }
    else if (at(k) == "kwadrans" && at(k + 1) == "po" && (c = hour(k + 2, h))) { r.min = h * 60 + 15; k += 2 + c; detail = true; }
    else if (at(k) == "za" && at(k + 1) == "kwadrans" && (c = hour(k + 2, h))) { r.min = h * 60 - 15; k += 2 + c; detail = true; }
    else if (at(k) == "za" && (v = number(k + 1, m)) && (c = hourWord(k + 1 + v, h))) { r.min = h * 60 - m; k += 1 + v + c; detail = true; }
    else if ((v = number(k, m)) && at(k + v) == "po" && (c = hourWord(k + v + 1, h))) { r.min = h * 60 + m; k += v + 1 + c; detail = true; }
    else if (isNum(k) && t[k].v <= 24) {
      h = t[k].v;
      m = 0;
      bool colon = isNum(k + 1) && t[k + 1].word == t[k].word, two = isNum(k + 1) && t[k + 1].s.size() == 2 && t[k + 1].v < 60;
      if (two) { m = t[k + 1].v; detail = colon || prep; }
      if (!prep && !(two && colon) && !(alarm && daypart(k + 1) >= 0)) return r;
      r.min = h * 60 + m;
      k += two ? 2 : 1;
    } else if (isNum(k) && prep && t[k].v >= 100 && t[k].v < 2400 && t[k].v % 100 < 60 && t[k].s.size() <= 4) {   // "na 1230"
      r.min = t[k].v / 100 * 60 + t[k].v % 100;
      k++;
    } else if ((c = hourWord(k, h)) && (prep || alarm || daypart(k + c) >= 0)) {
      k += c;
      m = 0;
      if (at(k) == "zero" && (v = number(k + 1, m)) && m < 10) { k += 1 + v; detail = true; }
      else if ((v = number(k, m)) && m >= 10 && m < 60 && !starts(at(k + v), "minut")) { k += v; detail = true; }
      else m = 0;
      r.min = h * 60 + m;
      detail = true;                                    // "o siodmej" to na pewno godzina
    } else return r;
    if (r.min < 0) r.min += 1440;
    int len = 0, part = daypart(k, &len);
    r.score = (detail ? 2 : 0) + (part >= 0 ? 2 : 0) + (filler(k + len) ? 1 : 0) + (r.exact ? 2 : 0);
    if (part >= 0) {
      int hh = r.min / 60;
      if (part == 1 && hh < 12) r.min += 720;                                     // po poludniu, wieczorem
      if (part == 2) { if (hh >= 9 && hh < 12) r.min += 720; else if (hh == 12) r.min -= 720; }   // w nocy
      r.exact = true;
      k += len;
    }
    if (r.min / 60 > 12 || r.min < 60) r.exact = true;
    r.min %= 1440;
    r.from = i;
    r.to = k;
    return r;
  }
  int hour(int i, int &h) const { if (isNum(i) && t[i].v <= 24) { h = t[i].v; return 1; } return hourWord(i, h); }
  // 0 = rano, 1 = po poludniu lub wieczorem, 2 = w nocy, -1 = nie podano
  int daypart(int i, int *len = nullptr) const {
    int l = 0, r = -1;
    if (any(at(i), "rano", "ranem")) { l = 1; r = 0; }
    else if (any(at(i), "przed", "z", "nad") && any(at(i + 1), "poludniem", "rana", "ranem")) { l = 2; r = 0; }
    else if (any(at(i), "wieczorem", "wieczor")) { l = 1; r = 1; }
    else if (at(i) == "po" && at(i + 1) == "poludniu") { l = 2; r = 1; }
    else if (at(i) == "w" && at(i + 1) == "nocy") { l = 2; r = 2; }
    if (len) *len = l;
    return r;
  }

  // "za 20 minut", "za godzine i kwadrans", "za poltorej godziny", "za dwa dni"
  bool duration(int i, long &sec, int &days, int &to) const {
    if (at(i) != "za") return false;
    int k = i + 1, h;
    if (at(k) == "kwadrans" && hourWord(k + 1, h)) return false;                  // "za kwadrans osma" to godzina
    bool got = false;
    sec = 0;
    days = 0;
    while (k < n) {
      int j = got && at(k) == "i" ? k + 1 : k, v = 1, c = 0;
      if (at(j) == "pol" && starts(at(j + 1), "godzin")) { sec += 1800; k = j + 2; got = true; continue; }
      if (starts(at(j), "poltor") && starts(at(j + 1), "godzin")) { sec += 5400; k = j + 2; got = true; continue; }
      if (at(j) == "kwadrans") { sec += 900; k = j + 1; got = true; continue; }
      c = number(j, v);
      if (!c) v = 1;
      const string &u = at(j + c);
      if (starts(u, "godzin") || (c && u == "h")) sec += v * 3600L;
      else if (starts(u, "minut") || (c && u == "min")) sec += v * 60L;
      else if (any(u, "dni", "dzien")) days += v;
      else if (starts(u, "tydzien") || starts(u, "tygodni")) days += 7 * v;
      else break;
      k = j + c + 1;
      got = true;
      if (at(k) == "pol" && !starts(at(k + 1), "godzin")) break;
    }
    to = k;
    return got;
  }

  // Dzien tygodnia 0-6 albo -1; many = liczba mnoga ("wtorki")
  int weekday(int i, bool &many) const {
    static const char *const W[] = {"poniedzial", "wtor", "srod", "czwart", "piat", "sobot", "niedziel"};
    const string &s = at(i);
    many = any(s, "poniedzialki", "wtorki", "srody", "czwartki", "piatki", "soboty");
    for (int d = 0; d < 7; d++)
      if (starts(s, W[d]) && !((d == 3 || d == 4) && any(s.substr(strlen(W[d])), "a", "ej", "y", "ym"))) return d;
    return -1;
  }
};

string upperFirst(string s) {
  if (s.empty()) return s;
  uint8_t c = s[0];
  if (c >= 'a' && c <= 'z') s[0] = c - 32;
  else if (c == 0xC3 && (uint8_t)s[1] == 0xB3) s[1] = (char)0x93;
  else if ((c == 0xC4 || c == 0xC5) && s.size() > 1) {
    uint8_t d = s[1];
    if ((c == 0xC4 && (d == 0x85 || d == 0x87 || d == 0x99)) || (c == 0xC5 && (d == 0x82 || d == 0x84 || d == 0x9B || d == 0xBA || d == 0xBC))) s[1] = (char)(d - 1);
  }
  return s;
}
uint32_t dateOf(time_t t) {
  struct tm r;
  localtime_r(&t, &r);
  return (r.tm_year + 1900) * 10000u + (r.tm_mon + 1) * 100 + r.tm_mday;
}
}  // namespace

VoiceAlarm voiceAlarmParse(const char *text, time_t now) {
  VoiceAlarm r;
  P p(text);
  Alarm &a = r.a;
  int tr = -1;
  for (int i = 0; i < p.n && tr < 0; i++) {
    int k = triggerWord(p.at(i), p.at(i - 1));
    if (k) { tr = i; a.reminder = k == 2; }
  }
  if (tr < 0) return r;
  a.on = true;
  bool cancel = false;
  for (int i = 0; i < tr; i++) cancel |= starts(p.at(i), "wylacz") || starts(p.at(i), "usun") || starts(p.at(i), "skasuj") || starts(p.at(i), "anuluj") || starts(p.at(i), "odwol");
  p.use(0, tr + 1);

  // powtarzanie i dzien
  int day = -1, plus = -1;                    // day: 0-6 = najblizszy taki dzien; plus: za ile dni
  for (int i = tr + 1; i < p.n; i++) {
    const string &s = p.at(i);
    int from = i, to = 0, d, e;
    bool many = false, many2 = false;
    if (any(s, "dzis", "dzisiaj")) { plus = 0; to = i + 1; }
    else if (s == "jutro") { plus = 1; to = i + 1; }
    else if (s == "pojutrze") { plus = 2; to = i + 1; }
    else if (s == "codziennie") { a.days = 127; to = i + 1; }
    else if ((s == "co" && any(p.at(i + 1), "dzien", "dziennie")) || (starts(s, "kazd") && p.at(i + 1) == "dnia")) { a.days = 127; to = i + 2; }
    else if (s == "dni" && any(p.at(i + 1), "robocze", "powszednie")) { a.days = 31; to = i + 2; }
    else if (starts(s, "weekend")) { a.days = 96; to = i + 1; }
    else if (s == "od" && (d = p.weekday(i + 1, many)) >= 0 && p.at(i + 2) == "do" && (e = p.weekday(i + 3, many2)) >= 0) {
      for (int k = d;; k = (k + 1) % 7) { a.days |= 1 << k; if (k == e) break; }
      to = i + 4;
    } else if ((d = p.weekday(i, many)) >= 0) {
      bool each = many || starts(p.at(i - 1), "kazd") || p.at(i - 1) == "co" || (a.days && any(p.at(i - 1), "i", "oraz"));
      if (each || a.days) a.days |= 1 << d; else day = d;
      to = i + 1;
      if (starts(p.at(i - 1), "kazd") || any(p.at(i - 1), "co", "i", "oraz")) from = i - 1;
    }
    if (!to) continue;
    if (any(p.at(from - 1), "w", "we", "na") && from - 1 > tr) from--;
    p.use(from, to);
    i = to - 1;
  }

  // za ile
  long sec = 0;
  int durDays = 0, to = 0;
  bool rel = false;
  for (int i = tr + 1; i < p.n && !rel; i++)
    if (p.duration(i, sec, durDays, to)) { rel = true; p.use(i, to); if (durDays && !sec) { plus = durDays; rel = false; break; } }

  // godzina: najlepiej pasujaca, przy remisie pierwsza
  P::Time best;
  for (int i = tr + 1; i < p.n && !rel; i++) {
    if (p.w[p.t[i].word].used) continue;
    P::Time x = p.timeAt(i, !a.reminder);
    if (x.min >= 0 && x.score > best.score) best = x;
  }
  if (cancel) {
    r.cmd = VA_CANCEL;
    a.minute = best.min >= 0 ? best.min : 1440;
    return r;
  }
  if (!rel && best.min < 0) { r.cmd = VA_NO_TIME; return r; }
  if (best.min >= 0) p.use(best.from, best.to);

  r.cmd = VA_SET;
  if (rel) {
    time_t at = (now + sec + 59) / 60 * 60;
    struct tm t;
    localtime_r(&at, &t);
    a.minute = t.tm_hour * 60 + t.tm_min;
    a.date = dateOf(at);
    a.days = 0;
  } else {
    a.minute = best.min;
    struct tm t;
    localtime_r(&now, &t);
    int cur = t.tm_hour * 60 + t.tm_min;
    // Przypomnienie bez pory dnia: "o trzeciej" powiedziane w poludnie to 15:00
    if (a.reminder && !best.exact && a.minute < 720 && !a.days && day < 0 && plus <= 0 && a.minute <= cur && a.minute + 720 > cur) a.minute += 720;
    if (a.reminder && !best.exact && a.minute < 6 * 60 && (a.days || day >= 0 || plus > 0)) a.minute += 720;       // jutro o trzeciej = po poludniu
    if (!a.days) {
      if (plus >= 0) {
        a.date = dateOf(alarmTime(t.tm_year + 1900, t.tm_mon, t.tm_mday + plus, 720));
        if (alarmNext(a.minute, 0, a.date, now) <= now) { r.cmd = VA_PAST; return r; }
      } else if (day >= 0) a.date = dateOf(alarmNext(a.minute, 1 << day, 0, now + 1));
      else a.date = alarmPickDate(a.minute, now);
    }
  }

  // tresc: to, co zostalo
  std::vector<string> c;
  for (size_t i = p.n ? p.t[tr].word + 1 : 0; i < p.w.size(); i++) {
    if (p.w[i].used) continue;
    string raw = p.w[i].raw, f = fold(raw);
    while (raw.size() && strchr(".,!?;:", raw.back())) raw.pop_back();
    if (raw.empty() || f.empty()) continue;
    if (c.empty() && any(f, "mi", "mnie", "nam", "nas", "prosze", "ze", "zeby", "zebym", "zebysmy", "aby", "abym", "i", "tylko")) continue;
    c.push_back(raw);
  }
  while (c.size() && any(fold(c.back()), "o", "na", "w", "i", "za", "prosze", "zeby")) c.pop_back();
  string s;
  for (auto &x : c) s += (s.size() ? " " : "") + x;
  s = upperFirst(s);
  if (s.empty() && a.reminder) s = "Minął ustawiony czas";
  size_t len = s.size() < sizeof(a.text) - 1 ? s.size() : sizeof(a.text) - 1;
  while (len < s.size() && len && ((uint8_t)s[len] & 0xC0) == 0x80) len--;
  memcpy(a.text, s.c_str(), len);
  a.text[len] = 0;
  return r;
}

void alarmWhen(const Alarm &a, time_t now, char *out, int n) {
  static const char *const on[] = {"w poniedziałek", "we wtorek", "w środę", "w czwartek", "w piątek", "w sobotę", "w niedzielę"};
  static const char *const each[] = {"poniedziałki", "wtorki", "środy", "czwartki", "piątki", "soboty", "niedziele"};
  char d[120] = "";
  if (a.days == 127) snprintf(d, sizeof(d), "codziennie");
  else if (a.days == 31) snprintf(d, sizeof(d), "od poniedziałku do piątku");
  else if (a.days == 96) snprintf(d, sizeof(d), "w weekendy");
  else if (a.days) {
    for (int i = 0; i < 7; i++)
      if (a.days >> i & 1) { int l = strlen(d); snprintf(d + l, sizeof(d) - l, "%s%s", l ? ", " : i == 1 ? "we " : "w ", each[i]); }
  } else {
    struct tm t, x;
    localtime_r(&now, &t);
    time_t at = alarmTime(a.date / 10000, a.date / 100 % 100 - 1, a.date % 100, 720), noon = alarmTime(t.tm_year + 1900, t.tm_mon, t.tm_mday, 720);
    long k = (long)((at - noon + 43200) / 86400);
    localtime_r(&at, &x);
    if (k == 0) snprintf(d, sizeof(d), "dzisiaj");
    else if (k == 1) snprintf(d, sizeof(d), "jutro");
    else if (k > 1 && k < 7) snprintf(d, sizeof(d), "%s", on[(x.tm_wday + 6) % 7]);
    else snprintf(d, sizeof(d), "%u.%02u", (unsigned)(a.date % 100), (unsigned)(a.date / 100 % 100));
  }
  snprintf(out, n, "%s o %d:%02d", d, a.minute / 60, a.minute % 60);
}
