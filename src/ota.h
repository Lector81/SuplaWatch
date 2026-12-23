#pragma once
#include <Arduino.h>

// Aktualizacja programu plikiem .bin ze strony WWW. Nowa wersja trafia na druga partycje; dziala dopiero po restarcie.
bool otaActive();                                   // trwa odbieranie: nasluch i dzwiek sa wstrzymane
void otaBegin(uint32_t total, bool remote = false);  // remote = wolane z innego zadania niz loop()
bool otaWrite(const uint8_t *data, int n);          // false = blad, opis w otaError()
bool otaEnd();                                      // sprawdza calosc i przelacza na nowa wersje
void otaAbort(const char *why);
String otaError();
String otaVersion();                                // wersja z odebranego pliku
void otaConfirmTick();                              // w loop(): po 30 s poprawnej pracy zatwierdza nowa wersje
