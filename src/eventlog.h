#pragma once
#include <Arduino.h>

void logInit();
void logf(const char *fmt, ...);   // dopisuje linie do dziennika (bezpieczne z wielu zadan)
String logDump();                  // caly dziennik, najnowsze na koncu
