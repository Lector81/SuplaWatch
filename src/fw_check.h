#pragma once
// Sprawdzanie pliku aktualizacji w trakcie odbierania. Bez zaleznosci od Arduino (tests/test_logic.cpp).
// Przyjmuje firmware.bin (sam program) oraz firmware.factory.bin (caly obraz od adresu 0x0) - z niego bierze tylko program.
#include <stdint.h>
#include <string.h>

class FwStream {
 public:
  enum Err : uint8_t { OK = 0, NOT_IMAGE, WRONG_CHIP, NO_APP, WRITE_FAILED, NOT_OURS, INCOMPLETE };
  typedef bool (*Sink)(const uint8_t *d, int n, void *ctx);

  char version[16] = "";          // wersja odczytana z pliku
  uint32_t written = 0;           // ile bajtow programu przekazano dalej

  Err feed(const uint8_t *d, int n, Sink sink, void *ctx) {
    while (n > 0) {
      if (skip_) {                                   // bootloader i tablica partycji z obrazu fabrycznego
        int k = (uint32_t)n < skip_ ? n : (int)skip_;
        skip_ -= k; d += k; n -= k;
        continue;
      }
      if (len_ < HDR) {
        int k = n < HDR - len_ ? n : HDR - len_;
        memcpy(hdr_ + len_, d, k);
        len_ += k; d += k; n -= k;
        if (len_ < HDR) return OK;
        if (hdr_[0] != 0xE9) return factory_ ? NO_APP : NOT_IMAGE;
        if ((hdr_[12] | hdr_[13] << 8) != 0x000D) return WRONG_CHIP;            // 0x000D = ESP32-C6
        uint32_t desc = hdr_[32] | hdr_[33] << 8 | hdr_[34] << 16 | (uint32_t)hdr_[35] << 24;
        if (desc != 0xABCD5432) {                    // to nie program, tylko bootloader: obraz fabryczny
          if (factory_) return NO_APP;
          factory_ = true;
          skip_ = 0x10000 - HDR;
          len_ = 0;
          continue;
        }
        if (!pass(hdr_, HDR, sink, ctx)) return WRITE_FAILED;
        continue;
      }
      return pass(d, n, sink, ctx) ? OK : WRITE_FAILED;
    }
    return OK;
  }
  Err finish() const { return len_ < HDR || written < 100000 ? INCOMPLETE : version[0] ? OK : NOT_OURS; }

  static const char *text(Err e) {
    switch (e) {
      case OK: return "OK";
      case NOT_IMAGE: return "To nie jest plik z programem (.bin).";
      case WRONG_CHIP: return "Ten plik jest dla innego układu niż ESP32-C6.";
      case NO_APP: return "W pliku nie ma programu, tylko bootloader.";
      case WRITE_FAILED: return "Błąd zapisu do pamięci.";
      case NOT_OURS: return "To nie jest program Supla Watch.";
      default: return "Plik dotarł niekompletny.";
    }
  }

 private:
  static const int HDR = 36;
  uint8_t hdr_[HDR];
  int len_ = 0;
  uint32_t skip_ = 0;
  bool factory_ = false;
  int match_ = 0, vlen_ = -1;     // szukanie znacznika
  char v_[16];

  bool pass(const uint8_t *d, int n, Sink sink, void *ctx) {
    static const char key[] = "SUPLAWATCH-FW:";
    for (int i = 0; i < n && !version[0]; i++) {
      char c = (char)d[i];
      if (vlen_ >= 0) {
        bool ok = (c >= '0' && c <= '9') || c == '.' || (c >= 'a' && c <= 'z') || c == '-';
        if (ok && vlen_ < (int)sizeof(v_) - 1) { v_[vlen_++] = c; continue; }
        if (c == 0 && vlen_ > 0) { v_[vlen_] = 0; memcpy(version, v_, vlen_ + 1); }
        vlen_ = -1;
        match_ = 0;
      }
      match_ = c == key[match_] ? match_ + 1 : c == key[0] ? 1 : 0;
      if (match_ == (int)sizeof(key) - 1) { vlen_ = 0; match_ = 0; }
    }
    written += n;
    return sink(d, n, ctx);
  }
};
