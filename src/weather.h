#pragma once
#include <Arduino.h>
#include "weather_parse.h"
// Aktualna pogoda dla miejscowosci z ustawien, z serwisu Open-Meteo (bez konta i klucza, co 20 minut)
void weatherTick();                  // w loop()
bool weatherGet(WeatherData &w);     // false = brak miejscowosci albo danych nowszych niz 2 h
const char *weatherError();          // powod ostatniego niepowodzenia, "" = brak
struct Place;
void weatherAsk(int8_t what, const Place *p = nullptr);         // pytanie glosowe: WQ_NOW, WQ_WHEN albo za ile dni (weather_say.h)
bool weatherAnswer(String &say, String &note);   // w loop(): true = gotowa odpowiedz (say puste = tylko napis)
void weatherSkipped();               // zadanie dzwieku pominelo pobranie (trwa aktualizacja)
void weatherFetch();                 // wolane przez zadanie dzwieku
