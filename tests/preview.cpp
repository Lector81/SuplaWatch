// Podglad ekranow panelu na komputerze: ten sam ui.cpp co na plytce, dane przykladowe. Zapisuje pliki PPM.
#include <Arduino_GFX_Library.h>
#include "config.h"
#include "ui.h"
#include "history.h"
#include <time.h>
int fakeStep = 0;
uint32_t fakeMs = 1000;
int fakeBacklight = 0;
uint16_t screen[284][240];
Config cfg;
SuplaStatus suplaStatus = {SL_OK, 0, 0, 1, ""};

#include "printer.h"
static PrinterData pd[2];
static int pn = 0;
static bool pvis[2] = {true, true};
static uint32_t prv = 1;
int printerCount() { return pn; }
uint32_t printerRev() { return prv; }
const char *printerError() { return ""; }
bool printerVisible(int i) { return pvis[i]; }
bool printerGet(int i, PrinterData &p) { if (i < 0 || i >= pn) return false; p = pd[i]; return true; }

struct Demo { int func; const char *name; uint8_t v0; int sub0, sub1; bool online, sensor; };
int viewIndex();
int curtainShown();
static Demo demo[] = {{20, "Brama wjazdowa", 0, 1, 0, true, true}, {30, "Brama garażowa", 0, 0, 0, true, true}, {10, "Furtka", 0, 1, 0, true, true},
  {140, "Światło na podjeździe", 1, 0, 0, true, false}, {40, "Temperatura na zewnątrz", 0, 0, 0, true, false}, {110, "Rolety w salonie", 40, 0, 0, true, false},
  {180, "Lampa w kuchni", 65, 0, 0, true, false}, {130, "Pompa ogrodowa", 0, 0, 0, false, false}, {45, "Piwnica", 0, 0, 0, true, false}, {420, "Ogrzewanie salon", 1, 0, 0, true, false}, {60, "Czujnik bramy", 0, 0, 0, true, false}, {20, "Brama bez czujnika", 0, 0, 0, true, false}};
static int hvSet = 2150, hvMode = 2, hvFlags = 1 | 4;

bool suplaUsedGet(int i, SuplaUsed &o) {
  memset(&o, 0, sizeof(o));
  if (i < 0 || i >= cfg.chCount) return false;
  const Demo &d = demo[i];
  SuplaChannel c;
  memset(&c, 0, sizeof(c));
  c.func = d.func; c.online = d.online; c.hasSensor = d.sensor; c.sub0 = d.sub0; c.sub1 = d.sub1; c.value[0] = d.v0;
  if (d.func == 40) { double t = -2.5; memcpy(c.value, &t, 8); }
  if (d.func == 45) { int32_t t[2] = {11300, 62000}; memcpy(c.value, t, 8); }
  if (d.func == 420) { c.value[1] = hvMode; int16_t v[3] = {(int16_t)hvSet, 0, (int16_t)hvFlags}; memcpy(c.value + 2, v, 6); }
  o.known = true; o.func = d.func; o.event = chanEvent(c, false); o.kind = chanKind(d.func); o.offline = !d.online; o.icon = chanIcon(c, false);
  chanStateText(c, false, o.state, sizeof(o.state), o.color);
  chanBrief(c, o.state, o.brief, sizeof(o.brief));
  snprintf(o.name, sizeof(o.name), "%s", d.name);
  o.hasTemp = chanTemperature(c, o.temp);
  o.pos = chanLevel(c); o.set = chanSetpoint(c); o.mode = chanHvacMode(c); o.screen = cfg.ch[i].screen >= 0 ? cfg.ch[i].screen > 0 : chanScreenDefault(d.func);
  if (d.func == 40 || d.func == 45) o.tempId = cfg.ch[i].id;
  if (d.func == 420) { o.tempId = 777; o.hasTemp = true; o.temp = 20.8f; snprintf(o.brief, sizeof(o.brief), "20,8 °C"); }
  return true;
}
#include "histring.h"
static HistFile hf;
static HistState hst = HS_IDLE;
static uint32_t hrev = 1, reqs = 0, reqDays = 0;
uint32_t historyRev() { return hrev; }
HistState historyState(uint32_t) { return hst; }
static uint32_t reqId = 0;
void historyRequest(uint32_t id, int d) { reqId = id; reqs++; reqDays = d; hst = HS_LOADING; hrev++; }
void historyColumns(uint32_t, uint32_t now, int days, int16_t *lo, int16_t *hi, int n) {
  auto f = [&](double t) { return (int16_t)(15 + 40 * sin(t * 6.2832 / 86400) + 30 * sin(t / 300000.0) + 6 * sin(t / 4000.0)); };
  hf.clear();
  for (uint32_t s = now / 1800 - 1439; s <= now / 1800; s++) if (s < now / 1800 - 120 || s > now / 1800 - 108) hf.coarse.put(s, f(s * 1800.0));
  for (uint32_t s = now / 600 - 143; s <= now / 600; s++) hf.fine.put(s, f(s * 600.0));
  histColumns(hf, now, days, lo, hi, n);
}
#include "updater.h"
static UpdState ust = UP_IDLE; static uint32_t urev = 1; static int upct = 0, uchk = 0, uins = 0;
UpdState updaterState() { return ust; }
uint32_t updaterRev() { return urev; }
String updaterVersion() { return "1.3.0"; }
String updaterMessage() { return "Na serwerze nie ma pliku aktualizacji."; }
int updaterPercent() { return upct; }
void updaterCheck() { uchk++; }
void updaterInstall() { uins++; }
#include "alarms.h"
AlarmBook alarms;
static UiAction lastAct;
static void save(const char *f) {
  FILE *p = fopen(f, "wb");
  fprintf(p, "P6 240 284 255\n");
  for (auto &r : screen) for (uint16_t c : r) { uint8_t b[3] = {(uint8_t)((c >> 11) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)}; fwrite(b, 1, 3, p); }
  fclose(p);
}
static int tx = 120;
static const UiModel *live = nullptr;      // jak w main.cpp: dane co 200 ms
static int run(int ms, bool down = false, int y = 0) { int f = -1; for (int t = 0; t < ms; t += 10) { fakeMs += 10; if (live && fakeMs % 200 == 0) uiRender(*live); UiAction a; if (uiTick(down, tx, y, a)) { f = a.used; lastAct = a; } } return f; }

int main() {
  cfg.chCount = 9;
  uiBegin();
  UiModel m;
  m.showStatus = true; m.title = "SUPLA"; m.hint = "Supla Watch 1.12.0 by Lector"; m.linkText = "łączenie..."; m.linkColor = C_YELLOW;
  m.rows[0] = {"POŁĄCZ TELEFON Z SIECIĄ", "SuplaWatch-4F2A", C_YELLOW}; m.rows[1] = {"I OTWÓRZ STRONĘ", "http://192.168.4.1", C_YELLOW};
  m.linkColor = C_ORANGE; uiRender(m); save("0_konfiguracja.ppm");
  m.linkColor = C_YELLOW;
  m.rows[0] = {"WI-FI", "Dom", C_GREEN}; m.rows[1] = {"ADRES PANELU", "http://192.168.1.57", C_GREEN}; m.rows[2] = {"SERWER SUPLA", "łączenie...", C_YELLOW};
  uiRender(m); save("1_start.ppm");
  { UiModel k = m; for (int b = 0; b <= 4; b++) { k.rows[0].bars = b; if (b == 2) k.rows[0].value = "Bardzo_dluga_nazwa_sieci_domowej"; uiRender(k); save((std::string("w_") + char('0' + b) + ".ppm").c_str()); } uiRender(m); }
  m.linkColor = C_GREEN; m.linkText = "SUPLA"; m.clock = "18:52"; m.rows[2] = {"SERWER SUPLA", "połączono", C_GREEN};
  uiRender(m); save("2_boot.ppm");
  m.showStatus = false; uiRender(m); run(100); save("3_lista.ppm");
  for (int y = 240; y > 60; y -= 6) run(20, true, y);
  run(60, true, 60); run(300); save("4_przewiniete.ppm");
  for (int y = 60; y < 280; y += 4) run(10, true, y);
  run(1500);
  run(750, true, 130); save("5_przytrzymanie.ppm");
  int f = run(400, true, 130);
  run(50);
  printf("akcja dla kanalu: %d\n", f);
  demo[1].sub1 = 1; suplaStatus.rev = suplaStatus.rev + 1; uiRender(m);
  uiToast("Brama garażowa: wysłano otwórz/zamknij"); run(100); save("6_komunikat.ppm"); run(6000);
  for (int y = 270; y > 60; y -= 5) run(10, true, y);
  run(60, true, 60); run(600); uiToast("Piwnica: włączono"); run(100); save("6b_komunikat.ppm"); run(6000); save("6c_po.ppm");
  for (int y = 50; y < 280; y += 3) run(10, true, y);
  run(2000);
  live = &m;
  // osobne ekrany: kazdy kanal po kolei
  cfg.chCount = 12;
  for (int i = 0; i < 12; i++) cfg.ch[i].screen = 1;
  suplaStatus.rev = suplaStatus.rev + 1; uiRender(m); run(6000);
  auto back = [&] { tx = 120; for (int y = 278; y > 190; y -= 11) run(10, true, y); run(60); };
  auto open = [&](int i) {     // przewin na poczatek, potem do kanalu i dotknij
    for (int k = 0; k < 4; k++) { for (int y = 60; y < 270; y += 7) run(10, true, y); run(300, true, 270); run(50); }
    int y = 38 + i * 66 + 30, sc = 0;
    while (y - sc > 250) { for (int t = 250; t >= 100; t -= 5) run(10, true, t); run(300, true, 100); run(50); sc += 140; }
    run(120, true, y - sc); run(80);
    if (viewIndex() != i) printf("BLAD: kanal %d, otwarto %d\n", i, viewIndex());
  };
  const char *nm[] = {"s_brama", "s_garaz", "s_furtka", "s_swiatlo", "s_temp", "s_roleta", "s_sciemniacz", "s_offline", "s_piwnica", "s_termostat", "s_czujnik", "s_bezczujnika"};
  for (int i = 0; i < 12; i++) { open(i); char f[40]; snprintf(f, sizeof(f), "%s.ppm", nm[i]); save(f); back(); if (viewIndex() >= 0) printf("BLAD: gest powrotu, kanal %d\n", i); }
  auto tap = [&](int x, int y, int ms = 60) { tx = x; lastAct = {-1, OP_HOLD, 0}; run(ms, true, y); run(60); return lastAct; };
  auto say = [&](const char *t, bool ok) { printf("%s: %s\n", t, ok ? "ok" : "BLAD"); };
  open(0); UiAction q = tap(45, 210); say("brama otworz", q.used == 0 && q.op == OP_A); q = tap(120, 210); say("brama impuls", q.used == 0 && q.op == OP_HOLD); q = tap(195, 210); say("brama zamknij", q.op == OP_B && q.used == 0); back();
  open(2); q = tap(120, 210); say("furtka", q.used == 2 && q.op == OP_A); back();
  open(3); q = tap(180, 210); say("swiatlo wylacz", q.used == 3 && q.op == OP_B); back();
  open(5); lastAct = {-1, OP_HOLD, 0}; tx = 120; run(100, true, 210); say("stop bez puszczania", lastAct.used == 5 && lastAct.op == OP_STOP); run(60);
  lastAct = {-1, OP_HOLD, 0}; for (int y = 235; y > 150; y -= 14) run(10, true, y); run(60); say("gest od przycisku nic nie wysyla", lastAct.used == -1 && viewIndex() < 0);
  open(5); tx = 60; run(50, true, 118); for (tx = 60; tx < 168; tx += 4) run(10, true, 118); save("s_suwak.ppm"); run(50); say("suwak rolety", lastAct.op == OP_SET && lastAct.param == 75); save("s_cel.ppm"); back();
  open(6); tx = 60; lastAct = {-1, OP_HOLD, 0}; run(50, true, 118); run(50, true, 270); run(50); say("rezygnacja z suwaka", lastAct.used == -1); back();
  open(9); lastAct = {-1, OP_HOLD, 0}; for (int k = 0; k < 3; k++) { tx = 200; run(50, true, 135); run(60); } save("s_term_plus.ppm"); say("termostat czeka na kolejne dotkniecia", lastAct.used == -1);
  run(1000); say("termostat +1,5", lastAct.op == OP_TEMP && lastAct.param == 230); hvSet = 2300; suplaStatus.rev = suplaStatus.rev + 1; uiRender(m); run(100);
  tx = 40; run(50, true, 135); run(60); lastAct = {-1, OP_HOLD, 0}; back(); say("wyjscie nie gubi zmiany", lastAct.op == OP_TEMP && lastAct.param == 225 && viewIndex() < 0);
  open(9); save("s_termostat.ppm"); { uint32_t r0 = reqs; tap(120, 70); say("termostat: dotkniecie pomiaru otwiera wykres termometru", reqs == r0 + 1 && reqId == 777 && viewIndex() == 9); hst = HS_IDLE; hrev++; run(60); save("t_wykres.ppm");
    static uint16_t ch[284][240]; memcpy(ch, screen, sizeof(ch)); back(); say("gest wraca do termostatu", viewIndex() == 9 && memcmp(ch, screen, sizeof(ch))); q = tap(195, 210); say("przyciski termostatu dzialaja po powrocie", q.op == OP_PROGRAM && q.used == 9);
    for (int ty : {30, 45, 74, 98}) { uint32_t r1 = reqs; tx = 120; run(40, true, ty); run(20, true, ty + 18); run(60); bool o = reqs == r1 + 1 && viewIndex() == 9; uint32_t rr = reqs; hst = HS_IDLE; tap(120, 150); say("dotkniecie z lekkim drgnieciem otwiera wykres", o && reqs == rr + 1); hst = HS_IDLE; hrev++; back(); }
    tx = 120; run(20, true, 250); run(60, true, 74); run(60); say("skok wspolrzednych nie wraca do listy", viewIndex() == 9); hst = HS_IDLE; back(); if (viewIndex() < 0) printf("BLAD: po skoku nie otwarto wykresu\n");
    fakeStep = 1; int good = 0;
    for (int k = 0; k < 10; k++) { uint32_t r1 = reqs; tap(120, 74); if (viewIndex() == 9 && reqs == r1 + 1) good++; hst = HS_IDLE; back(); if (viewIndex() != 9) { good = -99; break; } }
    fakeStep = 0; say("plynacy czas: 10 na 10 dotkniec otwiera wykres", good == 10); if (viewIndex() < 0) open(9);
    back(); say("drugi gest wraca do listy", viewIndex() < 0); }
  open(9); tx = 200; run(50, true, 135); run(60); q = tap(120, 70); say("wykres nie gubi ustawianej temperatury", q.op == OP_TEMP && q.used == 9); run(61000); say("wykres termostatu: po minucie lista", viewIndex() < 0); hst = HS_IDLE;
  open(9); q = tap(195, 210); say("termostat program", q.op == OP_PROGRAM); q = tap(45, 210); say("termostat wylacz", q.op == OP_B); back();
  // gest od gory: ekran stanu
  {
    run(300); uiRender(m); run(100);
    static uint16_t before[284][240]; memcpy(before, screen, sizeof(screen));
    auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto pullDown = [&] { tx = 120; for (int y = 8; y < 120; y += 12) run(10, true, y); };
    for (int y = 8; y < 60; y += 12) run(10, true, y); save("k_w_ruchu.ppm"); for (int y = 60; y < 120; y += 12) run(10, true, y);
    run(200); say("gest od gory rozwija ekran stanu", !same()); save("k_stan.ppm");
    auto up = [&] { run(60); for (int y = 270; y > 150; y -= 11) run(10, true, y); run(300); };
    run(30000); say("sam sie nie zwija", !same()); up(); save("k_po.ppm"); say("gest od dolu zwija", same());
    pullDown(); run(300); for (int y = 270; y > 150; y -= 11) run(10, true, y); run(300); say("gest od dolu zwija od razu", same());
    lastAct = {-1, OP_HOLD, 0}; pullDown(); run(300); run(1000, true, 150); up(); say("przytrzymanie na ekranie stanu nie steruje", lastAct.used == -1 && same());
    pullDown(); run(1500, true, 130); up(); say("palec trzymany po gescie nie steruje", lastAct.used == -1 && same());
    for (int y = 90; y < 200; y += 10) run(10, true, y); run(100); say("przewijanie listy w dol nie otwiera", viewIndex() < 0); run(4000);
    open(5); memcpy(before, screen, sizeof(screen)); pullDown(); run(300); say("dziala tez na ekranie kanalu", !same()); up(); say("wraca na ekran kanalu", same() && viewIndex() == 5); back();
    pullDown(); run(300); m.showStatus = true; uiRender(m); run(500); up(); say("bez polaczenia ekran stanu zostaje mimo gestu", !same()); m.showStatus = false; uiRender(m); run(200); say("po powrocie polaczenia znika sam", curtainShown() == 0);
    m.showStatus = true; uiRender(m); run(500); say("utrata polaczenia pokazuje go sama", !same()); m.showStatus = false; uiRender(m); run(200);
    pullDown(); run(300); uiShowUpdate(true); run(120); uiRender(m); uiShowUpdate(false); run(500); say("BOOT na rozwinietym ekranie stanu", curtainShown() == 0);
    // klawisz BOOT: strona aktualizacji
    run(4000); memcpy(before, screen, sizeof(screen));
    uiShowUpdate(true); run(120); uiRender(m); save("a_sprawdz.ppm");
    tap(120, 210); say("Sprawdz", uchk == 1 && uins == 0); ust = UP_CHECKING; urev++; run(50); save("a_sprawdzam.ppm"); tap(120, 210); say("w trakcie przycisk nieaktywny", uchk == 1);
    ust = UP_CURRENT; urev++; run(50); save("a_aktualna.ppm"); ust = UP_ERROR; urev++; run(50); save("a_blad.ppm");
    ust = UP_AVAILABLE; urev++; run(50); save("a_dostepna.ppm");
    for (int y = 235; y > 150; y -= 14) run(10, true, y); run(60); uiRender(m); run(100); say("gest w gore zamyka, nie instaluje", !uiUpdateOpen() && uins == 0 && same());
    uiShowUpdate(true); run(120); tap(120, 210); say("Aktualizuj", uins == 1 && uchk == 1); ust = UP_DOWNLOADING; upct = 42; urev++; run(50); save("a_pobieram.ppm");
    run(90000); say("podczas pobierania strona zostaje", uiUpdateOpen()); ust = UP_DONE; upct = 100; urev++; run(50); save("a_gotowe.ppm");
    ust = UP_IDLE; urev++; m.holdTitle = "Nowe hasło do strony"; m.holdLeft = 6; m.holdText = "Trzymaj, aby odblokować nadanie nowego hasła."; uiRender(m); save("b_haslo.ppm");
    m.holdDanger = true; m.holdTitle = "Puść klawisz!"; m.holdLeft = 8; m.holdText = "Zmiana hasła jest odblokowana. Dalsze trzymanie skasuje WSZYSTKIE ustawienia panelu."; uiRender(m); save("b_uwaga.ppm");
    m.holdDanger = false; m.holdTitle = "Nowe hasło do strony"; m.holdLeft = 0; m.holdText = "W ciągu 15 minut otwórz http://192.168.100.123 i przygotuj numer oraz hasło identyfikatora dostępu z SUPLA Cloud."; uiRender(m); save("b_otworz.ppm");
    { int k = uchk, n = uins; tap(120, 210); say("pod ekranem BOOT przycisk aktualizacji nie dziala", uchk == k && uins == n); }
    m.holdTitle = ""; uiRender(m);
    ust = UP_IDLE; urev++; run(61000); uiRender(m); run(100); say("po minucie bezczynnosci wraca", !uiUpdateOpen() && same());
    // aktualizacja uruchomiona ze strony WWW, przygaszony ekran z rozwinietym stanem polaczenia
    pullDown(); run(200000); ust = UP_DOWNLOADING; upct = 7; urev++; run(50); say("aktualizacja ze strony: ekran sam pokazuje postep", uiUpdateOpen() && !same()); save("a_ze_strony.ppm");
    ust = UP_ERROR; urev++; run(1000); say("po bledzie komunikat zostaje na ekranie", uiUpdateOpen()); run(61000); uiRender(m); run(100); say("potem wraca do listy", !uiUpdateOpen() && same());
    ust = UP_CHECKING; urev++; run(1000); say("samo sprawdzanie ze strony nie zaslania ekranu", !uiUpdateOpen()); ust = UP_IDLE; urev++;
  }
  {  // ostrzezenie o otwarciu
    run(4000); uiRender(m); run(200);
    static uint16_t before[284][240]; memcpy(before, screen, sizeof(screen));
    auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto on = [&](int n) { m.warnCount = n; uiRender(m); run(150); };
    m.warn[0] = {"Brama wjazdowa", "od 12 min", (uint8_t)0}; m.warn[1] = {"Drzwi balkonowe w salonie", "od 1 h 05 min", (uint8_t)0}; m.warn[2] = {"Okno w kuchni", "od 10 min", (uint8_t)0};
    { SuplaUsed u; for (int i = 0; i < 3; i++) { suplaUsedGet(1, u); m.warn[i].icon = u.icon; } }
    on(4); save("o_cztery.ppm"); on(2); save("o_dwa.ppm"); on(1); save("o_jeden.ppm"); say("ostrzezenie zaslania liste", !same());
    run(100); say("bez dotkniecia nic", !uiWarnTouched());
    q = tap(45, 150, 1200); say("dotkniecie poza klawiszem nic nie robi", q.used == -1 && !uiWarnTouched());
    tx = 60; run(60, true, 250); run(60, true, 150); run(60); say("zjechanie z klawisza nie wycisza", !uiWarnTouched());
    tx = 60; run(60, true, 250); save("o_klawisz.ppm"); run(60); say("klawisz wycisza i niczym nie steruje", lastAct.used == -1 && uiWarnTouched() && !uiWarnTouched());
    m.warnCount = 0; uiRender(m); run(20); save("o_ruch.ppm"); run(300); say("zjezdza w dol", same()); on(1);
    on(0); run(100); say("po ostrzezeniu wraca ta sama lista", same());
    lastAct = {-1, OP_HOLD, 0}; run(100, true, 130); m.warnCount = 1; uiRender(m); run(1500, true, 130); run(50); say("palec sprzed ostrzezenia nie wycisza ani nie steruje", !uiWarnTouched() && lastAct.used == -1);
    run(100, true, 130); m.warnCount = 0; uiRender(m); run(1500, true, 130); run(100); say("palec trzymany po ostrzezeniu nie steruje", lastAct.used == -1 && viewIndex() < 0 && same());
    open(9); tx = 200; run(50, true, 135); run(60); lastAct = {-1, OP_HOLD, 0}; on(1); run(100); say("ostrzezenie nie gubi ustawianej temperatury", lastAct.op == OP_TEMP && lastAct.used == 9); on(0); run(100);
    tx = 120; for (int y = 8; y < 120; y += 12) run(10, true, y); run(300); on(1); run(50); on(0); run(100); say("ostrzezenie na rozwinietym ekranie stanu", curtainShown() == 0);
    on(1); uiShowUpdate(true); run(120); uiRender(m); { static uint16_t w1[284][240]; memcpy(w1, screen, sizeof(w1)); uiShowUpdate(false); run(700); say("BOOT ma pierwszenstwo, potem ostrzezenie wraca", memcmp(w1, screen, sizeof(w1)) && !same()); }
    run(300000); say("dluzsza bezczynnosc nie zamyka ostrzezenia", !same()); m.showStatus = true; uiRender(m); m.showStatus = false; on(0); run(200); 
  }
  {  // wygaszacz z zegarem i pogoda
    m.clock = "18:52"; m.date = "sobota, 26 grudnia"; uiRender(m); uiWake(); run(6000);
    while (fakeMs / 1000 % 2) run(10); run(20);
    static uint16_t before[284][240]; memcpy(before, screen, sizeof(screen));
    auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto right = [&](int y, int from = 60, int to = 160) { for (tx = from; tx < to; tx += 12) run(10, true, y); };
    lastAct = {-1, OP_HOLD, 0};
    right(130, 60, 132); save("z_wysuwa.ppm"); run(1500, true, 130); say("gest w prawo wysuwa zegar i niczym nie steruje", !same() && lastAct.used == -1);
    run(3000); say("puszczenie palca go nie chowa", !same()); save("z_zegar.ppm");
    tx = 45; run(1200, true, 210); run(300); say("dotkniecie chowa i niczym nie steruje", same() && lastAct.used == -1 && viewIndex() < 0);
    tx = 60; run(300, true, 130); right(130, 60, 90); run(1500, true, 130); run(50); say("ruch w bok przerywa przytrzymanie", lastAct.used == -1 && same());
    m.wxOn = true; m.city = "Zakopane"; m.wx.temp10 = -125; m.wx.lo = -15; m.wx.hi = -4; m.wx.range = true;
    right(130); run(300);
    const int codes[] = {0, 1, 2, 3, 45, 63, 75, 95, 2, 0};
    for (int i = 0; i < 10; i++) { m.wx.code = codes[i]; m.wx.day = i < 8; if (i == 8) { m.wx.temp10 = 273; m.wx.lo = 9; m.wx.hi = 31; m.date = "poniedziałek, 26 października"; m.city = "Konstantynów Łódzki koło Łodzi"; } uiRender(m); run(20); save((std::string("z_") + char('0' + i) + ".ppm").c_str()); }
    for (tx = 200; tx > 120; tx -= 10) run(10, true, 100); run(300); m.wxOn = false; m.date = "sobota, 26 grudnia"; uiRender(m); run(100); say("gest w lewo chowa", same());
    { m.wxOn = m.wxSensor = m.wxOk = true; m.city = "Temperatura na zewnątrz"; const int ts[] = {55, -125, 1005, -4}; right(130); run(300);
      for (int i = 0; i < 4; i++) { m.wx.temp10 = ts[i]; uiRender(m); run(20); save((std::string("z_czujnik") + char('0' + i) + ".ppm").c_str()); }
      static uint16_t a[284][240]; memcpy(a, screen, sizeof(a));
      suplaStatus.rev = suplaStatus.rev + 1; uiSettingsChanged(false); uiRender(m); run(500); int df = 0; for (int y = 130; y < 284; y++) for (int x = 0; x < 240; x++) df += a[y][x] != screen[y][x];
      say("zapis ustawien nie chowa wygaszacza", df == 0); memcpy(a, screen, sizeof(a)); m.wxOk = false; uiRender(m); run(20); save("z_czujnik4.ppm"); say("utrata odczytu zmienia wygaszacz", memcmp(a, screen, sizeof(a)) != 0);
      for (tx = 200; tx > 120; tx -= 10) run(10, true, 100); run(300); m.wxOn = m.wxSensor = false; uiRender(m); run(100); say("wygaszacz z czujnikiem chowa sie jak zwykle", same()); }
    cfg.saverSec = 30; uiConfigChanged(); uiRender(m); run(29000); say("przed czasem lista", same()); run(1500); say("po czasie zegar", !same());
    suplaStatus.rev = suplaStatus.rev + 1; uiRender(m); run(300); say("sama aktualizacja pomiarow nie chowa", !same());
    demo[2].sub0 = 0; suplaStatus.rev = suplaStatus.rev + 1; uiRender(m); run(300); bool gone = same(); demo[2].sub0 = 1; suplaStatus.rev = suplaStatus.rev + 1; uiRender(m); run(300); say("zmiana stanu furtki chowa", gone && same());
    run(29000); say("po zmianie czas liczy sie od nowa", same()); run(1500); uiToast("Test"); run(300); save("z_komunikat.ppm"); run(5500); say("komunikat chowa", same());
    run(31000); say("znowu zegar", !same()); m.warn[0] = {"Furtka", "od 10 min", (uint8_t)0}; m.warnCount = 1; uiRender(m); run(40); save("z_ostrzezenie_ruch.ppm"); run(200); uiRender(m); run(20); save("z_ostrzezenie.ppm"); run(100); uiWarnTouched(); tap(100, 250); say("ostrzezenie zastepuje zegar", uiWarnTouched()); m.warnCount = 0; uiRender(m); run(200); say("po ostrzezeniu lista", same());
    run(31000); uiShowUpdate(true); run(120); uiShowUpdate(false); run(500); say("BOOT zamyka wygaszacz", same());
    tx = 120; for (int y = 8; y < 120; y += 12) run(10, true, y); run(300); run(40000); say("rozwiniety ekran stanu zostaje", curtainShown() > 0); for (int y = 270; y > 150; y -= 11) run(10, true, y); run(300);
    open(4); for (tx = 60; tx < 200; tx += 10) run(10, true, 132); run(100); say("na suwaku gest w bok nie wysuwa zegara", viewIndex() == 4); back(); run(300);
    cfg.dimSec = 5; uiConfigChanged(); run(40000); lastAct = {-1, OP_HOLD, 0}; tx = 100; run(1300, true, 130); run(300); say("przygaszony zegar: jedno dotkniecie chowa, nie steruje", lastAct.used == -1); 
    cfg.saverSec = 0; cfg.dimSec = 60; uiConfigChanged(); m.showStatus = true; uiRender(m); m.showStatus = false; uiRender(m); run(200);
  }
  {  // aktualizacja wysuwana z prawej
    ust = UP_IDLE; urev++; run(6000); static uint16_t before[284][240]; memcpy(before, screen, sizeof(screen));
    auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto side = [&](int y, int from, int to) { for (tx = from; from < to ? tx < to : tx > to; tx += from < to ? 12 : -12) run(10, true, y); };
    lastAct = {-1, OP_HOLD, 0}; int c0 = uchk;
    side(210, 200, 124); save("p_ruch.ppm"); run(1500, true, 210); say("gest w lewo wysuwa aktualizacje", uiUpdateOpen() && !same()); run(60);
    say("palec, ktory ja wysunal, nic nie naciska", uchk == c0 && lastAct.used == -1); save("p_strona.ppm");
    side(210, 60, 180); run(1200, true, 210); run(300); say("gest w prawo chowa, nic nie naciska", !uiUpdateOpen() && same() && uchk == c0 && lastAct.used == -1);
    for (int y = 270; y > 150; y -= 11) run(10, true, y); run(1500); bool up = !uiUpdateOpen(); for (int k = 0; k < 4; k++) { for (int y = 60; y < 270; y += 7) run(10, true, y); run(300, true, 270); run(50); }
    say("bez powiadomien z dolu nic sie nie wysuwa", up && viewIndex() < 0);
    uiShowUpdate(true); run(20); uiShowUpdate(false); run(500); say("szybkie dwa razy BOOT", !uiUpdateOpen());
    run(500); open(9); tx = 200; run(50, true, 135); run(60); lastAct = {-1, OP_HOLD, 0}; uiShowUpdate(true); run(200); say("aktualizacja nie gubi ustawianej temperatury", lastAct.op == OP_TEMP && lastAct.used == 9); uiShowUpdate(false); run(600);
    m.showStatus = true; run(200); uiShowUpdate(true); run(30); save("p_stan.ppm"); run(300); uiShowUpdate(false); run(600); save("p_stan2.ppm"); m.showStatus = false; run(600);
  }
  {  // budziki, przypomnienia i lista z dolu
    m.clock = "7:00"; m.clock = "07:00"; run(6000); static uint16_t before[284][240];
    auto keep = [&] { memcpy(before, screen, sizeof(screen)); }; auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto up = [&](int from) { tx = 120; for (int y = from; y > 150; y -= 12) run(10, true, y); run(300); };
    auto add = [&](bool rem, int min, int days, bool on, const char *t) { Alarm a = {}; a.on = on; a.reminder = rem; a.minute = min; a.days = days; a.date = 20261228; strcpy(a.text, t); alarms.a[alarms.n++] = a; alarms.rev++; };
    up(278); run(1500); keep(); up(278); run(1500); say("bez budzikow z dolu nic", same());
    add(false, 420, 31, true, "Praca"); add(true, 870, 0, true, "Wyłącz piekarnik"); add(false, 540, 96, false, ""); add(true, 1200, 5, true, "Wynieś śmieci i sprawdź bramę"); add(false, 1310, 127, true, "Leki");
    run(1500); keep(); save("b_uchwyt.ppm"); up(278); save("b_lista.ppm"); say("gest z dolu wysuwa liste", !same());
    uiAlarmTapped(); tap(120, 60); say("dotkniecie pozycji przelacza ja", uiAlarmTapped() == 0); tap(120, 125); say("druga pozycja", uiAlarmTapped() == 1);
    tx = 120; for (int y = 200; y > 60; y -= 10) run(10, true, y); run(600); save("b_lista2.ppm"); say("przewijanie nie przelacza", uiAlarmTapped() == -1); tap(120, 190); say("ostatnia pozycja po przewinieciu", uiAlarmTapped() == 4);
    tap(120, 250); run(300); say("Zamknij", same()); up(278); say("znowu lista", !same()); tx = 120; for (int y = 12; y < 90; y += 10) run(10, true, y); run(400); say("przeciagniecie w dol zamyka", same());
    up(278); run(31000); say("lista zamyka sie po 30 s", same()); for (int y = 60; y < 240; y += 7) run(10, true, y); run(1500); up(230); int sc = !same(); for (int k = 0; k < 4; k++) { for (int y = 60; y < 240; y += 7) run(10, true, y); run(300, true, 240); run(50); } run(1500); say("zwykle przewijanie kanalow dziala", sc);
    keep(); alarms.a[0].due = true; alarms.rev++; run(300); save("b_budzik.ppm"); tap(120, 100); say("poza klawiszem nic", uiRingKey() == 0 && !same()); tap(60, 250); say("drzemka", uiRingKey() == 1 && uiRingKey() == 0); tap(180, 250); say("wylacz", uiRingKey() == 2);
    alarms.a[0].due = false; alarms.rev++; run(500); say("budzik zjezdza", same());
    alarms.a[1].due = true; alarms.rev++; run(300); save("b_przyp.ppm"); m.warn[0] = {"Furtka", "od 10 min", (uint8_t)0}; m.warnCount = 1; run(500); tap(180, 250); say("budzik ma pierwszenstwo przed ostrzezeniem", uiRingKey() == 2 && !uiWarnTouched());
    alarms.a[1].due = false; alarms.rev++; run(500); save("b_potem.ppm"); tap(100, 250); say("potem ostrzezenie", uiWarnTouched() && uiRingKey() == 0); m.warnCount = 0; run(500); say("i lista", same());
    alarms.a[3].due = true; alarms.rev++; run(300); save("b_przyp2.ppm"); m.showStatus = true; run(500); tap(180, 250); say("dziala takze bez polaczenia", uiRingKey() == 2); alarms.a[3].due = false; alarms.rev++; run(500); save("b_stan.ppm"); m.showStatus = false; run(600); say("po polaczeniu lista", same());
    m.showStatus = true; run(300); alarms.a[0].due = true; alarms.rev++; run(300); m.showStatus = false; run(300); tap(180, 250); alarms.a[0].due = false; alarms.rev++; run(500); say("polaczenie wrocilo w trakcie budzika", same() && uiRingKey() == 2);
    cfg.saverSec = 10; uiConfigChanged(); run(12000); alarms.a[0].due = true; alarms.rev++; run(900); tap(60, 250); say("budzik na wygaszaczu", uiRingKey() == 1); alarms.a[0].due = false; alarms.rev++; run(600); cfg.saverSec = 0;
    up(278); alarms.a[0].due = true; alarms.rev++; run(400); save("b_z_listy.ppm"); alarms.a[0].due = false; alarms.rev++; run(500); say("budzik zastepuje otwarta liste", same());
    uiShowUpdate(true); run(300); alarms.a[0].due = true; alarms.rev++; run(300); uiShowUpdate(false); run(900); tap(180, 250); say("po stronie aktualizacji budzik czeka", uiRingKey() == 2); alarms.a[0].due = false; alarms.n = 0; alarms.rev++; run(900);
  }
  {  // drukarki 3D na poczatku listy
    run(6000); uiRender(m); run(300); static uint16_t before[284][240]; memcpy(before, screen, sizeof(screen));
    auto same = [&] { return !memcmp(before, screen, sizeof(screen)); };
    auto fling = [&](int from, int to) { tx = from; int st = from < to ? 12 : -12; for (; (to - tx) * st > 0; tx += st) run(10, true, 150); run(200); };
    PrinterData &p = pd[0];
    strcpy(p.name, "Bambu Lab A1"); strcpy(p.file, "Lampa rodzinna"); strcpy(p.end, "20:17"); p.fan = 100; strcpy(p.speed, "Standard"); strcpy(p.nozzleMm, "0,4"); strcpy(p.wifi, "-45dBm"); p.state = PS_RUN; p.pct = 64; p.minutes = 85; p.layer = 128; p.layers = 200; p.nozzle = p.nozzleSet = 220; p.bed = p.bedSet = 60; p.slots = 4;
    p.slot[0] = {"PLA", 0xF79D, 78, false, false}; p.slot[1] = {"PLA", 0xE227, 45, true, false}; p.slot[2] = {"PETG", 0xE5C7, -1, false, false}; p.slot[3] = {"", 0, -1, false, true};
    pd[1] = p; strcpy(pd[1].name, "Druga drukarka w garażu"); pd[1].state = PS_IDLE; pd[1].slots = 0;
    pn = 1; prv++; run(600); save("d_lista.ppm"); say("karta drukarki na liscie", !same());
    q = tap(120, 70); run(200); say("dotkniecie otwiera drukarke i niczym nie steruje", viewIndex() == 0 && q.used == -1); save("d_wydruk.ppm");
    static uint16_t v1[284][240]; memcpy(v1, screen, sizeof(v1)); auto page1 = [&] { return !memcmp(v1, screen, sizeof(v1)); };
    fling(180, 60); save("d_parametry.ppm"); say("gest w lewo: parametry", !page1() && viewIndex() == 0); fling(180, 60); save("d_filament.ppm"); static uint16_t v3[284][240]; memcpy(v3, screen, sizeof(v3)); fling(180, 60); say("dalej nie ma stron", !memcmp(v3, screen, sizeof(v3)));
    for (int k = 0; k < 3; k++) { const int slots[] = {4, 0, 0}; p.slots = slots[k]; p.slot[1].active = false; p.ext = {"PETG", 0x2C9F, -1, k < 2, k == 1}; if (k == 1) strcpy(p.ext.type, ""); prv++; run(300); save((std::string("d_zewn") + char('0' + k) + ".ppm").c_str()); } p.ext.active = true; prv++; fling(60, 180); fling(60, 180); save("d_wydruk_zewn.ppm"); memset(&p.ext, 0, sizeof(p.ext)); p.slots = 4; p.slot[1].active = true; prv++; run(300);
    say("gest w prawo: wydruk", page1()); tap(120, 150); say("dotkniecie przelacza strone", !page1()); tap(120, 150); tap(120, 150); say("i z powrotem", page1());
    back(); say("gest z dolu wraca do listy", viewIndex() < 0);
    lastAct = {-1, OP_HOLD, 0}; tx = 120; run(1300, true, 70); run(60); say("przytrzymanie drukarki nic nie wysyla", lastAct.used == -1 && viewIndex() == 0); back();
    { int sc = cfg.ch[0].screen; cfg.ch[0].screen = 0; q = tap(120, 136, 1200); say("kanal pod drukarka steruje wlasciwym kanalem", q.used == 0 && q.op == OP_HOLD); cfg.ch[0].screen = 1; suplaStatus.rev = suplaStatus.rev + 1; run(300); tap(120, 136); say("i otwiera wlasciwy ekran", viewIndex() == 0); back(); cfg.ch[0].screen = sc; suplaStatus.rev = suplaStatus.rev + 1; run(300); }
    lastAct = {-1, OP_HOLD, 0}; run(400, true, 136); pvis[0] = false; run(1500, true, 136); run(60); say("zmiana listy pod palcem niczym nie steruje", lastAct.used == -1 && viewIndex() < 0); run(600); say("ukryta drukarka: lista jak bez niej", same()); pvis[0] = true; run(600); say("pokazana wraca", !same());
    pn = 2; prv++; run(600); save("d_dwie.ppm"); pvis[0] = false; run(600); tap(120, 70); run(100); say("przy ukrytej pierwszej otwiera sie druga", viewIndex() == 1); save("d_bezczynna.ppm"); fling(180, 60); back(); pvis[0] = true; pn = 1; prv++; run(600);
    for (int s = 0; s < 4; s++) { const PrState st[] = {PS_PAUSE, PS_PREPARE, PS_FINISH, PS_OFFLINE}; p.state = st[s]; p.bed = s == 2 ? 41 : 60; p.steps = 4; p.step[0] = {"Nagrzewanie stołu", 2}; p.step[1] = {"Poziomowanie stołu", 1}; p.step[2] = {"Nagrzewanie dyszy", 0}; p.step[3] = {"Czyszczenie dyszy", 0}; strcpy(p.stage, s ? "Poziomowanie stołu" : "Pauza: koniec filamentu"); prv++; tap(120, 70); run(200); save((std::string("d_stan") + char('0' + s) + ".ppm").c_str()); back(); } p.steps = 0; p.state = PS_PREPARE; prv++; tap(120, 70); run(200); save("d_stary_menedzer.ppm"); p.state = PS_FAILED; prv++; run(300); save("d_przerwany.ppm"); back(); for (int k : {1, 9, 20, 41, 50, 62, 80, 88, 97, 99}) { p.state = PS_RUN; p.pct = k; prv++; tap(120, 70); run(200); save((std::string("r_") + std::to_string(k) + ".ppm").c_str()); back(); } p.bed = 60; p.state = PS_RUN; p.pct = 100; p.minutes = 1500; prv++; tap(120, 70); run(200); save("d_sto.ppm"); back(); p.pct = 64; p.minutes = 85; prv++; run(300);
    m.prOn = true; m.prPct = 64; m.prLeft = "1 h 25 min"; m.prEnd = "koniec 20:17"; m.prFile = "Lampa rodzinna"; fling(60, 180); run(500); save("d_wygaszacz.ppm"); { static uint16_t z[284][240]; memcpy(z, screen, sizeof(z)); m.prPct = 65; run(300); say("postep na wygaszaczu sie odswieza", memcmp(z, screen, sizeof(z))); } m.prPct = 100; m.prLeft = "pauza"; run(300); save("d_wygaszacz2.ppm"); tap(120, 150); run(600); m.prOn = false;
    m.prEvent = PE_PROBLEM; m.prName = "Bambu Lab A1"; m.prWhat = "Koniec filamentu"; m.prNote = "PLA, slot 2"; m.prSince = "stoi od 12 min"; m.prRing = 64; run(600); save("d_problem.ppm"); m.prWhat = "Dysza oblepiona filamentem"; run(300); save("d_problem2.ppm"); tap(120, 120); say("poza klawiszem nic", !uiPrinterOk()); tap(120, 262); say("pod klawiszem tez dziala", uiPrinterOk()); tap(120, 225); say("OK na powiadomieniu", uiPrinterOk() && !uiPrinterOk() && !uiWarnTouched());
    m.warn[0] = {"Furtka", "od 10 min", (uint8_t)0}; m.warnCount = 1; run(600); tap(120, 250); say("ostrzezenie o otwarciu ma pierwszenstwo", uiWarnTouched() && !uiPrinterOk()); m.warnCount = 0; run(600); tap(120, 250); say("potem znowu drukarka", uiPrinterOk());
    m.prEvent = PE_DONE; m.prWhat = "Pierwszy"; run(600); tx = 120; run(150, true, 225); m.prWhat = "Drugi"; uiRender(m); run(150, true, 225); run(60); say("zmiana powiadomienia pod palcem: OK nie dziala", !uiPrinterOk()); tap(120, 225); say("kolejne nacisniecie potwierdza drugie", uiPrinterOk());
    m.prEvent = PE_DONE; m.prWhat = "Bardzo dluga nazwa pliku z modelem lampy rodzinnej"; m.prNote = "skończone o 21:57"; m.prSince = ""; m.prHot = "stół stygnie: 41°"; m.prRing = 100; run(600); save("d_gotowe.ppm"); m.prEvent = PE_NONE; run(600); say("po powiadomieniu lista", viewIndex() < 0);
    pn = 0; prv++; run(600); say("bez drukarek lista jak dawniej", same());
  }
  uiUpdate(42); save("u_aktualizacja.ppm"); uiUpdate(-1); uiRender(m); run(100);
  open(4); say("wykres pobiera historie", reqs >= 1 && reqDays == 7); save("w_7_laduje.ppm"); hst = HS_IDLE; hrev++; run(60); save("w_7.ppm");
  tap(120, 150); hst = HS_IDLE; hrev++; run(60); say("dotkniecie: 30 dni", reqDays == 30); save("w_30.ppm"); tap(120, 150); hst = HS_FAILED; hrev++; run(60); say("dotkniecie: 24 h", reqDays == 1); save("w_1.ppm");
  uint32_t r0 = reqs; back(); say("gest na wykresie nie przelacza okresu", reqs == r0 && viewIndex() < 0);
  open(7); q = tap(60, 210); say("offline nic nie wysyla", q.used == -1); run(61000); say("powrot po minucie", viewIndex() < 0);
  cfg.touchAct = false; open(0); q = tap(45, 210); say("sterowanie wylaczone", q.used == -1); save("s_wylaczone.ppm"); back(); cfg.touchAct = true;
  for (int i = 0; i < 12; i++) cfg.ch[i].screen = 0;
  for (int k = 0; k < 4; k++) { for (int y = 60; y < 270; y += 7) run(10, true, y); run(300, true, 270); run(50); }
  q = tap(120, 70); say("bez ekranu: dotkniecie nic nie robi", q.used == -1 && viewIndex() < 0); q = tap(120, 70, 1100); say("bez ekranu: przytrzymanie steruje", q.used == 0 && q.op == OP_HOLD);
  cfg.chCount = 9;
  suplaStatus.link = SL_ERROR; m.linkColor = C_RED; m.linkText = "brak połączenia"; uiRender(m); run(6000); save("7_rozlaczony.ppm");
  m.showStatus = true; m.rows[2] = {"SERWER SUPLA", "nie można połączyć z svr5.supla.org:2016", C_RED}; uiRender(m); save("9_utrata.ppm"); m.showStatus = false; suplaStatus.link = SL_OK; cfg.chCount = 0; m.linkColor = C_GREEN; m.linkText = "SUPLA"; m.empty = "Wybierz kanały na stronie http://192.168.1.57"; uiRender(m); run(100); save("8_brak_kanalow.ppm");
  return 0;
}
