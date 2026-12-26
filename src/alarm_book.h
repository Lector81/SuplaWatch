#pragma once
// Budziki i przypomnienia: terminy, drzemka, zapis do tekstu. Bez zaleznosci od Arduino, sprawdzane w tests/test_logic.cpp.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct Alarm {
  bool on, reminder;         // reminder = przypomnienie, inaczej budzik
  uint16_t minute;           // od polnocy
  uint8_t days;              // bit 0 = poniedzialek ... 6 = niedziela; 0 = raz, w dniu date
  uint32_t date;             // rrrrmmdd
  char text[72];
  // stan biezacy, nie jest zapisywany
  time_t next, snooze;       // 0 = brak
  bool due;                  // dzwoni teraz
};

inline time_t alarmTime(int y, int mon, int day, int minute) {
  struct tm t = {};
  t.tm_year = y - 1900; t.tm_mon = mon; t.tm_mday = day; t.tm_hour = minute / 60; t.tm_min = minute % 60; t.tm_isdst = -1;
  return mktime(&t);
}
// Pierwszy termin nie wczesniejszy niz from; dla jednorazowego zawsze jego data, nawet miniona
inline time_t alarmNext(uint16_t minute, uint8_t days, uint32_t date, time_t from) {
  if (!days) return date ? alarmTime(date / 10000, date / 100 % 100 - 1, date % 100, minute) : 0;
  struct tm n;
  localtime_r(&from, &n);
  for (int d = 0; d < 9; d++) {
    time_t t = alarmTime(n.tm_year + 1900, n.tm_mon, n.tm_mday + d, minute);
    struct tm r;
    localtime_r(&t, &r);
    if (t >= from && (days >> ((r.tm_wday + 6) % 7) & 1)) return t;
  }
  return 0;
}
// Dzien najblizszego wystapienia tej godziny
inline uint32_t alarmPickDate(uint16_t minute, time_t now) {
  time_t t = alarmNext(minute, 127, 0, now + 1);
  struct tm r;
  localtime_r(&t, &r);
  return (r.tm_year + 1900) * 10000u + (r.tm_mon + 1) * 100 + r.tm_mday;
}
// "pn-pt", "codziennie", "pn, śr" albo "26.12"
inline void alarmDays(const Alarm &a, char *out, int n) {
  static const char *const d[] = {"pn", "wt", "śr", "cz", "pt", "so", "nd"};
  if (!a.days) snprintf(out, n, "%u.%02u", (unsigned)(a.date % 100), (unsigned)(a.date / 100 % 100));
  else if (a.days == 127) snprintf(out, n, "codziennie");
  else if (a.days == 31) snprintf(out, n, "pn-pt");
  else if (a.days == 96) snprintf(out, n, "so-nd");
  else {
    out[0] = 0;
    for (int i = 0; i < 7; i++)
      if (a.days >> i & 1) { int l = strlen(out); snprintf(out + l, n - l, "%s%s", l ? ", " : "", d[i]); }
  }
}

class AlarmBook {
 public:
  static const int MAX = 10;
  static const int LATE_ALARM = 600, LATE_REMINDER = 86400;   // o ile sekund moze sie spoznic (panel byl wylaczony)
  Alarm a[MAX];
  int n = 0;
  uint32_t rev = 1;          // rosnie po kazdej zmianie listy
  bool dirty = false;        // trzeba zapisac

  int ringing() const {      // najdawniej dzwoniacy albo -1
    int r = -1;
    for (int i = 0; i < n; i++) if (a[i].due && (r < 0 || dueSeq_[i] < dueSeq_[r])) r = i;
    return r;
  }

  void tick(time_t now) {
    for (int i = 0; i < n; i++) {
      Alarm &x = a[i];
      if (!x.on) continue;
      if (!x.next && !x.due && !x.snooze) x.next = alarmNext(x.minute, x.days, x.date, now - 30);
      if (x.snooze && now >= x.snooze) { x.snooze = 0; ring(i); }
      if (!x.next || now < x.next) continue;
      long late = (long)(now - x.next);
      if (x.days) x.next = alarmNext(x.minute, x.days, x.date, now + 1);
      else x.next = 0;
      if (late <= (x.reminder && !x.days ? LATE_REMINDER : LATE_ALARM)) { x.snooze = 0; ring(i); }
      else if (!x.days) { x.on = false; changed(); }           // za pozno: zostaje na liscie jako wylaczony
    }
  }
  void snoozeFor(int i, time_t now, int minutes) { if (ok(i)) { a[i].due = false; a[i].snooze = now + minutes * 60; rev++; } }
  void stop(int i) {
    if (!ok(i)) return;
    a[i].due = false;
    a[i].snooze = 0;
    if (a[i].days) { rev++; return; }
    if (a[i].reminder) remove(i);                              // jednorazowe przypomnienie spelnilo zadanie
    else { a[i].on = false; changed(); }
  }
  void toggle(int i, time_t now) {
    if (!ok(i)) return;
    a[i].on = !a[i].on;
    refresh(i, now);
  }
  // i < 0 = nowy. Zwraca pozycje albo -1, gdy lista jest pelna
  int set(int i, const Alarm &v, time_t now) {
    if (i >= n || (i < 0 && n >= MAX)) return -1;
    if (i < 0) i = n++;
    a[i] = v;
    refresh(i, now);
    return i;
  }
  void remove(int i) {
    if (!ok(i)) return;
    for (int k = i; k < n - 1; k++) { a[k] = a[k + 1]; dueSeq_[k] = dueSeq_[k + 1]; }
    n--;
    changed();
  }

  // Zapis: jedna linia na pozycje, "1|0|420|31|0|Praca"
  int encode(char *out, int size) const {
    int p = 0;
    out[0] = 0;
    for (int i = 0; i < n; i++)
      p += snprintf(out + p, size - p, "%d|%d|%u|%u|%lu|%s\n", a[i].on, a[i].reminder, a[i].minute, a[i].days, (unsigned long)a[i].date, a[i].text);
    return p;
  }
  void decode(const char *s) {
    n = 0;
    while (*s && n < MAX) {
      const char *e = strchr(s, '\n');
      int len = e ? (int)(e - s) : (int)strlen(s);
      Alarm x = {};
      int on, rem, at = 0;
      unsigned min, days;
      unsigned long date;
      if (sscanf(s, "%d|%d|%u|%u|%lu|%n", &on, &rem, &min, &days, &date, &at) == 5 && at > 0 && at <= len && min < 1440 && days < 128) {
        x.on = on; x.reminder = rem; x.minute = min; x.days = days; x.date = date;
        int l = len - at < (int)sizeof(x.text) - 1 ? len - at : (int)sizeof(x.text) - 1;
        memcpy(x.text, s + at, l);
        a[n++] = x;
      }
      s += len + (e ? 1 : 0);
    }
    rev++;
  }

 private:
  uint32_t dueSeq_[MAX] = {}, seq_ = 0;
  bool ok(int i) const { return i >= 0 && i < n; }
  void changed() { rev++; dirty = true; }
  void ring(int i) { if (!a[i].due) { a[i].due = true; dueSeq_[i] = ++seq_; rev++; } }
  void refresh(int i, time_t now) {
    Alarm &x = a[i];
    x.due = false;
    x.snooze = x.next = 0;
    if (x.on && !x.days && alarmNext(x.minute, 0, x.date, now) <= now) x.date = alarmPickDate(x.minute, now);   // wlaczony po terminie: nastepny raz
    if (x.on) x.next = alarmNext(x.minute, x.days, x.date, now + 1);
    changed();
  }
};
