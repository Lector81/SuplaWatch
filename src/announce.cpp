#include "announce.h"
#include <stdio.h>
#include <string.h>
#include "supla_common/proto.h"

static bool isOpeningSensor(int f) {
  switch (f) {
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATEWAY:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GATE:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_GARAGEDOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_DOOR:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_ROOFWINDOW:
    case SUPLA_CHANNELFNC_OPENINGSENSOR_WINDOW: return true;
    default: return false;
  }
}
static bool isBinarySensor(int f) {
  switch (f) {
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
    case SUPLA_CHANNELFNC_GAS_SENSOR: return true;
    default: return false;
  }
}

bool chanWarns(int f) {
  ChanKind k = chanKind(f);
  return k == CK_GATE || k == CK_LOCK || (isOpeningSensor(f) && f != SUPLA_CHANNELFNC_OPENINGSENSOR_ROLLERSHUTTER);
}

bool chanSpeaks(int f) { return chanKind(f) != CK_READONLY || isOpeningSensor(f) || isBinarySensor(f); }

ChanEvent chanEvent(const SuplaChannel &c, bool invert) {
  if (!c.online) return CE_NONE;
  switch (chanKind(c.func)) {
    case CK_GATE:
    case CK_LOCK:
      switch (chanGateState(&c, invert)) {
        case GS_OPEN: return CE_ON;
        case GS_CLOSED: return CE_OFF;
        case GS_PARTIAL: return CE_PARTIAL;
        default: return CE_NONE;
      }
    case CK_SWITCH: return chanIsOn(c) ? CE_ON : CE_OFF;
    case CK_HVAC: return c.value[1] > SUPLA_HVAC_MODE_OFF ? CE_ON : CE_OFF;
    case CK_VALVE: return c.value[0] == 0 ? CE_ON : CE_OFF;
    case CK_SHUTTER: {
      int p = (int8_t)c.value[0];
      return p < 0 ? CE_NONE : p == 0 ? CE_ON : p >= 100 ? CE_OFF : CE_PARTIAL;
    }
    default: break;
  }
  if (isOpeningSensor(c.func)) return ((c.value[0] != 0) != invert) ? CE_OFF : CE_ON;
  if (isBinarySensor(c.func)) return ((c.value[0] != 0) != invert) ? CE_ON : CE_OFF;
  return CE_NONE;
}

enum Gender { M, F, N, P };   // brama F, garaz M, oswietlenie N, rolety P

static bool ends(const char *w, int n, const char *suffix) {
  int k = (int)strlen(suffix);
  return n >= k && memcmp(w + n - k, suffix, k) == 0;
}
static bool begins(const char *w, const char *p) { return strncmp(w, p, strlen(p)) == 0; }

static Gender genderOf(const char *name) {
  char w[40];
  int n = 0;
  while (*name == ' ') name++;
  for (; name[n] && name[n] != ' ' && n < (int)sizeof(w) - 1; n++) w[n] = name[n] >= 'A' && name[n] <= 'Z' ? name[n] + 32 : name[n];
  w[n] = 0;
  // liczba mnoga, ktorej nie widac po koncowce
  static const char *const plural[] = {"drzwi", "wrota", "okna", "światła", "Światła", "gniazda", "zasłony", "bramy", "rolety", "lampy", "furtki", "żaluzje", "Żaluzje", "markizy", "ledy", "halogeny", "kinkiety", "pompy", "zawory", "grzejniki"};
  for (const char *p : plural) if (strcmp(w, p) == 0) return P;
  if (begins(w, "drzwi")) return P;
  if (ends(w, n, "a")) return F;
  if (ends(w, n, "o") || ends(w, n, "e") || ends(w, n, "ę") || ends(w, n, "um")) return N;
  return M;   // spolgloska, a takze przymiotnik meski ("Główny wyłącznik")
}

void announceStillOpen(const char *name, char *out, int n) {
  static const char *const end[] = {"y", "a", "e", "e"};
  Gender g = genderOf(name);
  snprintf(out, n, "%s %s nadal otwart%s.", name, g == P ? "są" : "jest", end[g]);
}

void announceText(int f, const char *name, ChanEvent prev, ChanEvent now, char *out, int n) {
  out[0] = 0;
  if (now == CE_NONE || !name[0]) return;
  Gender g = genderOf(name);
  ChanKind k = chanKind(f);
  if (now == CE_PARTIAL) {
    if ((k != CK_GATE && k != CK_LOCK) || (prev != CE_ON && prev != CE_OFF)) return;   // rolety: tylko polozenia koncowe
    snprintf(out, n, "%s %s się.", name, prev == CE_OFF ? (g == P ? "otwierają" : "otwiera") : (g == P ? "zamykają" : "zamyka"));
    return;
  }
  bool on = now == CE_ON;
  if (isBinarySensor(f)) { snprintf(out, n, "%s: %s.", name, on ? "aktywny" : "nieaktywny"); return; }
  static const char *const aux[] = {"został", "została", "zostało", "zostały"};
  static const char *const endN[] = {"y", "a", "e", "e"};
  const char *stem;
  if (k == CK_SWITCH || k == CK_HVAC) {
    bool light = k == CK_SWITCH && f != SUPLA_CHANNELFNC_POWERSWITCH && f != SUPLA_CHANNELFNC_PUMPSWITCH && f != SUPLA_CHANNELFNC_HEATORCOLDSOURCESWITCH;
    stem = light ? (on ? "zapalon" : "zgaszon") : (on ? "włączon" : "wyłączon");
  } else {
    stem = on ? "otwart" : "zamknięt";
  }
  snprintf(out, n, "%s %s %s%s.", name, aux[g], stem, endN[g]);
}
