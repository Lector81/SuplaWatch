#pragma once
// Budzik i przypomnienia ustawiane glosem: "obudz mnie jutro o siodmej", "przypomnij mi za 20 minut o piekarniku".
// Bez zaleznosci od Arduino, zdania probne sa w tests/test_logic.cpp.
#include "alarm_book.h"

enum VoiceAlarmCmd : uint8_t { VA_NONE = 0,   // to nie jest zdanie o budziku
                               VA_SET, VA_CANCEL, VA_NO_TIME, VA_PAST };
struct VoiceAlarm {
  VoiceAlarmCmd cmd = VA_NONE;
  Alarm a = {};               // VA_CANCEL: reminder = rodzaj, minute = 1440, gdy nie podano godziny
};
VoiceAlarm voiceAlarmParse(const char *text, time_t now);
// "jutro o 7:00", "w poniedziałek o 7:00", "od poniedziałku do piątku o 7:00"
void alarmWhen(const Alarm &a, time_t now, char *out, int n);
