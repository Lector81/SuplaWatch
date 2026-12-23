#pragma once
#include <Arduino.h>

// Komunikaty glosowe: pliki MP3 z karty SD (zapas: te same komunikaty wkompilowane w firmware, src/clips.cpp),
// odtwarzane przez kodek ES8311 i wzmacniacz na plytce.
void audioPreInit();                    // wywolac PRZED uiBegin(): karta SD i wyswietlacz dziela magistrale SPI
void audioBegin();                      // montuje karte SD i uruchamia zadanie odtwarzania
void audioPlay(const char *clipName);   // np. "wjazdowa_otwarta" -> /wjazdowa_otwarta.mp3 (kolejkowane, nie blokuje)
void audioSay(const char *text, const char *clip);  // zdanie z syntezy mowy; clip = zapasowy plik MP3 albo ""
void audioPrepare(const char *text);    // pobiera zdanie na zapas, nic nie odtwarza
bool audioSdReady();                    // karta SD zamontowana (w razie potrzeby montuje); tylko z zadania dzwieku
bool audioHistory(uint32_t channelId, int days);   // pobranie historii temperatury w tym samym zadaniu (jedno TLS naraz)
bool audioUpdate(bool install);              // sprawdzenie lub pobranie nowej wersji programu
bool audioIdle();                       // kolejka pusta i nic nie gra
void audioBeep(int hz);                 // krotki sygnal potwierdzenia (kolejkowany)
void audioRemount();                    // ponowne zamontowanie karty SD (wynik w dzienniku)
String audioStatus();                   // stan karty SD i ostatniego odtwarzania
bool audioReadMic16k(int16_t *mono512);  // 512 probek mono 16 kHz z mikrofonu (blokuje ok. 32 ms)
bool audioBusy();                        // true w trakcie odtwarzania komunikatu i chwile po nim
