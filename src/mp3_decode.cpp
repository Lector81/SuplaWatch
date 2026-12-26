#include "mp3_decode.h"
#include <stdlib.h>
#include <string.h>
#include "libhelix-mp3/mp3dec.h"

// pamiec dla dekodera Helix (zwykly stos sterty)
extern "C" void *helix_malloc(int size) { return malloc(size); }
extern "C" void helix_free(void *ptr) { free(ptr); }

static const int WINDOW = 4096;

long mp3DecodeStream(int (*read)(uint8_t *out, int max, void *src), void *src, const Mp3Sink &sink) {
  HMP3Decoder dec = MP3InitDecoder();
  if (!dec) return -1;
  // bufor wyjsciowy Helix: do 2 kanalow x 1152 probki
  short *pcm = (short *)malloc(2 * 1152 * sizeof(short));
  short *mono = (short *)malloc(1152 * sizeof(short));
  uint8_t *win = (uint8_t *)malloc(WINDOW);      // okno danych; najdluzsza ramka MP3 ma 1441 bajtow
  if (!pcm || !mono || !win) {
    free(pcm); free(mono); free(win); MP3FreeDecoder(dec);
    return -1;
  }

  unsigned char *p = win;
  int left = 0;
  bool eof = false;
  auto fill = [&]() {
    if (eof || left >= WINDOW / 2) return;
    memmove(win, p, left);
    p = win;
    while (!eof && left < WINDOW) {
      int n = read(win + left, WINDOW - left, src);
      if (n <= 0) eof = true; else left += n;
    }
  };
  fill();

  // pomin naglowek ID3v2 (tagi z nazwa/autorem), jesli jest
  if (left >= 10 && p[0] == 'I' && p[1] == 'D' && p[2] == '3') {
    int tag = 10 + (((p[6] & 0x7F) << 21) | ((p[7] & 0x7F) << 14) | ((p[8] & 0x7F) << 7) | (p[9] & 0x7F));
    while (tag > 0 && left > 0) {
      int n = tag < left ? tag : left;
      p += n; left -= n; tag -= n;
      fill();
    }
  }

  long total = 0;
  bool formatSent = false, aborted = false;
  int badFrames = 0;

  while (left > 0 && !aborted) {
    fill();
    int off = MP3FindSyncWord(p, left);
    if (off < 0) {
      if (eof) break;
      p += left - 1;      // ostatni bajt moze byc poczatkiem naglowka ramki
      left = 1;
      continue;
    }
    p += off;
    left -= off;
    fill();

    int leftBefore = left;
    int err = MP3Decode(dec, &p, &left, pcm, 0);
    if (err == ERR_MP3_NONE) {
      MP3FrameInfo fi;
      MP3GetLastFrameInfo(dec, &fi);
      if (fi.nChans < 1 || fi.samprate <= 0 || fi.outputSamps <= 0) continue;
      if (!formatSent) {
        formatSent = true;
        if (sink.onFormat && !sink.onFormat(fi.samprate, sink.ctx)) { aborted = true; break; }
      }
      int frames = fi.outputSamps / fi.nChans;
      if (frames > 1152) frames = 1152;
      if (fi.nChans == 1) {
        memcpy(mono, pcm, frames * sizeof(short));
      } else {
        for (int i = 0; i < frames; i++) mono[i] = (short)(((int)pcm[2 * i] + (int)pcm[2 * i + 1]) / 2);
      }
      total += frames;
      if (sink.onPcm && !sink.onPcm(mono, frames, sink.ctx)) aborted = true;
    } else if (err == ERR_MP3_INDATA_UNDERFLOW) {
      break;  // koniec danych
    } else if (err == ERR_MP3_MAINDATA_UNDERFLOW) {
      if (left == leftBefore && left > 0) { p++; left--; }  // Helix zwykle sam przesuwa wskaznik za ramke
      continue;  // pierwsze ramki strumienia bez danych glownych - normalne
    } else {
      // uszkodzona ramka (lub ramka bez poprzednich danych): Helix juz przesunal wskaznik za nia - nie przesuwamy drugi raz,
      // bo to gubi synchronizacje. Reczne przesuniecie o bajt tylko gdy dekoder nic nie zuzyl.
      if (++badFrames > 200) break;
      if (left == leftBefore && left > 0) { p++; left--; }
    }
  }

  free(pcm);
  free(mono);
  free(win);
  MP3FreeDecoder(dec);
  return formatSent ? total : -1;
}

struct MemSrc { const uint8_t *p; size_t left; };
static int readMem(uint8_t *out, int max, void *c) {
  MemSrc *m = (MemSrc *)c;
  int n = m->left < (size_t)max ? (int)m->left : max;
  memcpy(out, m->p, n);
  m->p += n;
  m->left -= n;
  return n;
}
long mp3DecodeBuffer(const uint8_t *data, size_t size, const Mp3Sink &sink) {
  MemSrc m = {data, size};
  return mp3DecodeStream(readMem, &m, sink);
}
