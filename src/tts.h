#pragma once
#include <Arduino.h>

// Synteza mowy online (Azure Speech albo ElevenLabs). Kazde zdanie jest pobierane raz i zapisywane jako MP3 w pamieci flash lub na karcie SD,
// wiec kolejne odtworzenia nie potrzebuja internetu. Wywolywac tylko z zadania dzwieku.
enum TtsProvider : uint8_t { TTS_OFF = 0, TTS_AZURE, TTS_ELEVEN };
bool ttsReady();                                    // wybrano dostawce i podano klucz
bool ttsCached(const char *text);
bool ttsFetch(const char *text, String &err);       // pobiera i zapisuje; wymaga ok. 25 KB wolnej pamieci na TLS
void ttsSdReset();                                  // po ponownym zamontowaniu karty
uint8_t *ttsLoad(const char *text, size_t &size);   // malloc; nullptr = brak
