#pragma once
// Znaczenie kanalow SUPLA dla panelu: jaki to rodzaj urzadzenia, jak opisac jego stan i jaka akcje wyslac.
// Modul nie zalezy od Arduino - jest sprawdzany testem na komputerze (tests/test_logic.cpp).
#include <stdint.h>
#include "supla_proto.h"
#include "icons.h"

enum GateState : uint8_t { GS_UNKNOWN = 0, GS_CLOSED, GS_OPEN, GS_PARTIAL, GS_OFFLINE };
enum ChanKind : uint8_t { CK_READONLY = 0, CK_GATE, CK_LOCK, CK_SWITCH, CK_SHUTTER, CK_VALVE, CK_HVAC };
enum ChanColor : uint8_t { CC_GREY = 0, CC_GREEN, CC_RED, CC_ORANGE, CC_YELLOW, CC_CYAN };
// OP_HOLD = przytrzymanie na ekranie / przycisk na stronie, OP_A / OP_B = pierwsza i druga komenda glosowa kanalu
enum ChanOp : uint8_t { OP_HOLD = 0, OP_A, OP_B, OP_BOTH,
  // tylko z osobnego ekranu: stop rolety, suwak (procent), temperatura zadana (dziesiate stopnia), tryb termostatu
  OP_STOP, OP_SET, OP_TEMP, OP_MANUAL, OP_PROGRAM };

ChanKind chanKind(int func);
bool chanIsOn(const SuplaChannel &c);                // wlaczniki, swiatla, sciemniacze
const char *chanFuncName(int func);                  // nazwa rodzaju kanalu (strona WWW i kanaly bez nazwy)
const char *chanOpLabel(int func, ChanOp op);        // np. "otwórz", "zamknij", "włącz"
const char *chanOpExample(int func, ChanOp op);      // przyklad komendy glosowej

GateState chanGateState(const SuplaChannel *c, bool invert);   // GS_UNKNOWN takze wtedy, gdy kanal nie ma czujnika
// Opis stanu na ekran i strone. Pusty tekst = SUPLA nie podaje stanu tego kanalu.
void chanStateText(const SuplaChannel &c, bool invert, char *out, int outLen, ChanColor &color);
// Czesc stanu, ktorej nie widac po ikonie: pomiary, procenty, "offline". Pusty tekst = wystarczy ikona.
void chanBrief(const SuplaChannel &c, const char *state, char *out, int outLen);
bool chanHasSlider(int func);                      // roleta, sciemniacz
int chanLevel(const SuplaChannel &c);              // polozenie suwaka 0-100, -1 = nieznane
bool chanScreenDefault(int func);                  // czy kanal domyslnie otwiera osobny ekran po dotknieciu

// Termostat: temperatura zadana w dziesiatych stopnia. dual = tryb grzanie + chlodzenie (lo = grzanie, hi = chlodzenie).
struct Setpoint { bool ok, cool, dual; int lo, hi; };
Setpoint chanSetpoint(const SuplaChannel &c);
enum HvacMode : uint8_t { HM_OFF = 0, HM_MANUAL, HM_PROGRAM };
HvacMode chanHvacMode(const SuplaChannel &c);

bool chanTemperature(const SuplaChannel &c, float &t);   // termometry; false = brak pomiaru
IconId chanIcon(const SuplaChannel &c, bool invert);
// Akcja SUPLA (ACTION_*) dla polecenia albo 0, gdy nic nie wolno / nie trzeba wysylac (powod w why)
int chanAction(const SuplaChannel &c, bool invert, ChanOp op, const char *&why);
