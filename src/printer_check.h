#pragma once
// Wynik ostatniego odczytu drukarek krok po kroku: polaczenie, plik monitor.json, dane. Strona "Polaczenie", przycisk "Sprawdz odczyt".
// Bez zaleznosci od Arduino (tests/test_logic.cpp).
#include "printer_parse.h"

enum PrConn : uint8_t { PC_OK, PC_REFUSED, PC_SILENT };      // silent = brak odpowiedzi do konca limitu czasu
struct PrCheck {
  PrinterAddr addr;
  uint32_t seq, at;          // numer odczytu (0 = jeszcze zadnego) i millis() zakonczenia
  uint32_t ms;               // ile trwalo polaczenie
  PrConn conn;
  bool html, big, noMem;     // html = zamiast danych przyszla strona (logowanie); big = plik nie miesci sie w buforze
  int code, bytes, printers; // kod HTTP (0 = brak odpowiedzi), rozmiar pliku, liczba drukarek (-1 = nieznany format)
};

// Krotki powod niepowodzenia na karte, ekran i do dziennika; "" = odczyt dziala
inline const char *printerWhy(const PrCheck &c) {
  if (c.noMem) return "brak pamięci";
  if (c.conn == PC_REFUSED) return "brak połączenia: maszyna odrzuca ten port, menedżer nie działa albo nie słucha w sieci";
  if (c.conn == PC_SILENT) return "brak połączenia: maszyna nie odpowiada, sprawdź adres i zaporę";
  if (!c.code) return "menedżer drukarek nie odpowiada";
  if (c.code == 401 || c.code == 403 || c.code == 503 || (c.code >= 301 && c.code <= 308) || (c.code == 200 && c.html))
    return "menedżer nie wpuszcza panelu, sprawdź w nim opcję Publiczny monitor.json";
  if (c.code == 404) return "pod tym adresem nie ma danych drukarek, sprawdź w menedżerze opcję Publiczny monitor.json";
  if (c.code != 200) return "menedżer drukarek odrzucił zapytanie";
  if (c.big) return "plik z danymi drukarek jest za duży";
  if (c.printers < 0) return "niezrozumiała odpowiedź menedżera drukarek";
  return c.printers ? "" : "w danych z menedżera nie ma żadnej drukarki";
}

// Krok 0..2 pelnym zdaniem. 1 = dobrze, 0 = tu jest problem, -1 = nie doszlo do tego kroku
inline int printerStep(const PrCheck &c, int step, char *o, size_t n) {
  o[0] = 0;
  if (step == 0) {
    int p = c.addr.port;
    if (c.conn == PC_OK) { snprintf(o, n, "Połączenie z %s, port %d: działa (%u ms).", c.addr.host, p, (unsigned)c.ms); return 1; }
    if (c.conn == PC_REFUSED) snprintf(o, n, "Połączenie z %s, port %d: odrzucone. Menedżer nie działa, ma inny port, słucha tylko na 127.0.0.1 albo odrzuca je zapora.", c.addr.host, p);
    else snprintf(o, n, "Połączenie z %s, port %d: brak odpowiedzi. Sprawdź adres IP, zaporę na tej maszynie i reguły między sieciami w routerze.", c.addr.host, p);
    return 0;
  }
  if (c.conn != PC_OK) return -1;
  bool file = c.code == 200 && !c.html && !c.big && !c.noMem;
  if (step == 1) {
    const char *pub = "Włącz w menedżerze opcję „Publiczny monitor.json”.";
    if (file) { snprintf(o, n, "Plik monitor.json: odebrany (%d B).", c.bytes); return 1; }
    if (c.noMem) snprintf(o, n, "Plik monitor.json: panelowi zabrakło pamięci. Spróbuj jeszcze raz.");
    else if (!c.code) snprintf(o, n, "Plik monitor.json: menedżer przyjął połączenie, ale nie odpowiedział.");
    else if (c.code == 200 && c.html) snprintf(o, n, "Plik monitor.json: zamiast danych przyszła strona, zwykle logowanie. %s", pub);
    else if (c.code == 200) snprintf(o, n, "Plik monitor.json: za duży dla panelu.");
    else if (c.code >= 301 && c.code <= 308) snprintf(o, n, "Plik monitor.json: kod %d, menedżer odsyła na inną stronę, zwykle do logowania. %s", c.code, pub);
    else if (c.code == 404) snprintf(o, n, "Plik monitor.json: kod 404, nie ma go pod tym adresem. Sprawdź port. %s", pub);
    else if (c.code == 401 || c.code == 403 || c.code == 503) snprintf(o, n, "Plik monitor.json: kod %d, menedżer nie wpuszcza panelu. %s", c.code, pub);
    else snprintf(o, n, "Plik monitor.json: kod %d, menedżer odrzucił zapytanie.", c.code);
    return 0;
  }
  if (!file) return -1;
  if (c.printers > 0) { snprintf(o, n, "Dane drukarek: odczytane (%d).", c.printers); return 1; }
  snprintf(o, n, c.printers < 0 ? "Dane drukarek: plik ma nieznany format. To nie jest Bambu Lab Menager albo jego wersja jest za stara." : "Dane drukarek: plik jest poprawny, ale nie ma w nim żadnej drukarki.");
  return 0;
}
