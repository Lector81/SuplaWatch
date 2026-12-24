#pragma once
// Trzy sygnaly ostrzezenia o otwarciu liczone na biezaco (16 kHz, mono). Same liczby calkowite - procesor ESP32-C6 nie ma jednostki
// zmiennoprzecinkowej. Bez zaleznosci od Arduino, sprawdzane w tests/test_logic.cpp.
#include <math.h>
#include <stdint.h>

enum Signal : uint8_t { SIG_GONG = 0, SIG_BEEPS, SIG_SIREN, SIG_COUNT };

class SignalGen {
 public:
  static const int RATE = 16000;

  void begin(int kind) {
    kind_ = kind < 0 || kind >= SIG_COUNT ? SIG_BEEPS : kind;
    for (int i = 0; i <= 256; i++) tab_[i] = (int16_t)lroundf(32767 * sinf(i * 6.2831853f / 256));
    seg_ = -1;
    left_ = 0;
  }

  // Wypelnia out kolejnymi probkami; zwraca ich liczbe, 0 = koniec
  int fill(int16_t *out, int n) {
    int k = 0;
    for (; k < n; k++) {
      if (!left_ && !next()) break;
      out[k] = sample();
      left_--;
      pos_++;
    }
    return k;
  }

 private:
  int16_t tab_[257];
  int kind_ = 0, seg_ = -1, hz_ = 0;
  uint32_t left_ = 0, pos_ = 0, ph_ = 0, inc_ = 0, sweep_ = 0;
  uint32_t env_[3];                                      // Q30, zanikanie trzech skladowych gongu

  bool next() {
    static const uint16_t gong[][2] = {{880, 450}, {659, 1100}, {0, 300}, {880, 450}, {659, 1100}};   // Hz, ms
    static const uint16_t beeps[][2] = {{1400, 120}, {0, 90}, {1400, 120}, {0, 90}, {1400, 120}, {0, 540}};
    int ms = 0;
    seg_++;
    if (kind_ == SIG_GONG && seg_ < 5) { hz_ = gong[seg_][0]; ms = gong[seg_][1]; }
    else if (kind_ == SIG_BEEPS && seg_ < 24) { hz_ = beeps[seg_ % 6][0]; ms = beeps[seg_ % 6][1]; }
    else if (kind_ == SIG_SIREN && seg_ < 1) { hz_ = 550; ms = 5000; }
    left_ = ms * (RATE / 1000);
    pos_ = ph_ = sweep_ = 0;
    inc_ = step(hz_);
    for (uint32_t &e : env_) e = 1u << 30;
    return left_ > 0;
  }

  static uint32_t step(int hz) { return (uint32_t)(((uint64_t)hz << 32) / RATE); }
  int wave(uint32_t ph) const {                          // sinus z tablicy, interpolacja liniowa
    int i = ph >> 24, f = (ph >> 16) & 255;
    return tab_[i] + (((tab_[i + 1] - tab_[i]) * f) >> 8);
  }
  int32_t edge(int32_t v, uint32_t in, uint32_t out) const {   // lagodny poczatek i koniec, bez trzaskow
    if (pos_ < in) v = v * (int32_t)pos_ / (int32_t)in;
    if (left_ < out) v = v * (int32_t)left_ / (int32_t)out;
    return v;
  }

  int16_t sample() {
    if (!hz_) return 0;
    int32_t v;
    if (kind_ == SIG_GONG) {
      static const uint32_t fall[] = {201349, 335573, 536902};    // o ile maleje skladowa w jednej probce: 2^30 * (1 - e^(-q / 16000)), q = 3, 5, 8
      static const int32_t amp[] = {12800, 5760, 3200};
      int64_t s = 0;
      for (int k = 0; k < 3; k++) {
        s += (int64_t)((wave(ph_ * (k + 1)) * amp[k]) >> 15) * (env_[k] >> 15);
        env_[k] -= (uint32_t)(((uint64_t)env_[k] * fall[k]) >> 30);
      }
      v = edge((int32_t)(s >> 15), 80, 800);
    } else {
      v = (wave(ph_) * 18000 >> 15) + (wave(ph_ * 3) * 5400 >> 15);
      v = kind_ == SIG_SIREN ? edge(v, 480, 480) : edge(v, 96, 96);
      if (kind_ == SIG_SIREN && (pos_ & 31) == 0) {               // wysokosc plynie miedzy 550 a 1250 Hz, raz na sekunde
        inc_ = step(900 - 350 * wave(sweep_ + 0x40000000u) / 32767);
        sweep_ += (uint32_t)(((uint64_t)32 << 32) / RATE);
      }
    }
    ph_ += inc_;
    return (int16_t)v;
  }
};
