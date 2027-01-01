#pragma once
// Wygenerowane: maski ikon (4 bity na piksel = krycie), kolor nadaje kod ekranu.
#include <stdint.h>
struct Mask { uint8_t w, h; const uint8_t *data; };
enum IconId : uint8_t { IC_GATE_CLOSED, IC_GATE_PARTIAL, IC_GATE_OPEN, IC_GARAGE_CLOSED, IC_GARAGE_PARTIAL, IC_GARAGE_OPEN, IC_DOOR_CLOSED, IC_DOOR_OPEN, IC_BULB_ON, IC_BULB_OFF, IC_POWER, IC_SHUTTER_CLOSED, IC_SHUTTER_PARTIAL, IC_SHUTTER_OPEN, IC_VALVE, IC_HVAC, IC_THERMO, IC_DROP, IC_SENSOR, IC_BOLT, IC_GAUGE, IC_TANK, IC_PRINTER };
extern const Mask kIcons[];
extern const Mask kLogoSmall, kLogoBig;
