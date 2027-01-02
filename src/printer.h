#pragma once
#include "printer_parse.h"
#include "printer_check.h"
// Drukarki 3D z Bambu Lab Menager (adres na stronie "Polaczenie").
// Odczyt co 10 s we wlasnym zadaniu, zwyklym http i tylko z sieci domowej: nie przerywa nasluchu, dzwieku ani budzika.
void printerTick();                          // w loop()
int printerCount();                          // ile drukarek: 0 = funkcja wylaczona, 1 takze przed pierwszym odczytem
bool printerVisible(int i);                  // czy pokazac karte na liscie (ustawienie PrShow)
void printerPin(int slot, const char *name); // drukarka z nieprzeczytanym powiadomieniem (slot 0..MAX_PRINTERS-1); "" = zadna
bool printerGet(int i, PrinterData &p);      // false = brak aktualnych danych
uint32_t printerRev();                       // rosnie po kazdej zmianie danych
uint32_t printerCheckStart();                // odczytaj teraz; zwraca numer ostatniego odczytu, nowy wynik ma wiekszy
PrCheck printerCheck();                      // wynik ostatniego odczytu krok po kroku
const char *printerError();                  // powod ostatniego niepowodzenia, "" = brak
PrEvent printerTake(int &idx, PrinterData &p);   // kolejne zdarzenie do ogloszenia (kazde raz), PE_NONE = nic nowego; idx = ktora drukarka
