#pragma once
// Tresc mowionych komunikatow zwrotnych ("Brama wjazdowa została otwarta"). Bez zaleznosci od Arduino.
#include "channels.h"

enum ChanEvent : uint8_t { CE_NONE = 0, CE_ON, CE_OFF, CE_PARTIAL };   // ON = otwarte / wlaczone, OFF = zamkniete / wylaczone

bool chanWarns(int func);                                // brama, furtka, drzwi, okno: mozna ostrzegac, ze sa dlugo otwarte
void announceStillOpen(const char *name, char *out, int outLen);   // "Brama wjazdowa jest nadal otwarta."
bool chanSpeaks(int func);                               // czy ten rodzaj kanalu ma stan, o ktorym mozna powiedziec
ChanEvent chanEvent(const SuplaChannel &c, bool invert); // CE_NONE = stan nieznany
// Zdanie po zmianie stanu; pusty tekst = nic nie mow. Forma (został/została/zostało/zostały) wynika z pierwszego slowa nazwy.
void announceText(int func, const char *name, ChanEvent prev, ChanEvent now, char *out, int outLen);
