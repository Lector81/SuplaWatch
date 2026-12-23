#pragma once
#include <stdint.h>

// Historia temperatury. Zrodlem jest SUPLA Cloud (tak jak w aplikacji na telefonie), a zapasem wlasny zapis panelu.
// Oba trafiaja do pliku /h<ID>.bin w pamieci urzadzenia (ok. 3,2 KB na kanal).
enum HistState : uint8_t { HS_IDLE = 0, HS_LOADING, HS_FAILED };

void historyTick();                                   // w loop(): wlasny zapis, wymaga ustawionego zegara
void historyColumns(uint32_t channelId, uint32_t now, int days, int16_t *lo, int16_t *hi, int n);
void historyRequest(uint32_t channelId, int days);    // pobierz brakujace pomiary z chmury (w tle)
HistState historyState(uint32_t channelId);
uint32_t historyRev();                                // rosnie po kazdej zmianie danych lub stanu pobierania
void historyFetch(uint32_t channelId, int days);      // wolane przez zadanie dzwieku, ktore ma wolna pamiec na TLS
