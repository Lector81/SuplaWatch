#pragma once
#include <Arduino.h>
#include <FS.h>

// Synteza mowy online (Azure Speech albo ElevenLabs). Kazde zdanie jest pobierane raz i zapisywane jako MP3 w pamieci flash lub na karcie SD,
// wiec kolejne odtworzenia nie potrzebuja internetu. Wywolywac tylko z zadania dzwieku.
enum TtsProvider : uint8_t { TTS_OFF = 0, TTS_AZURE, TTS_ELEVEN };
bool ttsReady();                                    // wybrano dostawce i podano klucz
bool ttsCached(const char *text);
bool ttsFetch(const char *text, String &err);       // pobiera i zapisuje; wymaga ok. 25 KB wolnej pamieci na TLS
void ttsSdReset();                                  // po ponownym zamontowaniu karty
fs::File ttsOpen(const char *text);                 // nagranie do odtworzenia; puste = brak
void ttsForget(const char *text);                   // usun nagranie, ktore nie przyda sie drugi raz
