#pragma once
#include "weather_parse.h"
// Aktualna pogoda dla miejscowosci z ustawien, z serwisu Open-Meteo (bez konta i klucza, co 20 minut)
void weatherTick();                  // w loop()
bool weatherGet(WeatherData &w);     // false = brak miejscowosci albo danych nowszych niz 2 h
const char *weatherError();          // powod ostatniego niepowodzenia, "" = brak
void weatherSkipped();               // zadanie dzwieku pominelo pobranie (trwa aktualizacja)
void weatherFetch();                 // wolane przez zadanie dzwieku
