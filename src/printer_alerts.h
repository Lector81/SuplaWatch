#pragma once
// Nieprzeczytane powiadomienia o wydrukach, najwyzej jedno na drukarke. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include "printer_parse.h"

class PrinterAlerts {
public:
  struct Item {
    PrEvent e;
    uint8_t idx;           // ktora drukarka; razem z nazwa, bo dwie moga nazywac sie tak samo
    uint32_t at;           // millis() zdarzenia
    char done[6];          // godzina zdarzenia "21:57", pusta = zegar nieustawiony
    PrinterData p;
  };
  int count() const { return n; }
  const Item &item(int i) const { return it[i]; }
  // Nowe zdarzenie zastepuje poprzednie tej samej drukarki, a innych drukarek nie rusza
  void add(PrEvent e, int idx, const PrinterData &p, uint32_t at, const char *done) {
    for (int i = 0; i < n; i++) if (same(it[i], idx, p)) { drop(i); break; }
    if (n == MAX_PRINTERS) drop(0);
    Item &x = it[n++];
    x.e = e;
    x.idx = (uint8_t)idx;
    x.at = at;
    x.p = p;
    snprintf(x.done, sizeof(x.done), "%s", done);
  }
  // Co pokazac: najpierw drukarka, ktora czeka, potem najstarsze; nullptr = nic
  const Item *top() const { int i = topIdx(); return i < 0 ? nullptr : &it[i]; }
  void ack() { int i = topIdx(); if (i >= 0) drop(i); }      // nacisnieto OK
  void clear() { n = 0; }
  // Swiezy odczyt: sprawa nieaktualna, gdy drukarka drukuje dalej albo juz co innego
  void update(int idx, const PrinterData &p) {
    if (p.state != PS_PREPARE && !(p.state == PS_RUN && !p.err[0])) return;
    for (int i = 0; i < n; i++) if (same(it[i], idx, p)) { drop(i); return; }
  }
private:
  Item it[MAX_PRINTERS];
  int n = 0;
  static bool same(const Item &x, int idx, const PrinterData &p) { return x.idx == idx && !strcmp(x.p.name, p.name); }
  int topIdx() const {
    for (int i = 0; i < n; i++) if (it[i].e == PE_PROBLEM) return i;
    return n ? 0 : -1;
  }
  void drop(int i) { for (n--; i < n; i++) it[i] = it[i + 1]; }
};
