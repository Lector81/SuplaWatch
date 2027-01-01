#pragma once
#include "printer_parse.h"
// Drukarki 3D z Bambu Lab Menager w sieci lokalnej (adres na stronie "Ekran i dzwiek", odczyt co 10 s)
void printerTick();                          // w loop()
int printerCount();                          // ile drukarek: 0 = funkcja wylaczona, 1 takze przed pierwszym odczytem
bool printerVisible(int i);                  // czy pokazac karte na liscie (ustawienie PrShow)
void printerPin(const char *name);           // ta drukarka ma nieprzeczytane powiadomienie; nullptr = zadna
bool printerGet(int i, PrinterData &p);      // false = brak aktualnych danych
uint32_t printerRev();                       // rosnie po kazdej zmianie danych
const char *printerError();                  // powod ostatniego niepowodzenia, "" = brak
PrEvent printerTake(PrinterData &p);         // zdarzenie do ogloszenia (raz), PE_NONE = nic nowego
