#include "channels.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "supla_common/proto.h"

ChanKind chanKind(int f) {
  switch (f) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR: return CK_GATE;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK: return CK_LOCK;
    case SUPLA_CHANNELFNC_POWERSWITCH:
    case SUPLA_CHANNELFNC_LIGHTSWITCH:
    case SUPLA_CHANNELFNC_STAIRCASETIMER:
    case SUPLA_CHANNELFNC_PUMPSWITCH:
    case SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH:
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_DIMMER_CCT:
    case SUPLA_CHANNELFNC_RGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB: return CK_SWITCH;
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW:
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND:
    case SUPLA_CHANNELFNC_TERRACE_AWNING:
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN:
    case SUPLA_CHANNELFNC_CURTAIN:
    case SUPLA_CHANNELFNC_VERTICAL_BLIND:
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR: return CK_SHUTTER;
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE: return CK_VALVE;
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER: return CK_HVAC;
    default: return CK_READONLY;
  }
}

const char *chanFuncName(int f) {
  switch (f) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATE: return "Brama wjazdowa";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR: return "Brama garażowa";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK: return "Furtka";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK: return "Drzwi";
    case SUPLA_CHANNELFNC_POWERSWITCH: return "Włącznik";
    case SUPLA_CHANNELFNC_LIGHTSWITCH: return "Światło";
    case SUPLA_CHANNELFNC_STAIRCASETIMER: return "Automat schodowy";
    case SUPLA_CHANNELFNC_PUMPSWITCH: return "Pompa";
    case SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH: return "Źródło ciepła";
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_DIMMER_CCT: return "Ściemniacz";
    case SUPLA_CHANNELFNC_RGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB: return "Oświetlenie RGB";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROLLERSHUTTER: return "Roleta";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEROOFWINDOW: return "Okno dachowe";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEFACADEBLIND: return "Żaluzja fasadowa";
    case SUPLA_CHANNELFNC_TERRACE_AWNING: return "Markiza";
    case SUPLA_CHANNELFNC_PROJECTOR_SCREEN: return "Ekran projektora";
    case SUPLA_CHANNELFNC_CURTAIN: return "Zasłona";
    case SUPLA_CHANNELFNC_VERTICAL_BLIND: return "Żaluzja pionowa";
    case SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR: return "Brama rolowana";
    case SUPLA_CHANNELFNC_VALVE_OPENCLOSE:
    case SUPLA_CHANNELFNC_VALVE_PERCENTAGE: return "Zawór";
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_HEAT_COOL:
    case SUPLA_CHANNELFNC_HVAC_THERMOSTAT_DIFFERENTIAL:
    case SUPLA_CHANNELFNC_HVAC_DOMESTIC_HOT_WATER: return "Termostat";
    case SUPLA_CHANNELFNC_THERMOMETER: return "Termometr";
    case SUPLA_CHANNELFNC_HUMIDITY: return "Wilgotność";
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE: return "Temperatura i wilgotność";
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW: return "Czujnik otwarcia";
    case SUPLA_CHANNELFNC_ELECTRICITY_METER: return "Licznik energii";
    default: return "Kanał";
  }
}

const char *chanOpLabel(int f, ChanOp op) {
  bool a = op == OP_A;
  switch (chanKind(f)) {
    case CK_GATE: return op == OP_HOLD ? "otwórz/zamknij" : a ? "otwórz" : "zamknij";
    case CK_LOCK: return "otwórz";
    case CK_SWITCH:
    case CK_HVAC: return op == OP_HOLD ? "włącz/wyłącz" : a ? "włącz" : "wyłącz";
    case CK_SHUTTER: return op == OP_HOLD ? "ruch/stop" : a ? "odsłoń" : "zasłoń";
    case CK_VALVE: return op == OP_HOLD ? "otwórz/zamknij" : a ? "otwórz" : "zamknij";
    default: return op == OP_HOLD ? "steruj" : a ? "komenda 1" : "komenda 2";
  }
}

const char *chanOpExample(int f, ChanOp op) {
  bool a = op == OP_A;
  switch (f) {
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR: return a ? "otwórz garaż" : "zamknij garaż";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEGATEWAYLOCK: return a ? "otwórz furtkę" : "wpuść gościa";
    case SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK: return a ? "otwórz drzwi" : "odblokuj drzwi";
    default: break;
  }
  switch (chanKind(f)) {
    case CK_GATE: return a ? "otwórz bramę" : "zamknij bramę";
    case CK_SWITCH: return f == SUPLA_CHANNELFNC_POWERSWITCH || f == SUPLA_CHANNELFNC_PUMPSWITCH || f == SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH
                               ? (a ? "włącz pompę" : "wyłącz pompę") : (a ? "zapal światło" : "zgaś światło");
    case CK_SHUTTER: return a ? "podnieś rolety" : "opuść rolety";
    case CK_VALVE: return a ? "otwórz zawór" : "zamknij zawór";
    case CK_HVAC: return a ? "włącz ogrzewanie" : "wyłącz ogrzewanie";
    default: return "";
  }
}

GateState chanGateState(const SuplaChannel *c, bool invert) {
  if (!c) return GS_UNKNOWN;
  if (!c->online) return GS_OFFLINE;
  if (!c->hasSensor) return GS_UNKNOWN;
  bool closed = c->sub0 != 0;  // serwer: czujnik otwarcia na poziomie "zamkniety"
  if (invert) closed = !closed;
  if (!closed && c->sub1 != 0) return GS_PARTIAL;  // czujnik czesciowego otwarcia
  return closed ? GS_CLOSED : GS_OPEN;
}

static double asDouble(const uint8_t *v) { double d; memcpy(&d, v, 8); return d; }
static int32_t asInt(const uint8_t *v) { int32_t i; memcpy(&i, v, 4); return i; }

static uint16_t asU16(const uint8_t *v) { uint16_t i; memcpy(&i, v, 2); return i; }

static void comma(char *s) { for (; *s; s++) if (*s == '.') *s = ','; }

bool chanIsOn(const SuplaChannel &c) {
  switch (c.func) {
    case SUPLA_CHANNELFNC_DIMMER:
    case SUPLA_CHANNELFNC_DIMMER_CCT: return c.value[0] > 0;
    case SUPLA_CHANNELFNC_RGBLIGHTING: return c.value[1] > 0;
    case SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING:
    case SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB: return c.value[0] > 0 || c.value[1] > 0;
    default: return c.value[0] != 0;
  }
}
static bool hvacOn(const SuplaChannel &c) { return c.value[1] > SUPLA_HVAC_MODE_OFF; }

void chanStateText(const SuplaChannel &c, bool invert, char *out, int n, ChanColor &col) {
  out[0] = 0;
  col = CC_GREY;
  if (!c.online) { snprintf(out, n, "Offline"); return; }
  const uint8_t *v = c.value;

  switch (chanKind(c.func)) {
    case CK_GATE:
    case CK_LOCK: {
      GateState g = chanGateState(&c, invert);
      bool door = c.func == SUPLA_CHANNELFNC_CONTROLLINGTHEDOORLOCK;
      if (g == GS_CLOSED) { snprintf(out, n, door ? "Zamknięte" : "Zamknięta"); col = CC_GREEN; }
      else if (g == GS_OPEN) { snprintf(out, n, door ? "Otwarte" : "Otwarta"); col = CC_RED; }
      else if (g == GS_PARTIAL) { snprintf(out, n, door ? "Częściowo otwarte" : "Częściowo otwarta"); col = CC_ORANGE; }
      return;
    }
    case CK_SWITCH: {
      bool on = chanIsOn(c);
      col = on ? CC_YELLOW : CC_GREY;
      bool dim = c.func == SUPLA_CHANNELFNC_DIMMER || c.func == SUPLA_CHANNELFNC_DIMMER_CCT;
      if (on && dim) snprintf(out, n, "Włączone %u%%", v[0]);
      else snprintf(out, n, on ? "Włączone" : "Wyłączone");
      return;
    }
    case CK_SHUTTER: {
      int p = (int8_t)v[0];
      if (p < 0) { snprintf(out, n, "Pozycja nieznana"); return; }
      col = p >= 100 ? CC_GREEN : p == 0 ? CC_CYAN : CC_ORANGE;
      if (p >= 100) snprintf(out, n, "Zamknięte");
      else if (p == 0) snprintf(out, n, "Otwarte");
      else snprintf(out, n, "Zamknięte %d%%", p);
      return;
    }
    case CK_VALVE:
      if (c.func == SUPLA_CHANNELFNC_VALVE_PERCENTAGE && v[0] > 0 && v[0] < 100) {
        snprintf(out, n, "Zamknięty %u%%", v[0]); col = CC_ORANGE; return;
      }
      snprintf(out, n, v[0] ? "Zamknięty" : "Otwarty");
      col = v[0] ? CC_ORANGE : CC_GREEN;
      return;
    case CK_HVAC:
    {
      uint16_t f = asU16(v + 6);
      bool heat = f & SUPLA_HVAC_VALUE_FLAG_HEATING, cool = f & SUPLA_HVAC_VALUE_FLAG_COOLING;
      snprintf(out, n, !hvacOn(c) ? "Wyłączony" : heat ? "Grzeje" : cool ? "Chłodzi" : "Włączony");
      col = !hvacOn(c) ? CC_GREY : heat ? CC_ORANGE : cool ? CC_CYAN : CC_GREEN;
    }
      return;
    default: break;
  }

  switch (c.func) {
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW: {
      bool closed = (v[0] != 0) != invert;
      snprintf(out, n, closed ? "Zamknięte" : "Otwarte");
      col = closed ? CC_GREEN : CC_RED;
      return;
    }
    case SUPLA_CHANNELFNC_NOLIQUIDSENSOR:
    case SUPLA_CHANNELFNC_HOTELCARDSENSOR:
    case SUPLA_CHANNELFNC_ALARMARMAMENTSENSOR:
    case SUPLA_CHANNELFNC_MAILSENSOR:
    case SUPLA_CHANNELFNC_CONTAINER_LEVEL_SENSOR:
    case SUPLA_CHANNELFNC_FLOOD_SENSOR:
    case SUPLA_CHANNELFNC_MOTION_SENSOR:
    case SUPLA_CHANNELFNC_BINARY_SENSOR:
    case SUPLA_CHANNELFNC_SMOKE_SENSOR:
    case SUPLA_CHANNELFNC_CARBON_MONOXIDE_SENSOR:
    case SUPLA_CHANNELFNC_GAS_SENSOR: {
      bool act = (v[0] != 0) != invert;
      snprintf(out, n, act ? "Aktywny" : "Nieaktywny");
      col = act ? CC_ORANGE : CC_GREY;
      return;
    }
    case SUPLA_CHANNELFNC_THERMOMETER: {
      double t = asDouble(v);
      if (!(t > -273.0 && t < 10000.0)) return;
      snprintf(out, n, "%.1f °C", t); break;
    }
    case SUPLA_CHANNELFNC_HUMIDITY:
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE: {
      double t = asInt(v) / 1000.0, h = asInt(v + 4) / 1000.0;
      bool okT = c.func != SUPLA_CHANNELFNC_HUMIDITY && t > -273.0, okH = h >= 0 && h <= 100;
      if (okT && okH) snprintf(out, n, "%.1f °C  %.0f%%", t, h);
      else if (okT) snprintf(out, n, "%.1f °C", t);
      else if (okH) snprintf(out, n, "%.0f%%", h);
      break;
    }
    case SUPLA_CHANNELFNC_WINDSENSOR:
    case SUPLA_CHANNELFNC_PRESSURESENSOR:
    case SUPLA_CHANNELFNC_RAINSENSOR:
    case SUPLA_CHANNELFNC_WEIGHTSENSOR:
    case SUPLA_CHANNELFNC_DEPTHSENSOR:
    case SUPLA_CHANNELFNC_DISTANCESENSOR: {
      double d = asDouble(v);
      if (!(d >= 0 && d < 1e9)) return;   // wartosci ujemne = brak pomiaru
      if (c.func == SUPLA_CHANNELFNC_WINDSENSOR) snprintf(out, n, "%.1f m/s", d);
      else if (c.func == SUPLA_CHANNELFNC_PRESSURESENSOR) snprintf(out, n, "%.0f hPa", d);
      else if (c.func == SUPLA_CHANNELFNC_RAINSENSOR) snprintf(out, n, "%.1f mm", d / 1000.0);
      else if (c.func == SUPLA_CHANNELFNC_WEIGHTSENSOR) { if (d >= 1000) snprintf(out, n, "%.2f kg", d / 1000.0); else snprintf(out, n, "%.0f g", d); }
      else snprintf(out, n, "%.2f m", d);
      break;
    }
    case SUPLA_CHANNELFNC_ELECTRICITY_METER: {
      uint32_t e; memcpy(&e, v + 1, 4);   // TElectricityMeter_Value: flags, energia * 0,01 kWh
      snprintf(out, n, "%.2f kWh", e / 100.0); break;
    }
    case SUPLA_CHANNELFNC_CONTAINER:
    case SUPLA_CHANNELFNC_SEPTIC_TANK:
    case SUPLA_CHANNELFNC_WATER_TANK:
      if (v[0] >= 1 && v[0] <= 101) snprintf(out, n, "%u%%", v[0] - 1);
      break;
    default: return;
  }
  if (out[0]) { comma(out); col = CC_CYAN; }
}

int chanAction(const SuplaChannel &c, bool invert, ChanOp op, const char *&why) {
  why = "";
  ChanKind k = chanKind(c.func);
  if (k == CK_READONLY) { why = "tego kanału nie można sterować"; return 0; }
  if (!c.online) { why = "urządzenie offline"; return 0; }
  switch (op) {
    case OP_STOP: if (k == CK_SHUTTER) return ACTION_STOP; break;
    case OP_SET: if (chanHasSlider(c.func)) return k == CK_SHUTTER ? ACTION_SHUT_PARTIALLY : ACTION_SET_RGBW_PARAMETERS; break;
    case OP_TEMP: if (k == CK_HVAC && chanSetpoint(c).ok) return ACTION_HVAC_SET_PARAMETERS; break;
    case OP_MANUAL: if (k == CK_HVAC) return ACTION_SWITCH_TO_MANUAL_MODE; break;
    case OP_PROGRAM: if (k == CK_HVAC) return ACTION_SWITCH_TO_PROGRAM_MODE; break;
    default: break;
  }
  if (op >= OP_STOP) { why = "niedozwolone polecenie"; return 0; }
  switch (k) {
    case CK_GATE: {
      // Przytrzymanie / przycisk: impuls "otworz/zamknij" zawsze - kolejnosc krokow ustala sterownik bramy.
      if (op == OP_HOLD) return ACTION_OPEN_CLOSE;
      // Glos: tylko gdy czujnik jednoznacznie pokazuje stan, z ktorego komenda ma sens
      // (impuls w trakcie ruchu moglby zatrzymac lub odwrocic brame).
      GateState g = chanGateState(&c, invert);
      if (g == (op == OP_A ? GS_CLOSED : GS_OPEN)) return ACTION_OPEN_CLOSE;
      if (g == GS_PARTIAL) why = "częściowo otwarta, nic nie wysłano";
      else if (g == GS_OPEN) why = "już otwarta";
      else if (g == GS_CLOSED) why = "już zamknięta";
      else why = "stan nieznany, nic nie wysłano";
      return 0;
    }
    case CK_LOCK: return ACTION_OPEN;
    case CK_SWITCH:
      if (op == OP_HOLD) return chanIsOn(c) ? ACTION_TURN_OFF : ACTION_TURN_ON;
      return op == OP_A ? ACTION_TURN_ON : ACTION_TURN_OFF;
    case CK_HVAC:
      if (op == OP_HOLD) return hvacOn(c) ? ACTION_TURN_OFF : ACTION_TURN_ON;
      return op == OP_A ? ACTION_TURN_ON : ACTION_TURN_OFF;
    case CK_SHUTTER:
      if (op == OP_HOLD) return ACTION_STEP_BY_STEP;
      return op == OP_A ? ACTION_REVEAL : ACTION_SHUT;
    case CK_VALVE:
      if (op == OP_HOLD) return c.value[0] ? ACTION_OPEN : ACTION_CLOSE;
      return op == OP_A ? ACTION_OPEN : ACTION_CLOSE;
    default: return 0;
  }
}

void chanBrief(const SuplaChannel &c, const char *state, char *out, int n) {
  out[0] = 0;
  if (!c.online) { snprintf(out, n, "offline"); return; }
  if (chanKind(c.func) == CK_READONLY) {
    if (state[0] >= '0' && state[0] <= '9') snprintf(out, n, "%s", state);
    else if (state[0] == '-') snprintf(out, n, "%s", state);
    return;
  }
  const char *sp = strrchr(state, ' ');
  if (sp && strchr(sp, '%')) snprintf(out, n, "%s", sp + 1);
}

IconId chanIcon(const SuplaChannel &c, bool invert) {
  switch (chanKind(c.func)) {
    case CK_GATE: {
      GateState g = chanGateState(&c, invert);
      int s = g == GS_OPEN ? 2 : g == GS_PARTIAL ? 1 : 0;
      return (IconId)((c.func == SUPLA_CHANNELFNC_CONTROLLINGTHEGARAGEDOOR ? IC_GARAGE_CLOSED : IC_GATE_CLOSED) + (s == 2 ? 2 : s));
    }
    case CK_LOCK: {
      GateState g = chanGateState(&c, invert);
      return g == GS_OPEN || g == GS_PARTIAL ? IC_DOOR_OPEN : IC_DOOR_CLOSED;
    }
    case CK_SWITCH:
      if (c.func == SUPLA_CHANNELFNC_POWERSWITCH || c.func == SUPLA_CHANNELFNC_PUMPSWITCH || c.func == SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH) return IC_POWER;
      return chanIsOn(c) && c.online ? IC_BULB_ON : IC_BULB_OFF;
    case CK_SHUTTER: {
      int p = (int8_t)c.value[0];
      if (c.func == SUPLA_CHANNELFNC_ROLLER_GARAGE_DOOR) return p == 0 ? IC_GARAGE_OPEN : p > 0 && p < 100 ? IC_GARAGE_PARTIAL : IC_GARAGE_CLOSED;
      return p == 0 ? IC_SHUTTER_OPEN : p > 0 && p < 100 ? IC_SHUTTER_PARTIAL : IC_SHUTTER_CLOSED;
    }
    case CK_VALVE: return IC_VALVE;
    case CK_HVAC: return IC_HVAC;
    default: break;
  }
  bool closed = (c.value[0] != 0) != invert;
  switch (c.func) {
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE: return closed ? IC_GATE_CLOSED : IC_GATE_OPEN;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR: return closed ? IC_GARAGE_CLOSED : IC_GARAGE_OPEN;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR: return closed ? IC_DOOR_CLOSED : IC_DOOR_OPEN;
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW: return closed ? IC_SHUTTER_CLOSED : IC_SHUTTER_OPEN;
    case SUPLA_CHANNELFNC_THERMOMETER:
    case SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE: return IC_THERMO;
    case SUPLA_CHANNELFNC_HUMIDITY:
    case SUPLA_CHANNELFNC_RAINSENSOR:
    case SUPLA_CHANNELFNC_NOLIQUIDSENSOR:
    case SUPLA_CHANNELFNC_FLOOD_SENSOR: return IC_DROP;
    case SUPLA_CHANNELFNC_ELECTRICITY_METER: return IC_BOLT;
    case SUPLA_CHANNELFNC_CONTAINER:
    case SUPLA_CHANNELFNC_SEPTIC_TANK:
    case SUPLA_CHANNELFNC_WATER_TANK: return IC_TANK;
    case SUPLA_CHANNELFNC_WINDSENSOR:
    case SUPLA_CHANNELFNC_PRESSURESENSOR:
    case SUPLA_CHANNELFNC_WEIGHTSENSOR:
    case SUPLA_CHANNELFNC_DEPTHSENSOR:
    case SUPLA_CHANNELFNC_DISTANCESENSOR: return IC_GAUGE;
    default: return IC_SENSOR;
  }
}

bool chanTemperature(const SuplaChannel &c, float &t) {
  if (!c.online) return false;
  double d;
  if (c.func == SUPLA_CHANNELFNC_THERMOMETER) d = asDouble(c.value);
  else if (c.func == SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE) d = asInt(c.value) / 1000.0;
  else return false;
  if (!(d > -273.0 && d < 1000.0)) return false;
  t = (float)d;
  return true;
}

bool chanHasSlider(int f) {
  return chanKind(f) == CK_SHUTTER || f == SUPLA_CHANNELFNC_DIMMER || f == SUPLA_CHANNELFNC_DIMMER_CCT || f == SUPLA_CHANNELFNC_RGBLIGHTING ||
         f == SUPLA_CHANNELFNC_DIMMERANDRGBLIGHTING || f == SUPLA_CHANNELFNC_DIMMER_CCT_AND_RGB;
}

int chanLevel(const SuplaChannel &c) {
  if (!c.online || !chanHasSlider(c.func)) return -1;
  int p = (int8_t)c.value[c.func == SUPLA_CHANNELFNC_RGBLIGHTING ? 1 : 0];
  return p < 0 ? -1 : p > 100 ? 100 : p;
}

bool chanScreenDefault(int f) {
  return chanKind(f) == CK_SHUTTER || chanKind(f) == CK_HVAC || f == SUPLA_CHANNELFNC_THERMOMETER || f == SUPLA_CHANNELFNC_HUMIDITYANDTEMPERATURE;
}

Setpoint chanSetpoint(const SuplaChannel &c) {
  Setpoint s = {false, false, false, 0, 0};
  if (chanKind(c.func) != CK_HVAC) return s;
  uint16_t f = asU16(c.value + 6);
  int h = (int16_t)asU16(c.value + 2), l = (int16_t)asU16(c.value + 4);
  uint8_t mode = c.value[1];
  bool hs = f & SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_HEAT_SET, cs = f & SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_COOL_SET;
  s.cool = mode == SUPLA_HVAC_MODE_COOL || (c.func == SUPLA_CHANNELFNC_HVAC_THERMOSTAT && (f & SUPLA_HVAC_VALUE_FLAG_COOL)) || (!hs && cs);
  s.dual = mode == SUPLA_HVAC_MODE_HEAT_COOL && hs && cs;
  if (s.dual) s.cool = false;
  s.ok = s.cool ? cs : hs;
  auto tenth = [](int v) { return (v + (v < 0 ? -5 : 5)) / 10; };
  s.lo = tenth(s.cool ? l : h);
  s.hi = s.dual ? tenth(l) : s.lo;
  return s;
}

HvacMode chanHvacMode(const SuplaChannel &c) {
  if (!hvacOn(c)) return HM_OFF;
  return asU16(c.value + 6) & SUPLA_HVAC_VALUE_FLAG_WEEKLY_SCHEDULE ? HM_PROGRAM : HM_MANUAL;
}
