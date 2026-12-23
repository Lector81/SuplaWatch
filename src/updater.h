#pragma once
#include <Arduino.h>

// Aktualizacja z internetu: opis najnowszej wersji i plik z adresu UPDATE_URL (version.h).
// Opis jest podpisany cyfrowo, a plik musi zgadzac sie z suma SHA-256 z opisu.
enum UpdState : uint8_t { UP_IDLE = 0, UP_CHECKING, UP_CURRENT, UP_AVAILABLE, UP_DOWNLOADING, UP_DONE, UP_ERROR };

UpdState updaterState();
uint32_t updaterRev();             // rosnie po kazdej zmianie stanu
String updaterVersion();           // najnowsza wersja z serwera
String updaterMessage();           // opis bledu
int updaterPercent();
void updaterCheck();               // w tle
void updaterInstall();             // w tle; tylko w stanie UP_AVAILABLE
void updaterRun(bool install);     // wolane przez zadanie dzwieku, ktore ma wolna pamiec na TLS
