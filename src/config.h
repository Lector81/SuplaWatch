#pragma once
#include <Arduino.h>

// Cala konfiguracja pochodzi ze strony konfiguracyjnej i jest zapisana w pamieci flash.
// Zadne dane (Wi-Fi, serwer, token) nie sa wpisane na stale w kodzie.
static const int MAX_USED = 16;   // ile kanalow mozna wybrac

// Kanal SUPLA wybrany do pokazania na ekranie i sterowania
struct UsedChannel {
  uint32_t id = 0;
  bool invert = false;     // odwroc logike czujnika
  int8_t screen = -1;      // osobny ekran po dotknieciu: 0 = nie, 1 = tak, -1 = domyslnie dla rodzaju kanalu
  bool announce = false;   // mowiony komunikat po zmianie stanu
  bool warn = false;       // ostrzegaj, gdy kanal jest dlugo otwarty (openwarn.h)
  String sayOn, sayOff;    // wlasna tresc komunikatu (otwarte/wlaczone, zamkniete/wylaczone); pusta = automatyczna
  String phraseA;          // pierwsza komenda glosowa (otworz / wlacz / odslon), pusta = wylaczona
  String phraseB;          // druga komenda glosowa (zamknij / wylacz / zaslon)
};

struct Config {
  String wifiSsid;
  String wifiPass;
  String server;        // np. svr12.supla.org
  String email;         // e-mail konta SUPLA Cloud (rejestracja panelu jako aplikacji klienckiej)
  String suplaPass;     // opcjonalne haslo konta (puste = rejestracja przez okno w SUPLA Cloud)
  uint8_t guid[16] = {0};     // tozsamosc panelu jako klienta SUPLA - generowana raz
  uint8_t authKey[16] = {0};
  UsedChannel ch[MAX_USED];   // kanaly wybrane na stronie, w kolejnosci wyswietlania
  uint8_t chCount = 0;
  bool soundOn = true;      // komunikaty glosowe i sygnaly
  uint8_t volume = 70;      // glosnosc 0-100
  // Ostrzezenie o otwarciu (kanaly wlaczane osobno: UsedChannel::warn)
  uint8_t warnMin = 10;     // po tylu minutach, 1-120
  uint8_t warnSound = 1;    // sygnal: 0 = gong, 1 = piski, 2 = syrena (signals.h)
  bool warnQuiet = false;   // cisza nocna: ostrzezenie tylko na ekranie
  uint16_t warnFrom = 22 * 60, warnTo = 6 * 60;   // minuty od polnocy
  // "Otworz obie bramy": pierwsza od razu, druga po opoznieniu (0 = jednoczesnie)
  uint32_t bothFirst = 0, bothSecond = 0;   // ID kanalow (0 = funkcja wylaczona)
  uint16_t bothDelaySec = 10;
  String bothPhrase;        // komenda glosowa dla obu bram (puste = wylaczona)
  uint8_t brightness = 100; // podswietlenie 10-100 %
  uint16_t dimSec = 60;     // po tylu sekundach bez dotyku ekran przygasa (0 = nigdy)
  uint8_t dimLevel = 8;     // podswietlenie po przygaszeniu 0-100 %
  // Budzik i przypomnienia (same pozycje: alarms.h)
  uint8_t alSnooze = 10;    // drzemka w minutach, 1-60
  uint8_t alVol = 80;       // glosnosc 10-100
  uint8_t alSound = 1, rmSound = 0;   // sygnal budzika i przypomnienia (signals.h)
  uint16_t saverSec = 0;    // po tylu sekundach bez dotyku wysuwa sie wygaszacz z zegarem (0 = tylko gestem)
  String wxCity;            // miejscowosc do pogody (puste = bez pogody) i jej polozenie w setnych stopnia
  int16_t wxLat = 0, wxLon = 0;
  String wxIn;              // miejscowosc w zdaniu, np. "w Poznaniu"; puste = panel odmienia sam (weather_say.h)
  uint32_t greetChan = 0;   // roleta, ktorej ruch uruchamia powitanie (greeting.h), 0 = wylaczone
  uint8_t greetWhen = 1;    // GREET_OPEN | GREET_CLOSED
  bool greetOnce = true;    // tylko pierwszy raz danego dnia
  uint32_t wxChan = 0;      // termometr SUPLA zamiast pogody z internetu, 0 = Open-Meteo
  String prAddr;            // Bambu Lab Menager w sieci lokalnej, np. 192.168.1.10:8088 (puste = bez drukarek, printer.h)
  uint8_t prShow = 1;       // karta na liscie: 0 = zawsze, 1 = gdy drukarka jest wlaczona, 2 = tylko podczas druku (PrShow)
  bool prSaver = true;      // postep wydruku na wygaszaczu zamiast pogody
  bool prAlert = true;      // powiadomienie o koncu i problemach z wydrukiem
  uint8_t chartDays = 7;    // wykres temperatury: 1, 7 albo 30 dni
  bool setupDone = false;   // panel polaczyl sie juz kiedys z SUPLA - strona pokazuje wszystkie ustawienia
  bool touchAct = true;     // przytrzymanie kanalu na ekranie wykonuje akcje (wylaczone = tylko przewijanie i podglad)
  String webKey;            // sprawdzanie hasla do strony: sol i klucz (webauth.h); samego hasla panel nie zna

  // Synteza mowy komunikatow (tts.h)
  uint8_t tts = 0;          // 0 = wylaczona, 1 = Azure Speech, 2 = ElevenLabs
  bool ttsSd = false;       // nagrania: false = pamiec urzadzenia, true = karta SD
  String azKey, azRegion = "westeurope", azVoice = "pl-PL-ZofiaNeural";
  String elKey, elVoice = "JBFqnCBsd6RMkjVDRZzb";

  // Sterowanie glosem (rozpoznawanie mowy w internecie: Groq Whisper)
  bool voiceOn = false;     // wlacz nasluchiwanie
  bool voiceTest = false;   // tryb testowy: rozpoznaje komendy, ale nie wysyla nic do bram
  String sttUrl;            // wlasny serwer rozpoznawania mowy w sieci lokalnej, np. http://192.168.8.50:8000 (puste = Groq)
  String sttToken;          // opcjonalne haslo do tego serwera
  String groqKey;           // klucz API Groq (https://console.groq.com)
  String voiceWake = "OK Supla";   // slowo wywolawcze (puste = bez slowa wywolawczego - niezalecane)
};

extern Config cfg;
extern volatile uint32_t cfgGen;   // rosnie po kazdej zmianie ustawien bez restartu

// Ustawienia zmienia tylko strona WWW (zadanie loop). Inne zadania czytaja teksty i liste kanalow pod ta blokada.
// Kolejnosc: najpierw CfgLock, potem blokada migawki kanalow w supla_client.cpp.
struct CfgLock {
  CfgLock();
  ~CfgLock();
  CfgLock(const CfgLock &) = delete;
};

void configLoad();
void configSave();
void configErase();
void configMarkSetupDone();  // zapisuje, ze polaczenie z SUPLA sie udalo
void configDropOldPass();           // usuwa haslo zapisane jawnie przez wersje do 1.3.0
bool configHasWifi();
bool configHasSupla();      // jest serwer i e-mail - mozna sie laczyc
bool configHasChannels();   // wybrano co najmniej jeden kanal
