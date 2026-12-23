#pragma once
// Nazwy plikow z nagranymi zdaniami. Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Skrot dostawcy, glosu i tekstu: zmiana ktoregokolwiek oznacza nowe nagranie
inline uint64_t ttsHash(const char *provider, const char *voice, const char *text) {
  uint64_t h = 1469598103934665603ULL;
  const char *parts[3] = {provider, voice, text};
  for (const char *s : parts) {
    for (; *s; s++) h = (h ^ (uint8_t)*s) * 1099511628211ULL;
    h = (h ^ 0xFF) * 1099511628211ULL;
  }
  return h;
}
inline void ttsFlashName(uint64_t h, char *out, int n) {
  snprintf(out, n, "/%08lx%08lx.mp3", (unsigned long)(h >> 32), (unsigned long)(h & 0xFFFFFFFF));
}
// Karta SD: /tts/Brama_wjazdowa_zostala_otwarta_1a2b3c4d.mp3 (bez polskich znakow)
inline void ttsSdName(uint64_t h, const char *text, char *out, int n) {
  static const char from[] = "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ", to[] = "acelnoszzACELNOSZZ";
  char s[49];
  int k = 0;
  for (const char *p = text; *p && k < 48;) {
    char c = '_';
    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')) c = *p++;
    else if ((uint8_t)*p < 0x80) p++;
    else {
      for (int i = 0; i < 18; i++) if (p[0] == from[i * 2] && p[1] == from[i * 2 + 1]) c = to[i];
      for (p++; ((uint8_t)*p & 0xC0) == 0x80; p++) {}
    }
    if (c != '_' || (k && s[k - 1] != '_')) s[k++] = c;
  }
  while (k && s[k - 1] == '_') k--;
  s[k] = 0;
  snprintf(out, n, "/tts/%s_%08lx.mp3", s, (unsigned long)(h & 0xFFFFFFFF));
}
