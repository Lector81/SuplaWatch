#pragma once
// Miejscowosc w pytaniu o pogode: "jaka bedzie jutro pogoda w Warszawie" -> Warszawa i jej polozenie (cities.cpp).
// Bez zaleznosci od Arduino, przyklady sa w tests/test_logic.cpp.
#include <string>
#include <stdint.h>

enum PlaceResult : uint8_t { PLACE_NONE,        // w pytaniu nie ma miejscowosci
                             PLACE_OK, PLACE_UNKNOWN };   // jest "w ...", ale panel tego miejsca nie zna
struct Place { std::string name; int16_t lat = 0, lon = 0; };
std::string foldPl(const char *s);              // male litery bez polskich znakow, myslnik jako odstep
// norm: jak dla weatherQuestion(); rest = to samo bez miejscowosci, zeby "w Srodzie" nie bylo sroda
PlaceResult placeFind(const char *norm, Place &p, std::string &rest);
