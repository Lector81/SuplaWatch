#pragma once
// Dekodowanie MP3 z bufora w pamieci (dekoder Helix, arytmetyka stalopozycyjna - dziala szybko na ESP32-C6 bez FPU).
// Modul nie zalezy od Arduino. Wyjscie: PCM 16-bit mono (stereo jest usredniane).
#include <stdint.h>
#include <stddef.h>

struct Mp3Sink {
  // Wywolywane raz, przed pierwszymi probkami. Zwrocenie false przerywa dekodowanie.
  bool (*onFormat)(int sampleRate, void *ctx);
  // Kolejna porcja probek mono. Zwrocenie false przerywa dekodowanie.
  bool (*onPcm)(const int16_t *mono, int frames, void *ctx);
  void *ctx;
};

// Zwraca liczbe zdekodowanych probek (mono) albo -1, gdy w danych nie ma poprawnej ramki MP3.
long mp3DecodeBuffer(const uint8_t *data, size_t size, const Mp3Sink &sink);
