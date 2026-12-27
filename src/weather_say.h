#pragma once
// Pytania o pogode i odpowiedzi pelnym zdaniem: "W Poznaniu jest pochmurno i jest 5,2 stopnia Celsjusza."
// Bez zaleznosci od Arduino, przyklady sa w tests/test_logic.cpp.
#include "weather_parse.h"
#include <string>
#include <time.h>

enum : int8_t { WQ_NONE = -1,          // to nie jest pytanie o pogode
                WQ_WHERE = -5,         // nieznana miejscowosc
                WQ_GREET = -4,         // powitanie z data, godzina i pogoda (greeting.h)
                WQ_NOW = -2, WQ_WHEN = -3 };   // teraz; o pogode, ale nieznany termin ("w weekend"). 0..6 = za tyle dni
int weatherQuestion(const char *norm, int wday);      // norm: male litery bez polskich znakow (voiceNormalize), wday: dzisiejszy dzien tygodnia
std::string cityIn(const char *city);                 // "Poznań" -> "w Poznaniu", "Wrocław" -> "we Wrocławiu"
std::string degreesText(int t10);                         // 52 -> "5,2 stopnia Celsjusza", 30 -> "3 stopnie Celsjusza"
int ymdAfter(time_t now, int days);                   // 20261228
// where = "w Poznaniu"; note = krotki napis na ekran
void sayNow(const char *where, int code, bool day, int t10, std::string &say, std::string &note);
std::string skyText(int code, bool day);                // jak weatherText(), ale w dzien "słonecznie" zamiast "bezchmurnie"
std::string sayWeather(const char *where, int code, bool day);  // "W Poznaniu jest pochmurno."
void sayDay(const char *where, int days, int wday, const WeatherDay &d, std::string &say, std::string &note);
