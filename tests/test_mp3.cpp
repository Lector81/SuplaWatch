#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <math.h>
#include "mp3_decode.h"
static std::vector<int16_t> out; static int rate = 0;
static bool fmt(int sr, void *) { rate = sr; return true; }
static bool pcm(const int16_t *m, int n, void *) { out.insert(out.end(), m, m + n); return true; }
static std::vector<uint8_t> readAll(const char *p) { FILE *f = fopen(p, "rb"); std::vector<uint8_t> v; if (!f) return v; fseek(f,0,SEEK_END); v.resize(ftell(f)); fseek(f,0,SEEK_SET); fread(v.data(),1,v.size(),f); fclose(f); return v; }
int main(int argc, char **argv) {
  auto mp3 = readAll(argv[1]); auto ref = readAll(argv[2]);
  Mp3Sink s = {fmt, pcm, nullptr};
  long n = mp3DecodeBuffer(mp3.data(), mp3.size(), s);
  // porownanie z ffmpeg: najlepsze dopasowanie przesuniecia (dekodery roznia sie opoznieniem ramek)
  const int16_t *r = (const int16_t *)ref.data(); long rn = ref.size() / 2;
  double bestErr = 1e18; int bestShift = 0;
  for (int sh = 0; sh <= 2400; sh++) {
    double e = 0, en = 0; long cnt = 0;
    for (long i = 5000; i < 8000 && i + sh < n && i < rn; i++) { double d = (double)out[i + sh] - r[i]; e += d*d; en += (double)r[i]*r[i]; cnt++; }
    if (cnt && en > 0 && e / en < bestErr) { bestErr = e / en; bestShift = sh; }
  }
  double rms = 0; for (long i = 0; i < n; i++) rms += (double)out[i]*out[i]; rms = sqrt(rms / (n ? n : 1));
  printf("%s: rate=%d probek=%ld (ffmpeg %ld) RMS=%.0f, blad wzgl. po dopasowaniu=%.4f (przesuniecie %d)\n", argv[1], rate, n, rn, rms, bestErr, bestShift);
  return (n > 0 && bestErr < 0.01) ? 0 : 1;
}
