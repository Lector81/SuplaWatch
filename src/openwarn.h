#pragma once
// Ostrzezenie o otwarciu: ktore kanaly sa otwarte dluzej niz ustawiony czas. Bez zaleznosci od Arduino, sprawdzane w tests/test_logic.cpp.
#include <stdint.h>
#include "announce.h"

class OpenWarn {
 public:
  static const int MAX = 16;
  struct Slot {
    uint32_t id, since;     // since: sekunda, od ktorej panel widzi kanal otwarty
    bool open, known, on, muted;
  };

  // Wywolywac regularnie dla kolejnych kanalow z listy (i = pozycja, n = ich liczba). Po zmianie kolejnosci na liscie czas liczy sie dalej.
  void feed(int i, int n, uint32_t id, bool on, ChanEvent e, uint32_t nowSec) {
    if (i < 0 || i >= MAX) return;
    n_ = n > MAX ? MAX : n;
    if (s_[i].id != id) {
      int j = 0;
      while (j < MAX && s_[j].id != id) j++;
      Slot was = s_[i];
      if (j < MAX) { s_[i] = s_[j]; s_[j] = was; }
      else s_[i] = {id, 0, false, false, false, false};
    }
    Slot &s = s_[i];
    s.on = on;
    s.known = e != CE_NONE;                   // brak lacznosci: nie ostrzegaj, ale czas liczy sie dalej
    if (!s.known) return;
    bool open = e != CE_OFF;                  // czesciowo otwarte to tez otwarte
    if (open && !s.open) { s.since = nowSec; s.muted = false; }
    if (!open) s.muted = false;
    s.open = open;
  }

  bool active(int i, uint32_t nowSec, int limitMin) const {
    return i < n_ && s_[i].on && s_[i].known && s_[i].open && !s_[i].muted && nowSec - s_[i].since >= (uint32_t)limitMin * 60;
  }
  uint32_t minutes(int i, uint32_t nowSec) const { return (nowSec - s_[i].since) / 60; }
  void mute(uint32_t nowSec, int limitMin) {  // wycisza to, co teraz ostrzega - do zamkniecia i ponownego otwarcia
    for (int i = 0; i < n_; i++) if (active(i, nowSec, limitMin)) s_[i].muted = true;
  }

 private:
  Slot s_[MAX] = {};
  int n_ = 0;
};

// Cisza nocna, minuty od polnocy; zakres moze przechodzic przez polnoc. Rowne godziny = brak ciszy.
inline bool inQuiet(int now, int from, int to) { return from <= to ? now >= from && now < to : now >= from || now < to; }
