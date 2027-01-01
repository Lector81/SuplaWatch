#pragma once
#include <Arduino.h>
#include "supla_api.h"
#include "weather_parse.h"
#include "printer_parse.h"

#define C_BLACK 0x0000
#define C_WHITE 0xFFFF
#define C_GREEN 0x2E8A
#define C_RED 0xF9E7
#define C_YELLOW 0xFE60
#define C_ORANGE 0xFC40
#define C_GREY 0x8C71
#define C_CYAN 0x5E9F

// Ekran stanu polaczenia (po starcie, bez polaczenia i po przesunieciu palcem od gory)
struct UiRow {
  String label;
  String value;
  uint16_t color;
  int8_t bars = -1;      // sila sygnalu 0-4, rysowana z prawej; -1 = brak
};

struct UiModel {
  uint16_t linkColor;    // stan polaczenia: zmiana odswieza liste (bez polaczenia ikony sa szare)
  String linkText;       // krotko, w naglowku listy
  String clock;
  bool showStatus;       // true = ekran stanu, false = lista kanalow
  String title;          // napis pod logo
  UiRow rows[3];
  String hint;           // dolna linia ekranu stanu
  String empty;          // tekst zamiast listy, gdy nie wybrano kanalow
  // Przytrzymanie BOOT: ekran z odliczaniem zamiast strony aktualizacji (pusty tytul = brak)
  String holdTitle, holdText;
  int holdLeft = 0;      // sekundy, 0 = bez liczby
  bool holdDanger = false;
  // Ostrzezenie o otwarciu: wysuwa sie z dolu, dopoki warnCount > 0. Na ekranie mieszcza sie trzy kanaly.
  struct Warn { String name, since; uint8_t icon = 0; } warn[3];
  int warnCount = 0;
  // Wygaszacz: zegar (clock, date) i pogoda
  String date, city;
  bool wxSensor = false, wxOk = false;   // temperatura z czujnika SUPLA: samo wx.temp10 i nazwa w city; wxOk = jest odczyt
  bool wxOn = false;
  WeatherData wx;
  // Drukarka 3D: postep na wygaszaczu i powiadomienie wysuwane z dolu (prEvent != PE_NONE)
  bool prOn = false;
  uint8_t prPct = 0;
  String prLeft, prFile, prEnd;
  PrEvent prEvent = PE_NONE;
  String prName, prWhat, prNote;         // drukarka, duzy napis (przy koncu: nazwa wydruku), wiersz pod nim
  String prSince, prHot;                 // "stoi od 12 min", "stół stygnie: 41°"
  uint8_t prRing = 0;                    // postep na linii dookola
};

void uiBegin();
void uiRender(const UiModel &m);           // przekazuje dane; rysuje tylko to, co sie zmienilo
void uiToast(const String &msg);           // komunikat w miejscu naglowka przez kilka sekund
void uiConfigChanged();                    // po zmianie ustawien bez restartu
void uiUpdate(int percent);                // ekran aktualizacji, rysuje od razu; -1 = powrot do zwyklego ekranu
void uiShowUpdate(bool on);                // strona aktualizacji (klawisz BOOT)
bool uiUpdateOpen();
int uiRingKey();                           // klawisz na dzwoniacym budziku: 0 = nic, 1 = drzemka, 2 = wylacz
int uiAlarmTapped();                       // dotknieta pozycja na liscie budzikow albo -1
bool uiPrinterOk();                        // nacisnieto "OK" na powiadomieniu o wydruku
bool uiWarnTouched();                      // nacisnieto klawisz "Wycisz" (raz po kazdym nacisnieciu)
void uiSettingsChanged(bool light);        // ustawienia, ktore nie ruszaja listy: ekran i wygaszacz zostaja; light = zmieniono jasnosc, rozjasnij
void uiWake();                             // rozjasnij ekran
struct UiAction { int used; ChanOp op; int param; };
// Obsluga dotyku, przewijania, ekranu rolety i wykresu oraz podswietlenia. true = wykonaj polecenie z out.
bool uiTick(bool down, int x, int y, UiAction &out);
