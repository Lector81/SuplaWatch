#pragma once
// Historia temperatury jednego kanalu: 30 dni co 30 minut i ostatnia doba co 10 minut. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include <stdint.h>

static const int16_t HIST_NONE = INT16_MIN;    // brak pomiaru

// Pierscien N kolejnych przedzialow czasu; wartosci w dziesiatych czesciach stopnia
template <int N> struct HistRing {
  uint32_t last;            // numer ostatniego zapisanego przedzialu (czas UTC / dlugosc przedzialu)
  int16_t v[N];

  void clear() { last = 0; for (int16_t &x : v) x = HIST_NONE; }
  void put(uint32_t slot, int16_t value) {
    if (last && slot > last) {                 // luka = brak danych, nie stare wartosci
      uint32_t gap = slot - last;
      for (uint32_t i = 1; i <= gap && i <= (uint32_t)N; i++) v[(last + i) % N] = HIST_NONE;
    } else if (last && slot + N <= last) {
      return;                                  // starsze niz pamietany okres
    }
    v[slot % N] = value;
    if (slot > last) last = slot;
  }
  int16_t at(uint32_t slot) const { return (!last || slot > last || slot + N <= last) ? HIST_NONE : v[slot % N]; }
};

struct HistFile {
  static const uint32_t MAGIC = 0x53574832;    // "SWH2"
  static const uint32_t COARSE = 1800, FINE = 600;
  uint32_t magic;
  uint32_t cloudFrom, cloudTo;                 // jaki okres pobrano juz z SUPLA Cloud (UTC, 0 = nic)
  HistRing<1440> coarse;                       // 30 dni
  HistRing<144> fine;                          // 24 godziny

  void clear() { magic = MAGIC; cloudFrom = cloudTo = 0; coarse.clear(); fine.clear(); }
  bool valid() const { return magic == MAGIC; }
};

// Srednia z kolejnych pomiarow w przedziale; pomiary musza przychodzic rosnaco w czasie
template <int N> struct HistAvg {
  uint32_t slot = 0; long sum = 0; int n = 0;
  void add(HistRing<N> &r, uint32_t s, int tenths) {
    if (n && s != slot) flush(r);
    slot = s; sum += tenths; n++;
  }
  void flush(HistRing<N> &r) {
    if (n) r.put(slot, (int16_t)((sum + (sum < 0 ? -n / 2 : n / 2)) / n));
    sum = 0; n = 0;
  }
};

// Dopisuje do dst wszystko, co jest w src (pobrane z chmury ma pierwszenstwo przed wlasnym zapisem)
template <int N> void histMerge(HistRing<N> &dst, const HistRing<N> &src) {
  if (!src.last) return;
  for (uint32_t s = src.last > (uint32_t)N ? src.last - N + 1 : 1; s <= src.last; s++)
    if (src.at(s) != HIST_NONE) dst.put(s, src.at(s));
}

// Najmniejsza i najwieksza wartosc w kazdej z n kolumn wykresu konczacego sie w chwili now. Pusta kolumna: lo > hi.
inline void histColumns(const HistFile &h, uint32_t now, int days, int16_t *lo, int16_t *hi, int n) {
  for (int i = 0; i < n; i++) { lo[i] = INT16_MAX; hi[i] = INT16_MIN; }
  uint32_t span = (uint32_t)days * 86400, start = now - span;
  auto add = [&](uint32_t t, int16_t v) {      // t = srodek przedzialu
    if (v == HIST_NONE || t < start) return;
    if (t > now) t = now;
    int c = (int)((uint64_t)(t - start) * (n - 1) / span);
    if (v < lo[c]) lo[c] = v;
    if (v > hi[c]) hi[c] = v;
  };
  for (uint32_t s = start / HistFile::COARSE; s <= now / HistFile::COARSE; s++) {
    bool fine = false;
    for (uint32_t k = 0; days == 1 && k < 3; k++) {
      int16_t v = h.fine.at(s * 3 + k);
      if (v != HIST_NONE) { add((s * 3 + k) * HistFile::FINE + HistFile::FINE / 2, v); fine = true; }
    }
    if (!fine) add(s * HistFile::COARSE + HistFile::COARSE / 2, h.coarse.at(s));
  }
}
