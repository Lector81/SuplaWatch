#pragma once
#include "alarm_book.h"
// Budziki i przypomnienia ustawiane na stronie panelu. Uzywane tylko w zadaniu loop.
extern AlarmBook alarms;
void alarmsLoad();
void alarmsTick();                         // w loop(): terminy, dzwonienie, klawisze na ekranie, zapis
bool alarmsClock(time_t &now);             // false = panel nie zna jeszcze godziny
void alarmSpeech(const Alarm &a, char *out, int n);   // zdanie po sygnale, puste = brak
