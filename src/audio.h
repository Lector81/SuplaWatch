#pragma once
#include <Arduino.h>

// Komunikaty glosowe z syntezy mowy (tts.cpp) i sygnaly, odtwarzane przez kodek ES8311 i wzmacniacz na plytce.
void audioPreInit();                    // wywolac PRZED uiBegin(): karta SD i wyswietlacz dziela magistrale SPI
void audioBegin();                      // montuje karte SD i uruchamia zadanie odtwarzania
void audioSay(const char *text);        // zdanie z syntezy mowy (kolejkowane, nie blokuje)
void audioSayNow(const char *text);     // jak wyzej, ale probuje takze tuz po bledzie uslugi (uzytkownik czeka na odpowiedz)
void audioSayOnce(const char *text);    // jak audioSayNow, ale nagranie znika po odtworzeniu (np. pogoda: zdanie sie nie powtorzy)
void audioPrepare(const char *text);    // pobiera zdanie na zapas, nic nie odtwarza
bool audioSdReady();                    // karta SD zamontowana (w razie potrzeby montuje); tylko z zadania dzwieku
bool audioHistory(uint32_t channelId, int days);   // pobranie historii temperatury w tym samym zadaniu (jedno TLS naraz)
bool audioUpdate(bool install);              // sprawdzenie lub pobranie nowej wersji programu
bool audioIdle();                       // kolejka pusta i nic nie gra
void audioBeep(int hz);                 // krotki sygnal potwierdzenia (kolejkowany)
void audioWarn(int signal, int volume = 0);   // sygnal ostrzezenia (signals.h, kolejkowany); volume > 0 = budzik: wlasna glosnosc, dziala takze przy wylaczonych dzwiekach
void audioWarnSay(const char *text, int volume = 0);    // zdanie po sygnale ostrzezenia
bool audioPrinters();                   // odczytaj drukarki 3D przez https (printer.h)
bool audioWeather();                    // pobierz pogode w tle (weather.h)
void audioWarnStop();                   // ucisza sygnal i kasuje czekajace ostrzezenia
void audioRemount();                    // ponowne zamontowanie karty SD (wynik w dzienniku)
String audioStatus();                   // stan karty SD i ostatniego odtwarzania
bool audioReadMic16k(int16_t *mono512);  // 512 probek mono 16 kHz z mikrofonu (blokuje ok. 32 ms)
bool audioBusy();                        // true w trakcie odtwarzania komunikatu i chwile po nim
