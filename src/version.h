#pragma once
// Wersja programu. Znacznik jest zapisany w pliku .bin i po nim panel poznaje, ze aktualizacja jest od Supla Watch.
#define APP_VERSION "1.11.0"
// Skad panel pobiera nowe wersje: "uzytkownik/repo" (najnowsze wydanie na GitHubie) albo folder https://...
#ifndef UPDATE_URL
#define UPDATE_URL "Lector81/SuplaWatch"
#endif
extern const char FW_MARKER[];          // "SUPLAWATCH-FW:<wersja>"
