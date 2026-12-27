#pragma once
// Powitanie po ruchu rolety: "Dzień dobry. Dziś mamy niedzielę, jest godzina 9:32. W Poznaniu jest słonecznie..."
// Bez zaleznosci od Arduino, przyklady sa w tests/test_logic.cpp.
#include <stdio.h>
#include <stdint.h>
#include <string>

enum : uint8_t { GREET_OPEN = 1, GREET_CLOSED = 2 };      // kiedy mowic (bity)

// Pilnuje polozenia jednej rolety. pos = procent zamkniecia, -1 = nieznane (offline, brak polaczenia).
class ShutterWatch {
public:
  // true = roleta wlasnie dojechala do konca. Pierwsze znane polozenie (start panelu, powrot polaczenia) tylko zapamietuje.
  bool feed(uint32_t id, int pos, uint8_t when, bool once, int32_t today) {
    if (id != chan) { chan = id; zone = 0; day[0] = day[1] = 0; }
    if (pos < 0) { zone = 0; return false; }
    // 1 = otwarta, 2 = zamknieta, 3 = pomiedzy; drgania wokol konca (0-3 %) nie licza sie jako nowy ruch
    uint8_t z = pos <= 1 ? 1 : pos >= 99 ? 2 : zone == 1 && pos <= 3 ? 1 : zone == 2 && pos >= 97 ? 2 : 3;
    bool moved = zone && z != zone && z != 3;
    zone = z;
    if (!moved || !(when & (z == 1 ? GREET_OPEN : GREET_CLOSED))) return false;
    if (once && day[z - 1] == today) return false;
    day[z - 1] = today;
    return true;
  }
private:
  uint32_t chan = 0;
  uint8_t zone = 0;
  int32_t day[2] = {0, 0};
};

inline std::string greeting(int wday, int hour, int min) {
  static const char *const D[] = {"niedzielę", "poniedziałek", "wtorek", "środę", "czwartek", "piątek", "sobotę"};
  char t[120];
  snprintf(t, sizeof(t), "%s. Dziś mamy %s, jest godzina %d:%02d.", hour >= 18 || hour < 4 ? "Dobry wieczór" : "Dzień dobry", D[wday >= 0 && wday < 7 ? wday : 0], hour, min);
  return t;
}
