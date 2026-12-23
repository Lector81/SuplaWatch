#pragma once
// Odbior odpowiedzi HTTP/1.1 po kawalku: kod, naglowki, tresc zwykla lub "chunked". Bez zaleznosci od Arduino.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

class HttpBody {
 public:
  typedef bool (*Sink)(const uint8_t *data, int n, void *ctx);
  int status = 0;
  char *location = nullptr;     // opcjonalny bufor na adres przekierowania (bywa dluzszy niz line_)
  int locationMax = 0;

  // false = blad formatu albo odbiorca odmowil przyjecia danych
  bool feed(const uint8_t *d, int n, Sink sink, void *ctx) {
    for (int i = 0; i < n && st_ != DONE;) {
      if (st_ == HEAD || st_ == SIZE || st_ == TRAILER) {
        char c = (char)d[i++];
        if (c != '\n') {
          if (c == '\r') continue;
          if (st_ == HEAD && location && len_ == 9 && inLoc_ < 0 && strncasecmp(line_, "location:", 9) == 0) inLoc_ = 0;
          if (inLoc_ >= 0) {
            if (inLoc_ < locationMax - 1 && !(c == ' ' && inLoc_ == 0)) { location[inLoc_++] = c; location[inLoc_] = 0; }
          } else if (len_ < (int)sizeof(line_) - 1) line_[len_++] = c;
          continue;
        }
        inLoc_ = -1;
        line_[len_] = 0;
        int l = len_;
        len_ = 0;
        if (st_ == HEAD) { if (!header(l)) return false; }
        else if (st_ == TRAILER) { if (l == 0) st_ = DONE; }
        else if (l > 0) {      // pusta linia konczy poprzedni kawalek
          char *end;
          left_ = strtol(line_, &end, 16);
          if (end == line_ || left_ < 0) return false;
          st_ = left_ ? BODY : TRAILER;
        }
        continue;
      }
      int k = n - i;
      if (left_ >= 0 && k > left_) k = (int)left_;
      if (k > 0 && !sink(d + i, k, ctx)) return false;
      i += k;
      if (left_ >= 0) { left_ -= k; if (left_ == 0) st_ = chunked_ ? SIZE : DONE; }
    }
    return true;
  }
  bool headersDone() const { return st_ != HEAD; }
  bool done() const { return st_ == DONE; }
  bool endOk() const { return st_ == DONE || (st_ == BODY && left_ < 0); }   // wolno skonczyc zamknieciem polaczenia

 private:
  enum { HEAD, SIZE, BODY, TRAILER, DONE } st_ = HEAD;
  char line_[160];
  int len_ = 0, inLoc_ = -1;
  long left_ = -1;       // -1 = do zamkniecia polaczenia
  bool chunked_ = false;

  bool header(int l) {
    if (!status) {
      if (strncmp(line_, "HTTP/1.", 7) != 0 || l < 12) return false;
      status = atoi(line_ + 9);
      return status > 0;
    }
    if (l > 0) {
      for (char *p = line_; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
      if (!strncmp(line_, "content-length:", 15)) left_ = atol(line_ + 15);
      if (!strncmp(line_, "transfer-encoding:", 18) && strstr(line_, "chunked")) chunked_ = true;
      return true;
    }
    if (status == 100) { status = 0; return true; }
    if (chunked_) { st_ = SIZE; left_ = 0; }
    else st_ = left_ == 0 ? DONE : BODY;
    return true;
  }
};
