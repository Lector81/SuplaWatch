#pragma once
#include "supla_proto.h"
#include <Arduino.h>
#include "announce.h"
#include "channels.h"

enum SuplaLink : uint8_t { SL_NO_CONFIG = 0, SL_NO_WIFI, SL_CONNECTING, SL_OK, SL_ERROR };

struct SuplaStatus {
  volatile SuplaLink link;
  volatile int http;            // kod: wynik rejestracji SUPLA (>0) albo blad polaczenia (<0)
  volatile uint32_t cmdSeq;     // rosnie po kazdej komendzie / wyniku komendy
  volatile uint32_t rev;        // rosnie po kazdej zmianie listy lub stanu kanalow
  char cmdMsg[96];              // tekst ostatniej komendy
};

extern SuplaStatus suplaStatus;

// Kanal widoczny dla panelu (panel dziala jak aplikacja na telefonie)
struct SuplaChanInfo {
  int32_t id;
  int32_t func;
  bool online;
  bool child;          // przypisany do innego kanalu widocznego dla panelu
  char caption[48];
  char state[40];
};

// Kanal wybrany w konfiguracji (indeks = pozycja w cfg.ch)
struct SuplaUsed {
  bool known;          // serwer podal ten kanal
  int32_t func;
  ChanKind kind;
  GateState gate;      // tylko bramy, furtki i drzwi z czujnikiem
  ChanColor color;
  ChanEvent event;     // stan do komunikatow mowionych
  uint32_t tempId;     // kanal termometru z historia: wlasny albo przypisany do termostatu, 0 = brak
  bool hasTemp;        // termometr z aktualnym pomiarem
  float temp;
  int8_t pos;          // suwak rolety (procent zamkniecia) lub sciemniacza, -1 = nieznany
  bool screen;         // dotkniecie otwiera osobny ekran
  Setpoint set;        // termostat
  HvacMode mode;
  char name[48];
  char state[40];      // pusty = SUPLA nie podaje stanu
  char brief[40];      // to, czego nie pokaze ikona: pomiar, procent, "offline"
  uint8_t icon;        // IconId z icons.h
  bool offline;
};

void suplaBegin();                       // uruchamia zadanie klienta SUPLA
void suplaSend(ChanOp op, int used, int param = 0);   // kolejkuje polecenie (OP_BOTH: used bez znaczenia, OP_SET: param = procent, OP_TEMP: dziesiate stopnia)
String suplaDiag();                      // diagnostyka do /log
String suplaLinkDetail();                // opis stanu polaczenia (np. powod odrzucenia rejestracji)

int suplaChannelCount();
int suplaChannelMax();                   // limit kanalow pamietanych przez panel
bool suplaChannelGet(int idx, SuplaChanInfo &out);
// Pomiar dowolnego termometru widocznego dla panelu; name = nazwa kanalu (pusta, gdy panel go nie zna). false = brak odczytu
int suplaLevel(uint32_t id);             // procent zamkniecia rolety (albo jasnosci), -1 = nieznany, offline lub brak polaczenia
bool suplaTemperature(uint32_t id, float &t, char *name, size_t n);
bool suplaUsedGet(int used, SuplaUsed &out);
uint32_t suplaTakeSent();                // bity kanalow bez czujnika, do ktorych wlasnie wyslano polecenie
void suplaConfigChanged();               // zmieniono wybrane kanaly
// Token i adres SUPLA Cloud (czeka na odpowiedz serwera do 8 s). Nie wywolywac z zadania klienta SUPLA ani z loop().
bool suplaCloudToken(String &token, String &host, uint16_t &port, String &err);
void suplaCloudTokenDrop();              // token odrzucony - przy nastepnym uzyciu popros o nowy
// Sprawdzenie identyfikatora dostepu w SUPLA (reset hasla do strony). Trwa kilka sekund; zadanie klienta na ten czas rozlacza sie z serwerem.
bool suplaVerifyStart(int accessId, const String &password);
SuplaVerify suplaVerifyState();
bool suplaBothReady();                   // skonfigurowano "otworz obie bramy"
