// Test na komputerze: stan i akcje kanalow, dopasowanie komend glosowych, dotyk i przygaszanie.
#include <algorithm>
#include <vector>
#include "openwarn.h"
#include "alarm_book.h"
#include "voice_alarm.h"
#include "weather_parse.h"
#include "printer_parse.h"
#include "printer_alerts.h"
#include "printer_check.h"
#include "weather_say.h"
#include "greeting.h"
#include "place_find.h"
#include "cities.h"
#include "signals.h"
#include <Arduino.h>
#include "config.h"
#include "channels.h"
#include "voice_match.h"
#include "touchlist.h"
#include "announce.h"
#include "http_body.h"
#include "tts_name.h"
#include "histring.h"
#include "cloud_parse.h"
#include "fw_check.h"
#include <string>
int fakeStep = 0;
uint32_t fakeMs = 0;
int fakeBacklight = 0;
Config cfg;
static int bad = 0, total = 0;
#define CHECK(x) do { total++; if (!(x)) { bad++; printf("BLAD linia %d: %s\n", __LINE__, #x); } } while (0)

static SuplaChannel ch(int func, bool sensor = false, int s0 = 0, int s1 = 0, int v0 = 0, bool online = true) {
  SuplaChannel c; memset(&c, 0, sizeof(c));
  c.func = func; c.online = online; c.hasSensor = sensor; c.sub0 = s0; c.sub1 = s1; c.value[0] = v0;
  return c;
}
static int act(const SuplaChannel &c, ChanOp op, bool inv = false) { const char *w; return chanAction(c, inv, op, w); }
static bool st(const SuplaChannel &c, const char *want, bool inv = false) {
  char b[40]; ChanColor col; chanStateText(c, inv, b, sizeof(b), col);
  if (strcmp(b, want)) printf("  jest '%s', mialo byc '%s'\n", b, want);
  return strcmp(b, want) == 0;
}
static void phrase(int i, uint32_t id, const char *a, const char *b) { cfg.ch[i].id = id; cfg.ch[i].phraseA = a; cfg.ch[i].phraseB = b; }
static bool says(const char *t, VoiceResult r, ChanOp op = OP_HOLD, int used = 0) {
  VoiceMatch m = voiceMatch(t);
  bool ok = m.result == r && (r != VM_OK || (m.op == op && (op == OP_BOTH || m.used == used)));
  if (!ok) printf("  '%s' -> wynik %d op %d kanal %d\n", t, m.result, m.op, m.used);
  return ok;
}

static bool sayIs(int f, const char *name, ChanEvent a, ChanEvent b, const char *want) {
  char t[136]; announceText(f, name, a, b, t, sizeof(t));
  if (strcmp(t, want)) printf("  jest '%s', mialo byc '%s'\n", t, want);
  return !strcmp(t, want);
}
static bool http(const std::string &in, int step, int status, const char *body, bool complete) {
  HttpBody h; std::string got; bool ok = true;
  auto sink = [](const uint8_t *d, int n, void *c) { ((std::string *)c)->append((const char *)d, n); return true; };
  for (size_t i = 0; ok && i < in.size(); i += step) ok = h.feed((const uint8_t *)in.data() + i, (int)std::min((size_t)step, in.size() - i), sink, &got);
  return ok && h.status == status && got == body && h.endOk() == complete;
}

int main() {
  // brama: glos tylko z jednoznacznego stanu, przytrzymanie zawsze wysyla impuls
  SuplaChannel closed = ch(20, true, 1), open = ch(20, true, 0), part = ch(20, true, 0, 1), nosens = ch(20), off = ch(20, true, 1, 0, 0, false);
  CHECK(act(closed, OP_A) == 90 && act(closed, OP_B) == 0);
  CHECK(act(open, OP_A) == 0 && act(open, OP_B) == 90);
  CHECK(act(part, OP_A) == 0 && act(part, OP_B) == 0 && act(part, OP_HOLD) == 90);
  CHECK(act(nosens, OP_A) == 0 && act(nosens, OP_B) == 0 && act(nosens, OP_HOLD) == 90);
  CHECK(act(off, OP_A) == 0 && act(off, OP_HOLD) == 0);
  CHECK(act(closed, OP_B, true) == 90 && act(closed, OP_A, true) == 0);
  // furtka, swiatlo, roleta, zawor, czujnik
  CHECK(act(ch(10), OP_A) == 10 && act(ch(10), OP_B) == 10 && act(ch(10), OP_HOLD) == 10);
  CHECK(act(ch(140), OP_A) == 60 && act(ch(140), OP_B) == 70);
  CHECK(act(ch(140), OP_HOLD) == 60 && act(ch(140, false, 0, 0, 1), OP_HOLD) == 70);
  CHECK(act(ch(110), OP_A) == 40 && act(ch(110), OP_B) == 30 && act(ch(110), OP_HOLD) == 160);
  CHECK(act(ch(500), OP_A) == 10 && act(ch(500), OP_B) == 20);
  CHECK(act(ch(40), OP_A) == 0 && act(ch(40), OP_HOLD) == 0);
  // opisy stanu
  CHECK(st(closed, "Zamknięta") && st(open, "Otwarta") && st(part, "Częściowo otwarta") && st(nosens, "") && st(off, "Offline"));
  CHECK(st(closed, "Otwarta", true));
  CHECK(st(ch(180, false, 0, 0, 65), "Włączone 65%") && st(ch(110, false, 0, 0, 40), "Zamknięte 40%") && st(ch(110, false, 0, 0, 255), "Pozycja nieznana"));
  SuplaChannel t = ch(40); double d = -2.5; memcpy(t.value, &d, 8); CHECK(st(t, "-2,5 °C"));
  d = -275; memcpy(t.value, &d, 8); CHECK(st(t, ""));
  SuplaChannel ht = ch(45); int32_t v[2] = {21540, 48000}; memcpy(ht.value, v, 8); CHECK(st(ht, "21,5 °C  48%"));

  // glos
  cfg.voiceWake = "OK Supla";
  cfg.chCount = 5;
  phrase(0, 1, "otwórz bramę", "zamknij bramę");
  phrase(1, 2, "otwórz bramę garażową", "zamknij bramę garażową");
  phrase(2, 3, "otwórz furtkę", "");
  phrase(3, 4, "zapal światło", "zgaś światło");
  phrase(4, 5, "włącz pompę", "wyłącz pompę");
  cfg.bothFirst = 1; cfg.bothSecond = 2; cfg.bothPhrase = "otwórz bramy";
  CHECK(says("OK Supla, otwórz bramę.", VM_OK, OP_A, 0));
  CHECK(says("Okej Supla zamknij bramę", VM_OK, OP_B, 0));
  CHECK(says("OK Supla, otwórz bramę garażową", VM_OK, OP_A, 1));
  CHECK(says("OK Supla otwórz bramy", VM_OK, OP_BOTH));
  CHECK(says("OK, Supla, otwórz furtkę!", VM_OK, OP_A, 2));
  CHECK(says("Ok Supla zapal światło", VM_OK, OP_A, 3));
  CHECK(says("Ok Supla zgaś światło", VM_OK, OP_B, 3));
  CHECK(says("OK Supla włącz pompę", VM_OK, OP_A, 4));
  CHECK(says("OK Supla wyłącz pompę", VM_OK, OP_B, 4));
  CHECK(says("otwórz bramę", VM_NONE) && !voiceMatch("otwórz bramę").wake);
  CHECK(says("OK Supla, jaka dziś pogoda", VM_NONE));
  cfg.ch[4].phraseB = "";
  CHECK(says("OK Supla wyłącz pompę", VM_NONE));   // sama "wlacz" nie moze zareagowac na "wylacz"
  phrase(4, 5, "zapal światło", "");
  CHECK(says("OK Supla zapal światło", VM_AMBIGUOUS));
  CHECK((int)voicePrompt(60).length() <= 60);

  // dotyk
  TouchList l; l.top = 38; l.height = 246; l.pitch = 66; l.gap = 6; l.count = 9;
  uint32_t now = 1000; int fired = -1, n = 0;
  auto step = [&](bool dn, int y, int ms) { for (int i = 0; i < ms; i += 10) { now += 10; int r = l.update(dn, y, now); if (r >= 0) { fired = r; n++; } } };
  step(false, 0, 50); step(true, 60, 900); CHECK(n == 0);
  step(true, 60, 2000); CHECK(n == 1 && fired == 0);        // jedna akcja mimo dalszego trzymania
  step(false, 0, 100); step(true, 130, 300); step(false, 0, 100); CHECK(n == 1);   // krotkie dotkniecie nic nie robi
  for (int y = 250; y > 50; y -= 5) step(true, y, 10);
  step(true, 50, 1500); CHECK(n == 1 && l.scroll() > 150);  // przewijanie nie uruchamia akcji
  step(false, 0, 2000); CHECK(l.scroll() <= l.maxScroll());
  l.count = 2; l.layoutChanged(); CHECK(l.scroll() == 0);
  step(true, 60, 200); l.update(false, 0, now += 10); CHECK(l.tapped == 0); l.update(false, 0, now += 10); CHECK(l.tapped == -1);
  step(true, 60, 200); step(true, 90, 50); l.update(false, 0, now += 10); CHECK(l.tapped == -1); step(false, 0, 2000);
  step(true, 38 + 63, 1500); step(false, 0, 50); CHECK(n == 1);   // odstep miedzy kartami
  step(true, 275, 1500); step(false, 0, 50); CHECK(n == 1);       // pod lista

  // przygaszanie: pierwszy dotyk tylko rozjasnia
  Dimmer dm; dm.timeoutMs = 1000; dm.wake(0);
  CHECK(!dm.touch(false, 900) && !dm.dimmed()); dm.touch(false, 1000); CHECK(dm.dimmed());
  CHECK(!dm.touch(true, 1100) && !dm.dimmed()); CHECK(!dm.touch(true, 2500)); dm.touch(false, 2510); CHECK(dm.touch(true, 2600));
  dm.timeoutMs = 0; dm.touch(false, 999999); CHECK(!dm.dimmed());

  // tresc komunikatow mowionych
  CHECK(sayIs(20, "Brama wjazdowa", CE_OFF, CE_ON, "Brama wjazdowa została otwarta."));
  CHECK(sayIs(140, "Oświetlenie podjazdu", CE_OFF, CE_ON, "Oświetlenie podjazdu zostało zapalone."));
  CHECK(sayIs(140, "Światła w salonie", CE_ON, CE_OFF, "Światła w salonie zostały zgaszone."));
  CHECK(sayIs(130, "Główny wyłącznik", CE_OFF, CE_ON, "Główny wyłącznik został włączony."));
  CHECK(sayIs(30, "Garaż", CE_ON, CE_OFF, "Garaż został zamknięty."));
  CHECK(sayIs(90, "Drzwi wejściowe", CE_OFF, CE_ON, "Drzwi wejściowe zostały otwarte."));
  CHECK(sayIs(110, "Rolety", CE_PARTIAL, CE_OFF, "Rolety zostały zamknięte."));
  CHECK(sayIs(110, "Rolety", CE_OFF, CE_PARTIAL, "") && sayIs(20, "Brama", CE_OFF, CE_PARTIAL, "Brama otwiera się."));
  CHECK(sayIs(20, "BRAMA", CE_ON, CE_PARTIAL, "BRAMA zamyka się."));
  CHECK(chanEvent(nosens, false) == CE_NONE && chanEvent(off, false) == CE_NONE && chanEvent(closed, false) == CE_OFF && chanEvent(closed, true) == CE_ON);
  CHECK(chanEvent(ch(140, false, 0, 0, 1), false) == CE_ON && chanEvent(ch(40), false) == CE_NONE && !chanSpeaks(40) && chanSpeaks(60));

  // ekran rolety i termometry
  const char *y;
  CHECK(chanAction(ch(110), false, OP_SET, y) == 51 && chanAction(ch(110), false, OP_STOP, y) == 100);
  CHECK(chanAction(ch(20, true, 1), false, OP_SET, y) == 0 && chanAction(ch(110, false, 0, 0, 0, false), false, OP_SET, y) == 0);
  float tf = 0;
  d = -2.5; memcpy(t.value, &d, 8); CHECK(chanTemperature(t, tf) && tf == -2.5f);
  d = -275; memcpy(t.value, &d, 8); CHECK(!chanTemperature(t, tf) && !chanTemperature(ch(110), tf));

  // osobne ekrany: sciemniacz, termostat
  CHECK(chanAction(ch(180), false, OP_SET, y) == 80 && chanAction(ch(140), false, OP_SET, y) == 0 && chanLevel(ch(180, false, 0, 0, 65)) == 65 && chanLevel(ch(140)) == -1);
  auto hvac = [](int func, int mode, int h, int c, int flags) {
    SuplaChannel s = ch(func, false, 0, 0, 1); s.value[1] = mode;
    int16_t v[3] = {(int16_t)h, (int16_t)c, (int16_t)flags}; memcpy(s.value + 2, v, 6); return s; };
  SuplaChannel hv = hvac(420, 2, 2150, 0, 1 | 4);
  Setpoint sp = chanSetpoint(hv);
  CHECK(sp.ok && !sp.cool && !sp.dual && sp.lo == 215 && chanHvacMode(hv) == HM_MANUAL && st(hv, "Grzeje"));
  CHECK(chanAction(hv, false, OP_TEMP, y) == 230 && chanAction(hv, false, OP_MANUAL, y) == 232 && chanAction(hv, false, OP_PROGRAM, y) == 231 && chanAction(hv, false, OP_B, y) == 70);
  sp = chanSetpoint(hvac(420, 3, 0, 2400, 2 | 8 | 16 | 1024)); CHECK(sp.ok && sp.cool && sp.lo == 240 && chanHvacMode(hvac(420, 3, 0, 2400, 2 | 16)) == HM_PROGRAM);
  sp = chanSetpoint(hvac(422, 4, 2000, 2500, 3)); CHECK(sp.dual && sp.lo == 200 && sp.hi == 250);
  sp = chanSetpoint(hvac(420, 1, 0, 0, 0)); CHECK(!sp.ok && chanHvacMode(hvac(420, 1, 0, 0, 0)) == HM_OFF);
  CHECK(chanScreenDefault(110) && chanScreenDefault(420) && chanScreenDefault(40) && !chanScreenDefault(20) && !chanScreenDefault(140));

  // historia temperatury
  static HistRing<336> hr; hr.clear();
  CHECK(hr.at(1000) == HIST_NONE);
  for (int i = 0; i < 400; i++) hr.put(100000 + i, (int16_t)i);
  CHECK(hr.at(100399) == 399 && hr.at(100399 - 335) == 64 && hr.at(100399 - 336) == HIST_NONE && hr.at(100400) == HIST_NONE);
  hr.put(100410, 7);
  CHECK(hr.at(100410) == 7 && hr.at(100405) == HIST_NONE && hr.at(100399) == 399);
  hr.put(101000, 8);
  CHECK(hr.at(101000) == 8 && hr.at(100410) == HIST_NONE && hr.at(100999) == HIST_NONE);
  hr.put(100990, 5); CHECK(hr.at(100990) == 5 && hr.at(101000) == 8);

  // historia z chmury: adres z tokenu
  char host[80]; uint16_t port = 0;
  CHECK(cloudHostFromToken("QWErty123.aHR0cHM6Ly9zdnI1LnN1cGxhLm9yZw==", host, sizeof(host), port) && !strcmp(host, "svr5.supla.org") && port == 443);
  CHECK(cloudHostFromToken("x.aHR0cHM6Ly9teS5ob21lOjg0NDMvYQ==", host, sizeof(host), port) && !strcmp(host, "my.home") && port == 8443);
  CHECK(!cloudHostFromToken("beztokenu", host, sizeof(host), port) && !cloudHostFromToken("x.aHR0cDovL2EuYg==", host, sizeof(host), port) && !cloudHostFromToken("x.%%%", host, sizeof(host), port));
  // odpowiedz chunked w kawalkach roznej wielkosci: liczby, teksty, brak pomiaru, dodatkowe pola
  std::string js = "[{\"date_timestamp\":1700000400,\"temperature\":21.5},{\"date_timestamp\":\"1700001000\",\"temperature\":\"-3.2500\",\"humidity\":\"40\"},"
                   "{\"date_timestamp\":1700001600,\"temperature\":null},{\"date_timestamp\":1700002200,\"temperature\":-273}]", ck;
  for (size_t i = 0; i < js.size(); i += 37) { char hx[8]; std::string part = js.substr(i, 37); snprintf(hx, 8, "%x\r\n", (int)part.size()); ck += hx + part + "\r\n"; }
  ck = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" + ck + "0\r\n\r\n";
  struct Got { CloudRows rows; std::string out; } ;
  for (int k : {1, 5, 64, 512}) {
    Got got; HttpBody hb;
    auto sink = [](const uint8_t *d, int n, void *c) { Got *g = (Got *)c; g->rows.feed((const char *)d, n, [](uint32_t t, float v, void *c) { char b[40]; snprintf(b, 40, "%u=%.2f;", t, v); ((Got *)c)->out += b; }, g); return true; };
    for (size_t i = 0; i < ck.size(); i += k) hb.feed((const uint8_t *)ck.data() + i, (int)std::min((size_t)k, ck.size() - i), sink, &got);
    CHECK(hb.done() && got.rows.rows == 4 && got.rows.lastTime == 1700002200 && got.out == "1700000400=21.50;1700001000=-3.25;");
  }
  // srednie, laczenie z wlasnym zapisem i kolumny wykresu
  static HistFile own, cl; own.clear(); cl.clear();
  uint32_t T = 1700000000 / 1800 * 1800;
  HistAvg<1440> ac; HistAvg<144> af;
  for (int i = 0; i < 1008; i++) { uint32_t tt = T - 7 * 86400 + i * 600 + 5; int v = i % 3 * 10 - 10; ac.add(cl.coarse, tt / 1800, v); af.add(cl.fine, tt / 600, v); }
  ac.flush(cl.coarse); af.flush(cl.fine);
  CHECK(cl.coarse.at(T / 1800 - 1) == 0 && cl.fine.at(T / 600 - 1) == 10 && cl.fine.at(T / 600 - 3) == -10 && cl.coarse.at(T / 1800 - 336) == 0);
  own.coarse.put(T / 1800 - 5, 99); own.coarse.put(T / 1800, 55);
  histMerge(own.coarse, cl.coarse); histMerge(own.fine, cl.fine);
  CHECK(own.coarse.at(T / 1800 - 5) == 0 && own.coarse.at(T / 1800) == 55 && own.coarse.at(T / 1800 - 300) == 0);
  int16_t lo[192], hi[192]; auto filled = [&] { int c = 0; for (int i = 0; i < 192; i++) c += hi[i] >= lo[i]; return c; };
  histColumns(own, T + 900, 7, lo, hi, 192); CHECK(filled() >= 190 && lo[191] == 55 && lo[50] == 0);
  histColumns(own, T + 900, 1, lo, hi, 192); CHECK(filled() > 130 && filled() < 150 && *std::max_element(hi + 186, hi + 191) == 10);
  histColumns(own, T + 900, 30, lo, hi, 192); CHECK(filled() > 42 && filled() < 48 && hi[100] < lo[100]);
  histColumns(own, T + 40 * 86400, 7, lo, hi, 192); CHECK(filled() == 0);

  // plik aktualizacji: program, obraz fabryczny, obcy uklad, obcy program, plik uciety, przypadkowy
  auto app = [](int chip, const char *mark) { std::string a(150000, 'x'); a[0] = (char)0xE9; a[12] = (char)chip; a[13] = 0; memcpy(&a[32], "\x32\x54\xCD\xAB", 4);
    if (mark) { memcpy(&a[70000], "SUPLAWATCH-FW:", 15); memcpy(&a[90001], mark, strlen(mark) + 1); } return a; };
  auto run = [](const std::string &f, int k, std::string &o, std::string &ver) { FwStream s; o.clear(); FwStream::Err e = FwStream::OK;
    for (size_t i = 0; i < f.size() && e == FwStream::OK; i += k) e = s.feed((const uint8_t *)f.data() + i, (int)std::min((size_t)k, f.size() - i), [](const uint8_t *d, int n, void *c) { ((std::string *)c)->append((const char *)d, n); return true; }, &o);
    ver = s.version; return e == FwStream::OK ? s.finish() : e; };
  std::string good = app(13, "SUPLAWATCH-FW:1.1.0"), boot(0x10000, (char)0xFF), o, ver;
  boot[0] = (char)0xE9; boot[12] = 13; boot[13] = 0;
  for (int k : {1, 35, 36, 37, 1436, 65536}) {
    CHECK(run(good, k, o, ver) == FwStream::OK && o == good && ver == "1.1.0");
    CHECK(run(boot + good, k, o, ver) == FwStream::OK && o == good && ver == "1.1.0");
  }
  CHECK(run(app(9, "SUPLAWATCH-FW:1.1.0"), 1436, o, ver) == FwStream::WRONG_CHIP && o.empty());
  CHECK(run(app(13, nullptr), 1436, o, ver) == FwStream::NOT_OURS && run("PK abc" + std::string(5000, 'z'), 1436, o, ver) == FwStream::NOT_IMAGE && o.empty());
  CHECK(run(boot, 1436, o, ver) == FwStream::INCOMPLETE && run(good.substr(0, 60000), 1436, o, ver) == FwStream::INCOMPLETE && run(boot + boot, 1436, o, ver) == FwStream::NO_APP && o.empty());

  // nazwy plikow z nagraniami
  char fn[80];
  ttsSdName(0x1122334455667788ULL, "Oświetlenie podjazdu zostało zapalone.", fn, sizeof(fn));
  CHECK(!strcmp(fn, "/tts/Oswietlenie_podjazdu_zostalo_zapalone_55667788.mp3"));
  ttsSdName(1, "../a/b: \"x\" żółć – 😀 bardzo długa nazwa kanału, która się nie mieści w limicie", fn, sizeof(fn));
  CHECK(strlen(fn) < 70 && !strstr(fn, "..") && !strstr(fn + 5, "/") && !strstr(fn, "\""));
  CHECK(ttsHash("az", "Zofia", "a") != ttsHash("az", "Marek", "a") && ttsHash("az", "Zofia", "a") != ttsHash("el", "Zofia", "a"));

  // odbior HTTP w kawalkach dowolnej wielkosci
  for (int k : {1, 3, 7, 1000}) {
    CHECK(http("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nabcde", k, 200, "abcde", true));
    CHECK(http("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n0a;x=1\r\n0123456789\r\n0\r\n\r\n", k, 200, "abc0123456789", true));
    CHECK(http("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nab", k, 200, "ab", false));
    CHECK(http("HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\nabc", k, 200, "abc", false));
    CHECK(http("HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\n\r\n", k, 401, "", true));
  }
  {  // poczatek dotkniecia ze starymi wspolrzednymi
    TouchStart t;
    CHECK(!t.feed(true, 120, 250)); CHECK(!t.feed(true, 118, 74)); CHECK(t.feed(true, 119, 76)); CHECK(t.y == 76);
    CHECK(t.feed(true, 119, 130)); CHECK(!t.feed(false, 0, 0)); CHECK(!t.feed(true, 119, 130)); CHECK(t.feed(true, 119, 131));
  }
  {  // ostrzezenie o otwarciu, limit 10 min
    OpenWarn w;
    auto all = [&](ChanEvent a, ChanEvent b, uint32_t t) { w.feed(0, 2, 101, true, a, t); w.feed(1, 2, 102, false, b, t); };
    all(CE_OFF, CE_ON, 5); all(CE_ON, CE_ON, 100); CHECK(!w.active(0, 699, 10)); CHECK(w.active(0, 700, 10) && w.minutes(0, 700) == 10);
    CHECK(!w.active(1, 9000, 10));                                     // ostrzeganie wylaczone przy kanale
    all(CE_PARTIAL, CE_ON, 710); CHECK(w.active(0, 710, 10));          // czesciowo = nadal otwarte, bez liczenia od nowa
    all(CE_NONE, CE_NONE, 720); CHECK(!w.active(0, 720, 10));          // brak polaczenia: cisza
    all(CE_ON, CE_ON, 730); CHECK(w.active(0, 730, 10));
    w.feed(0, 2, 102, true, CE_ON, 740); w.feed(1, 2, 101, true, CE_ON, 740);   // zamiana kolejnosci na stronie
    CHECK(w.active(0, 740, 10) && w.active(1, 740, 10) && w.minutes(1, 740) == 10 && w.minutes(0, 740) == 12);
    w.mute(740, 10); CHECK(!w.active(0, 5000, 10) && !w.active(1, 5000, 10));
    w.feed(1, 2, 101, true, CE_NONE, 5001); w.feed(1, 2, 101, true, CE_ON, 5002); CHECK(!w.active(1, 5002, 10));   // wyciszenie przetrwa zanik lacznosci
    w.feed(1, 2, 101, true, CE_OFF, 5003); w.feed(1, 2, 101, true, CE_ON, 5010); CHECK(!w.active(1, 5609, 10) && w.active(1, 5610, 10));
    CHECK(!w.active(5, 5610, 10));
    CHECK(inQuiet(1320, 1320, 360) && inQuiet(0, 1320, 360) && !inQuiet(360, 1320, 360) && !inQuiet(720, 1320, 360) && inQuiet(800, 780, 840) && !inQuiet(840, 780, 840) && !inQuiet(5, 5, 5));
    CHECK(chanWarns(20) && chanWarns(30) && chanWarns(10) && chanWarns(90) && chanWarns(60) && !chanWarns(110) && !chanWarns(130) && !chanWarns(40) && !chanWarns(140));
    char t[136];
    auto still = [&](const char *n, const char *e) { announceStillOpen(n, t, sizeof(t)); return !strcmp(t, e); };
    CHECK(still("Brama wjazdowa", "Brama wjazdowa jest nadal otwarta.") && still("Drzwi balkonowe", "Drzwi balkonowe są nadal otwarte.") && still("Okno w kuchni", "Okno w kuchni jest nadal otwarte.") && still("Garaż", "Garaż jest nadal otwarty."));
    // sygnaly: dlugosc, bez przesterowania, koniec w ciszy; zapisuje tez pliki do posluchania
    static const int len[] = {54400, 69120, 80000};
    for (int k = 0; k < SIG_COUNT; k++) {
      SignalGen g; g.begin(k);
      std::vector<int16_t> all; int16_t b[128]; int n, peak = 0, jump = 0;
      while ((n = g.fill(b, 128)) > 0 && all.size() < 200000) all.insert(all.end(), b, b + n);
      for (size_t i = 0; i < all.size(); i++) { peak = std::max(peak, abs((int)all[i])); if (i) jump = std::max(jump, abs(all[i] - all[i - 1])); }
      printf("sygnal %d: %zu probek, szczyt %d, najwiekszy skok %d\n", k, all.size(), peak, jump);
      CHECK((int)all.size() == len[k] && peak > 12000 && peak < 30000 && abs(all.front()) < 300 && abs(all.back()) < 300);
      char fn[32]; snprintf(fn, sizeof(fn), "/tmp/sygnal_%d.raw", k);
      if (FILE *f = fopen(fn, "wb")) { fwrite(all.data(), 2, all.size(), f); fclose(f); }
    }
  }
  {  // budziki i przypomnienia, czas polski
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
    auto at = [](int y, int mo, int d, int h, int mi) { return alarmTime(y, mo - 1, d, h * 60 + mi); };
    time_t sat = at(2026, 12, 26, 11, 30);                                             // sobota
    CHECK(alarmNext(420, 31, 0, sat) == at(2026, 12, 28, 7, 0));                       // pn-pt: w poniedzialek
    CHECK(alarmNext(420, 32, 0, sat) == at(2027, 1, 2, 7, 0) && alarmNext(700, 32, 0, sat) == at(2026, 12, 26, 11, 40));   // tylko soboty, przez Nowy Rok
    CHECK(alarmNext(420, 127, 0, at(2027, 3, 27, 12, 0)) == at(2027, 3, 28, 7, 0) && at(2027, 3, 28, 7, 0) - at(2027, 3, 27, 7, 0) == 23 * 3600);   // zmiana czasu
    CHECK(alarmPickDate(700, sat) == 20261226 && alarmPickDate(420, sat) == 20261227 && alarmPickDate(0, at(2026, 12, 31, 23, 0)) == 20270101);
    AlarmBook b;
    auto mk = [](bool rem, int min, int days, uint32_t date, const char *t) { Alarm a = {}; a.on = true; a.reminder = rem; a.minute = min; a.days = days; a.date = date; strcpy(a.text, t); return a; };
    b.set(-1, mk(false, 420, 31, 0, "Praca"), sat); b.set(-1, mk(true, 700, 0, 20261226, "Piekarnik | drzwi"), sat); b.set(-1, mk(false, 700, 0, 20261226, ""), sat);
    b.tick(sat + 599); CHECK(b.ringing() < 0); b.tick(sat + 600); CHECK(b.ringing() == 1 && b.a[2].due);
    b.snoozeFor(1, sat + 610, 10); CHECK(b.ringing() == 2); b.stop(2); CHECK(b.ringing() < 0 && b.n == 3 && !b.a[2].on);    // jednorazowy budzik zostaje wylaczony
    b.tick(sat + 1209); CHECK(b.ringing() < 0); b.tick(sat + 1210); CHECK(b.ringing() == 1);
    b.stop(1); CHECK(b.n == 2 && !strcmp(b.a[0].text, "Praca") && b.ringing() < 0 && b.dirty);                              // przypomnienie znika
    b.toggle(1, sat + 2000); CHECK(b.a[1].on && b.a[1].date == 20261227 && b.a[1].next == at(2026, 12, 27, 11, 40));         // wlaczony po terminie: jutro
    time_t mon = at(2026, 12, 28, 7, 0); b.toggle(1, sat); b.tick(mon); CHECK(b.ringing() == 0 && b.a[0].next == at(2026, 12, 29, 7, 0)); b.tick(mon + 5); b.stop(0); b.tick(mon + 20); CHECK(b.ringing() < 0 && b.a[0].on);
    b.tick(at(2026, 12, 29, 7, 30)); CHECK(b.ringing() < 0 && b.a[0].next == at(2026, 12, 30, 7, 0));                        // pol godziny po czasie: juz nie dzwoni
    b.set(-1, mk(true, 480, 0, 20261230, "Leki"), mon); b.a[b.n - 1].text[0] = 'L';
    char s[1200]; b.encode(s, sizeof(s)); AlarmBook c; c.decode(s); CHECK(c.n == 3 && c.a[0].days == 31 && !strcmp(c.a[2].text, "Leki") && c.a[2].reminder && c.a[2].date == 20261230 && !c.a[1].on);
    c.tick(at(2026, 12, 30, 12, 0)); CHECK(c.ringing() == 2); c.decode(s); c.tick(at(2027, 1, 2, 12, 0)); CHECK(c.ringing() < 0 && !c.a[2].on);   // panel byl wylaczony: przypomnienie do doby po czasie
    c.decode("1|1|700|0|20261226|Piekarnik | drzwi\nsmieci\n1|0|9999|0|0|x\n1|0|60|127|0|"); CHECK(c.n == 2 && !strcmp(c.a[0].text, "Piekarnik | drzwi") && c.a[1].text[0] == 0);
    c.decode(""); CHECK(c.n == 0 && c.ringing() < 0);
    for (int i = 0; i < 12; i++) c.set(-1, mk(false, i, 127, 0, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), sat); CHECK(c.n == 10 && c.encode(s, sizeof(s)) < 1150);
    char d[40]; auto days = [&](int m) { Alarm a = mk(false, 0, m, 20270105, ""); alarmDays(a, d, sizeof(d)); return std::string(d); };
    CHECK(days(127) == "codziennie" && days(31) == "pn-pt" && days(96) == "so-nd" && days(5) == "pn, śr" && days(0) == "5.01");
  }
  {  // budzik i przypomnienia glosem; sobota 26.12.2026, 11:30
    time_t now = alarmTime(2026, 11, 26, 690);
    auto v = [&](const char *t, bool rem, const char *when, const char *text, time_t at = 0) {
      VoiceAlarm r = voiceAlarmParse(t, at ? at : now);
      char w[140]; alarmWhen(r.a, at ? at : now, w, sizeof(w));
      bool ok = r.cmd == VA_SET && r.a.reminder == rem && !strcmp(w, when) && !strcmp(r.a.text, text);
      if (!ok) printf("GLOS \"%s\": %d %d \"%s\" \"%s\"\n", t, r.cmd, r.a.reminder, w, r.a.text);
      return ok;
    };
    CHECK(v("OK Supla, obudź mnie jutro o siódmej.", false, "jutro o 7:00", ""));
    CHECK(v("Okej Supla obudź mnie o 7:30", false, "jutro o 7:30", ""));
    CHECK(v("OK Supla, obudź mnie o 7.30.", false, "jutro o 7:30", ""));
    CHECK(v("OK Supla ustaw budzik na szóstą czterdzieści pięć", false, "jutro o 6:45", ""));
    CHECK(v("OK Supla ustaw budzik na 6 rano w poniedziałek", false, "w poniedziałek o 6:00", ""));
    CHECK(v("OK Supla, ustaw budzik na 6:15 od poniedziałku do piątku do pracy", false, "od poniedziałku do piątku o 6:15", "Do pracy"));
    CHECK(v("OK Supla budzik codziennie o ósmej", false, "codziennie o 8:00", ""));
    CHECK(v("OK Supla obudź mnie w dni robocze o wpół do siódmej", false, "od poniedziałku do piątku o 6:30", ""));
    CHECK(v("OK Supla obudź mnie w weekendy o dziewiątej", false, "w weekendy o 9:00", ""));
    CHECK(v("OK Supla obudź mnie za pół godziny", false, "dzisiaj o 12:00", ""));
    CHECK(v("OK Supla obudź mnie w każdy wtorek i czwartek o 5", false, "we wtorki, czwartki o 5:00", ""));
    CHECK(v("OK Supla obudź mnie o piątej w piątek", false, "w piątek o 5:00", ""));
    CHECK(v("OK Supla obudź mnie w czwartek o czwartej", false, "w czwartek o 4:00", ""));
    CHECK(v("OK Supla obudź mnie za kwadrans ósma", false, "jutro o 7:45", ""));
    CHECK(v("OK Supla obudź mnie dzisiaj o dwudziestej pierwszej trzydzieści", false, "dzisiaj o 21:30", ""));
    CHECK(v("OK Supla budzik siódma zero pięć", false, "jutro o 7:05", ""));
    CHECK(v("OK Supla, przypomnij mi za 20 minut o piekarniku.", true, "dzisiaj o 11:50", "O piekarniku"));
    CHECK(v("OK Supla przypomnij za dwadzieścia minut wyłącz piekarnik", true, "dzisiaj o 11:50", "Wyłącz piekarnik"));
    CHECK(v("OK Supla przypomnij mi o wyłączeniu piekarnika za pół godziny", true, "dzisiaj o 12:00", "O wyłączeniu piekarnika"));
    CHECK(v("OK Supla, przypomnij mi o 15:30, żeby odebrać dzieci", true, "dzisiaj o 15:30", "Odebrać dzieci"));
    CHECK(v("OK Supla przypomnij o trzeciej o lekach", true, "dzisiaj o 15:00", "O lekach"));
    CHECK(v("OK Supla przypomnij o lekach o ósmej wieczorem", true, "dzisiaj o 20:00", "O lekach"));
    CHECK(v("OK Supla przypomnij jutro o dziesiątej zadzwonić do mamy", true, "jutro o 10:00", "Zadzwonić do mamy"));
    CHECK(v("OK Supla przypomnij jutro o trzeciej o wizycie", true, "jutro o 15:00", "O wizycie"));
    CHECK(v("OK Supla przypomnij kup 2 chleby o 17", true, "dzisiaj o 17:00", "Kup 2 chleby"));
    CHECK(v("OK Supla przypomnij o 2 chlebach o 17", true, "dzisiaj o 17:00", "O 2 chlebach"));
    CHECK(v("OK Supla przypomnij mi za godzinę i 20 minut o praniu", true, "dzisiaj o 12:50", "O praniu"));
    CHECK(v("OK Supla przypomnij za półtorej godziny śmieci", true, "dzisiaj o 13:00", "Śmieci"));
    CHECK(v("OK Supla przypomnij za dwie godziny zamknij bramę", true, "dzisiaj o 13:30", "Zamknij bramę"));
    CHECK(v("OK Supla przypomnij za dwa dni o 8 rano o urodzinach", true, "w poniedziałek o 8:00", "O urodzinach"));
    CHECK(v("OK Supla przypomnij mi za 10 minut", true, "dzisiaj o 11:40", "Minął ustawiony czas"));
    CHECK(v("OK Supla przypomnij w środy o 18 o śmieciach", true, "w środy o 18:00", "O śmieciach"));
    CHECK(v("OK Supla przypomnij mi w sobotę o dziewiątej o praniu", true, "2.01 o 9:00", "O praniu"));
    CHECK(v("OK Supla przypomnij w południe o obiedzie", true, "dzisiaj o 12:00", "O obiedzie"));
    CHECK(v("OK Supla przypomnij o północy o życzeniach", true, "jutro o 0:00", "O życzeniach"));
    CHECK(v("OK Supla przypomnij dziesięć po czwartej o herbacie", true, "dzisiaj o 16:10", "O herbacie"));
    CHECK(v("OK Supla przypomnij o siódmej o meczu", true, "dzisiaj o 19:00", "O meczu"));
    CHECK(v("OK Supla obudź mnie o siódmej", false, "dzisiaj o 7:00", "", alarmTime(2026, 11, 26, 60)));
    CHECK(v("OK Supla przypomnij za 5 minut o herbacie", true, "jutro o 0:03", "O herbacie", alarmTime(2026, 11, 26, 1438)));
    for (const char *z : {"OK Supla. ustaw buzik na 12.30", "OK Supla ustaw budzi na 12:30", "OK Supla, ustaw budzik na 1230.", "OK Supla ustaw alarm na 12:30", "OK Supla zbudź mnie o 12:30", "OK Supla pobudka o 12:30", "OK Supla nastaw budzig na dwunastą trzydzieści"})
      CHECK(v(z, false, "dzisiaj o 12:30", ""));
    CHECK(v("OK Supla przypomni za 5 minut o zupie", true, "dzisiaj o 11:35", "O zupie") && v("OK Supla pszypomnij za 5 minut o zupie", true, "dzisiaj o 11:35", "O zupie"));
    CHECK(v("OK Supla przypomnij za 120 minut o praniu", true, "dzisiaj o 13:30", "O praniu"));
    auto cmd = [&](const char *t) { return voiceAlarmParse(t, now); };
    for (const char *z : {"OK Supla włącz alarm", "OK Supla wyłącz alarm", "OK Supla otwórz budynek", "OK Supla włącz światło w budce", "OK Supla odsłoń rolety", "OK Supla wciśnij guzik", "OK Supla otwórz garaż"}) CHECK(cmd(z).cmd == VA_NONE);
    CHECK(cmd("OK Supla otwórz bramę").cmd == VA_NONE && cmd("").cmd == VA_NONE && cmd("OK Supla, włącz światło").cmd == VA_NONE);
    CHECK(cmd("OK Supla obudź mnie jutro rano").cmd == VA_NO_TIME && cmd("OK Supla przypomnij mi o praniu").cmd == VA_NO_TIME && cmd("OK Supla. obudź mnie. przypomnij mi").cmd == VA_NO_TIME);
    CHECK(cmd("OK Supla obudź mnie dzisiaj o siódmej").cmd == VA_PAST);
    { VoiceAlarm c1 = cmd("OK Supla wyłącz budzik"), c2 = cmd("OK Supla usuń budzik na siódmą trzydzieści"), c3 = cmd("OK Supla skasuj przypomnienie");
      CHECK(c1.cmd == VA_CANCEL && !c1.a.reminder && c1.a.minute == 1440 && c2.cmd == VA_CANCEL && c2.a.minute == 450 && c3.cmd == VA_CANCEL && c3.a.reminder); }
    CHECK(cmd("OK Supla przypomnij o ósmej wyłącz budzik").cmd == VA_SET);
    { std::string z = "przypomnij o 9 "; for (int i = 0; i < 40; i++) z += "żółć "; VoiceAlarm l = cmd(z.c_str()); int k = strlen(l.a.text); CHECK(l.cmd == VA_SET && k <= 71 && k > 60 && ((uint8_t)l.a.text[k - 1] & 0xC0) != 0xC0); }
  }
  {  // pogoda: prawdziwa odpowiedz Open-Meteo
    const char *j = "{\"latitude\":52.23,\"elevation\":113.0,\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\",\"temperature_2m\":\"°C\",\"weather_code\":\"wmo code\",\"is_day\":\"\"},\"current\":{\"time\":\"2026-12-26T10:30\",\"interval\":900,\"temperature_2m\":-4.6,\"weather_code\":3,\"is_day\":0},"
                    "\"daily_units\":{\"time\":\"iso8601\",\"temperature_2m_max\":\"°C\",\"temperature_2m_min\":\"°C\"},\"daily\":{\"time\":[\"2026-12-26\"],\"temperature_2m_max\":[5.2],\"temperature_2m_min\":[-0.6]}}";
    WeatherData w;
    CHECK(weatherParse(j, w) && w.temp10 == -46 && w.code == 3 && !w.day && w.range && w.lo == -1 && w.hi == 5);
    CHECK(!weatherParse("{\"error\":true,\"reason\":\"x\"}", w) && !weatherParse("", w) && !weatherParse("{\"current\":{\"temperature_2m\":null,\"weather_code\":3}}", w));
    CHECK(weatherParse("{\"current\":{\"temperature_2m\":1.0,\"weather_code\":95}}", w) && !w.range && w.day);
    { char t[12]; auto is = [&](int v, const char *e) { weatherTemp(t, sizeof(t), v); return !strcmp(t, e); };
      CHECK(is(55, "5,5") && is(50, "5,0") && is(-4, "-0,4") && is(0, "0,0") && is(-125, "-12,5") && is(301, "30,1")); }
    { // miejscowosc w pytaniu o pogode
      std::string rest; Place p;
      auto f = [&](const char *s, const char *name, int day, int wd = 0) { p = Place(); PlaceResult r = placeFind(voiceNormalize(s).c_str(), p, rest); int d = weatherQuestion(rest.c_str(), wd);
        bool ok = (!name ? r == PLACE_UNKNOWN : !*name ? r == PLACE_NONE : r == PLACE_OK && p.name == name) && d == day; if (!ok) printf("  %s -> %d %s %d\n", s, r, p.name.c_str(), d); return ok; };
      CHECK(f("OK Supla, jaka będzie jutro pogoda w Warszawie?", "Warszawa", 1) && p.lat == 5223 && p.lon == 2101);
      CHECK(f("OK Supla, jaka jest pogoda w Krakowie?", "Kraków", WQ_NOW) && f("OK Supla, jaka będzie w środę pogoda w Zakopanem", "Zakopane", 3) && f("OK Supla, jaka będzie pogoda w Gdańsku w sobotę", "Gdańsk", 6));
      CHECK(f("OK Supla, jaka będzie jutro pogoda w Środzie Wielkopolskiej", "Środa Wielkopolska", 1) && f("OK Supla, jaka będzie pogoda w środę", "", 3) && f("OK Supla, jaka będzie jutro pogoda na Helu", "Hel", 1));
      CHECK(f("OK Supla, jaka jest pogoda w Gorzowie", "Gorzów Wielkopolski", WQ_NOW) && f("OK Supla, jaka jest pogoda w Bielsku", "Bielsko-Biała", WQ_NOW) && f("OK Supla, jaka jest pogoda w Bielsku Podlaskim", "Bielsk Podlaski", WQ_NOW) && f("OK Supla, jaka jest pogoda w Nowym Dworze Mazowieckim", "Nowy Dwór Mazowiecki", WQ_NOW));
      CHECK(f("OK Supla, jaka będzie jutro pogoda w Warszawe", "Warszawa", 1) && f("OK Supla, pogoda Wrocław jutro", "Wrocław", 1) && f("OK Supla, jaka będzie jutro pogoda w Paryżu", "Paryż", 1) && f("OK Supla, jutro w Jutrosinie jaka pogoda", "Jutrosin", 1));
      CHECK(f("OK Supla, jaka jest pogoda", "", WQ_NOW) && f("OK Supla, pogoda na jutro", "", 1) && f("OK Supla, jaka będzie pogoda w ten weekend", "", WQ_WHEN) && f("OK Supla, jaka będzie jutro pogoda w Abrakadabrze", nullptr, 1) && f("OK Supla, jaka będzie jutro pogoda dla Warszawy", nullptr, 1));
      static const char *const c[][2] = {{"Wenecja", "w Wenecji"}, {"Chodzież", "w Chodzieży"}, {"Dobre Miasto", "w Dobrym Mieście"}, {"Ostrów Mazowiecka", "w Ostrowi Mazowieckiej"}, {"Łaziska Górne", "w Łaziskach Górnych"}, {"Końskie", "w Końskich"}, {"Góra Kalwaria", "w Górze Kalwarii"},
        {"Nicea", "w Nicei"}, {"Sofia", "w Sofii"}, {"Tokio", "w Tokio"}, {"Czerwionka-Leszczyny", "w Czerwionce-Leszczynach"}, {"Murowana Goślina", "w Murowanej Goślinie"}, {"Drezno", "w Dreźnie"}, {"Monachium", "w Monachium"}};
      for (auto &x : c) { if (cityIn(x[0]) != x[1]) printf("  %s -> %s\n", x[0], cityIn(x[0]).c_str()); CHECK(cityIn(x[0]) == x[1]); }
      int bad = 0, i = 0;      // kazda miejscowosc od 20 tys. znajduje sama siebie
      for (const char *n = kCityNames; i < kCityBig; i++, n += strlen(n) + 1) { p = Place(); if (placeFind(("jaka jest pogoda " + foldPl(cityIn(n).c_str())).c_str(), p, rest) != PLACE_OK || p.name != n) { bad++; printf("  %s -> %s\n", n, p.name.c_str()); } }
      CHECK(bad == 0);
    }
    { // powitanie po ruchu rolety
      CHECK(greeting(0, 9, 32) == "Dzień dobry. Dziś mamy niedzielę, jest godzina 9:32." && greeting(2, 18, 5) == "Dobry wieczór. Dziś mamy wtorek, jest godzina 18:05.");
      ShutterWatch s; int n = 0; auto run = [&](std::initializer_list<int> p, uint8_t when = GREET_OPEN, bool once = false, int day = 1) { n = 0; for (int x : p) n += s.feed(7, x, when, once, day); return n; };
      CHECK(run({0, 0}) == 0 && run({40, 0, 0}) == 1 && run({100, 60, 1, 0, 2, 3, 0}) == 1);              // start przy otwartej, pelny ruch, drgania
      CHECK(run({100, 0}, GREET_CLOSED) == 1 && run({100, 0, 100}, 3) == 3);
      CHECK(run({-1, 0}) == 0 && run({50, -1, 0}) == 0 && run({50, 20, 50}) == 0);                       // powrot polaczenia, ruch niepelny
      CHECK(run({50, 0, 50, 0}, 1, true, 5) == 1 && run({50, 0}, 1, true, 5) == 0 && run({50, 0}, 1, true, 6) == 1);
      CHECK(!s.feed(8, 0, 1, false, 9) && !s.feed(8, 50, 1, false, 9) && s.feed(8, 0, 1, false, 9));     // zmiana rolety w ustawieniach
    }
    { // miejscownik, pytania i odpowiedzi o pogodzie
      static const char *const c[][2] = {{"Poznań","w Poznaniu"},{"Wrocław","we Wrocławiu"},{"Kraków","w Krakowie"},{"Łódź","w Łodzi"},{"Warszawa","w Warszawie"},{"Gdańsk","w Gdańsku"},{"Gdynia","w Gdyni"},{"Sopot","w Sopocie"},{"Szczecin","w Szczecinie"},{"Bydgoszcz","w Bydgoszczy"},{"Toruń","w Toruniu"},{"Lublin","w Lublinie"},{"Białystok","w Białymstoku"},{"Katowice","w Katowicach"},{"Gliwice","w Gliwicach"},{"Zabrze","w Zabrzu"},{"Bytom","w Bytomiu"},{"Radom","w Radomiu"},{"Sosnowiec","w Sosnowcu"},{"Częstochowa","w Częstochowie"},{"Kielce","w Kielcach"},{"Rzeszów","w Rzeszowie"},{"Olsztyn","w Olsztynie"},{"Opole","w Opolu"},{"Zielona Góra","w Zielonej Górze"},{"Gorzów Wielkopolski","w Gorzowie Wielkopolskim"},{"Bielsko-Biała","w Bielsku-Białej"},{"Ruda Śląska","w Rudzie Śląskiej"},{"Dąbrowa Górnicza","w Dąbrowie Górniczej"},{"Jastrzębie-Zdrój","w Jastrzębiu-Zdroju"},{"Tychy","w Tychach"},{"Płock","w Płocku"},{"Elbląg","w Elblągu"},{"Wałbrzych","w Wałbrzychu"},{"Włocławek","we Włocławku"},{"Tarnów","w Tarnowie"},{"Chorzów","w Chorzowie"},{"Koszalin","w Koszalinie"},{"Kalisz","w Kaliszu"},{"Legnica","w Legnicy"},{"Grudziądz","w Grudziądzu"},{"Słupsk","w Słupsku"},{"Jaworzno","w Jaworznie"},{"Nowy Sącz","w Nowym Sączu"},{"Jelenia Góra","w Jeleniej Górze"},{"Siedlce","w Siedlcach"},{"Mysłowice","w Mysłowicach"},{"Konin","w Koninie"},{"Piła","w Pile"},{"Piotrków Trybunalski","w Piotrkowie Trybunalskim"},{"Inowrocław","w Inowrocławiu"},{"Lubin","w Lubinie"},{"Ostrów Wielkopolski","w Ostrowie Wielkopolskim"},{"Suwałki","w Suwałkach"},{"Stargard","w Stargardzie"},{"Gniezno","w Gnieźnie"},{"Ostrowiec Świętokrzyski","w Ostrowcu Świętokrzyskim"},{"Siemianowice Śląskie","w Siemianowicach Śląskich"},{"Głogów","w Głogowie"},{"Pabianice","w Pabianicach"},{"Leszno","w Lesznie"},{"Żory","w Żorach"},{"Zamość","w Zamościu"},{"Pruszków","w Pruszkowie"},{"Łomża","w Łomży"},{"Ełk","w Ełku"},{"Tarnowskie Góry","w Tarnowskich Górach"},{"Tomaszów Mazowiecki","w Tomaszowie Mazowieckim"},{"Chełm","w Chełmie"},{"Mielec","w Mielcu"},{"Kędzierzyn-Koźle","w Kędzierzynie-Koźlu"},{"Przemyśl","w Przemyślu"},{"Stalowa Wola","w Stalowej Woli"},{"Tczew","w Tczewie"},{"Biała Podlaska","w Białej Podlaskiej"},{"Bełchatów","w Bełchatowie"},{"Świdnica","w Świdnicy"},{"Będzin","w Będzinie"},{"Zgierz","w Zgierzu"},{"Piekary Śląskie","w Piekarach Śląskich"},{"Racibórz","w Raciborzu"},{"Legionowo","w Legionowie"},{"Ostrołęka","w Ostrołęce"},{"Świętochłowice","w Świętochłowicach"},{"Wejherowo","w Wejherowie"},{"Zawiercie","w Zawierciu"},{"Skierniewice","w Skierniewicach"},{"Starachowice","w Starachowicach"},{"Wodzisław Śląski","w Wodzisławiu Śląskim"},{"Starogard Gdański","w Starogardzie Gdańskim"},{"Puławy","w Puławach"},{"Tarnobrzeg","w Tarnobrzegu"},{"Kołobrzeg","w Kołobrzegu"},{"Krosno","w Krośnie"},{"Rumia","w Rumi"},{"Dębica","w Dębicy"},{"Skarżysko-Kamienna","w Skarżysku-Kamiennej"},{"Otwock","w Otwocku"},{"Ciechanów","w Ciechanowie"},{"Świnoujście","w Świnoujściu"},{"Zakopane","w Zakopanem"},{"Września","we Wrześni"},{"Swarzędz","w Swarzędzu"},{"Luboń","w Luboniu"},{"Mosina","w Mosinie"},{"Śrem","w Śremie"},{"Środa Wielkopolska","w Środzie Wielkopolskiej"},{"Szamotuły","w Szamotułach"},{"Oborniki","w Obornikach"},{"Suchy Las","w Suchym Lesie"},{"Tarnowo Podgórne","w Tarnowie Podgórnym"},{"Wągrowiec","w Wągrowcu"},{"Nowy Tomyśl","w Nowym Tomyślu"},{"Międzychód","w Międzychodzie"},{"Lubliniec","w Lublińcu"},{"Krynica Morska","w Krynicy Morskiej"},{"Nowy Dwór Mazowiecki","w Nowym Dworze Mazowieckim"},{"Szklarska Poręba","w Szklarskiej Porębie"},{"Duszniki-Zdrój","w Dusznikach-Zdroju"},{"Ostróda","w Ostródzie"},{"Iława","w Iławie"},{"Hel","na Helu"},{"Wisła","w Wiśle"},{"Jasło","w Jaśle"},{"Oświęcim","w Oświęcimiu"},{"Władysławowo","we Władysławowie"},{"Drawsko Pomorskie","w Drawsku Pomorskim"},{"Kamień Pomorski","w Kamieniu Pomorskim"},{"Golub-Dobrzyń","w Golubiu-Dobrzyniu"},{"Czechowice-Dziedzice","w Czechowicach-Dziedzicach"},{"Konstancin-Jeziorna","w Konstancinie-Jeziornie"},{"Rostock","w Rostocku"},{"Nowa Sól","w Nowej Soli"},{"Ustka","w Ustce"},{"Sieradz","w Sieradzu"},{"Kutno","w Kutnie"},{"Grójec","w Grójcu"},{"Dąbrowa Tarnowska","w Dąbrowie Tarnowskiej"},{"Wysokie Mazowieckie","w Wysokiem Mazowieckiem"},{"Kostrzyn nad Odrą","w Kostrzynie nad Odrą"},{"Koło","w Kole"},{"Turek","w Turku"},{"Bielany","w Bielanach"},{"Nysa","w Nysie"},{"Brzeg","w Brzegu"},{"Olecko","w Olecku"},{"Ruda","w Rudzie"},{"Praga","w Pradze"},{"Berlin","w Berlinie"},{"Londyn","w Londynie"},{"Wiedeń","w Wiedniu"},{"Lwów","we Lwowie"},{"Fordon","w Fordonie"},{"Wąbrzeźno","w Wąbrzeźnie"},{"Węgorzewo","w Węgorzewie"},{"Kępno","w Kępnie"}};
      for (auto &x : c) { if (cityIn(x[0]) != x[1]) printf("  %s -> %s\n", x[0], cityIn(x[0]).c_str()); CHECK(cityIn(x[0]) == x[1]); }
      CHECK(cityIn("").empty() && cityIn(" - ").empty() && cityIn("X").size());
      auto q = [](const char *s, int wd = 0) { return weatherQuestion(voiceNormalize(s).c_str(), wd); };
      CHECK(q("OK Supla, jaka jest pogoda?") == WQ_NOW && q("ok Supla jaką jest pogoda") == WQ_NOW && q("OK Supla, jaka jest dzisiaj pogoda") == WQ_NOW);
      CHECK(q("OK Supla, jaka będzie jutro pogoda?") == 1 && q("ok Supla jaką będzie jutro pogoda") == 1 && q("OK Supla, pogoda na jutro") == 1 && q("OK Supla, pokaż jutrzejszą pogodę") == 1);
      CHECK(q("OK Supla, jaka będzie pogoda pojutrze") == 2 && q("OK Supla, jaka będzie dziś pogoda") == 0 && q("OK Supla, jaka będzie pogoda w piątek", 6) == 6 && q("OK Supla, jaka będzie pogoda we wtorek", 2) == 0);
      CHECK(q("OK Supla, jaka będzie pogoda w weekend") == WQ_WHEN && q("OK Supla, otwórz bramę") == WQ_NONE && q("OK Supla, zamknij jutro bramę") == WQ_NONE);
      std::string a, b;
      auto now = [&](int code, int t10, const char *e) { sayNow("w Poznaniu", code, false, t10, a, b); if (a != e) printf("  %s\n", a.c_str()); return a == e; };
      CHECK(now(3, 52, "W Poznaniu jest pochmurno i jest 5,2 stopnia Celsjusza.") && b == "Teraz 5,2°, pochmurno");
      CHECK(now(61, 30, "W Poznaniu pada słaby deszcz i są 3 stopnie Celsjusza.") && now(0, -10, "W Poznaniu jest bezchmurnie i jest minus 1 stopień Celsjusza.") && now(95, 120, "W Poznaniu jest burza i jest 12 stopni Celsjusza.") && now(200, 0, "W Poznaniu jest 0 stopni Celsjusza."));
      sayNow("w Poznaniu", 1, true, 150, a, b); CHECK(a == "W Poznaniu jest słonecznie i jest 15 stopni Celsjusza.");
      sayDay("w Poznaniu", 1, 0, {0, 2, 7, 3}, a, b); CHECK(a == "Jutro w Poznaniu będzie pochmurno, od 2 do 7 stopni Celsjusza." && b == "Jutro od 2° do 7°, pochmurno");
      sayDay("w Poznaniu", 4, 5, {0, -3, 1, 71}, a, b); CHECK(a == "We wtorek w Poznaniu będzie padać słaby śnieg, od minus 3 do 1 stopnia Celsjusza.");
      const char *dj = "{\"daily_units\":{\"time\":\"iso8601\",\"weather_code\":\"wmo code\"},\"daily\":{\"time\":[\"2026-12-31\",\"2027-01-01\",\"2027-01-02\"],\"weather_code\":[3,61,null],\"temperature_2m_max\":[5.8,-0.4,1.0],\"temperature_2m_min\":[2.4,-7.6,0.0]}}";
      WeatherDay d[7]; CHECK(weatherDays(dj, d, 7) == 2 && d[0].ymd == 20261231 && d[0].lo == 2 && d[0].hi == 6 && d[0].code == 3 && d[1].ymd == 20270101 && d[1].lo == -8 && d[1].hi == 0 && d[1].code == 61);
      CHECK(weatherDays("{\"daily\":{\"time\":[]}}", d, 7) == 0 && weatherDays("", d, 7) == 0 && weatherDays(dj, d, 1) == 1);
    }
    CHECK(weatherIcon(0) == WX_CLEAR && weatherIcon(2) == WX_PARTLY && weatherIcon(48) == WX_FOG && weatherIcon(66) == WX_RAIN && weatherIcon(75) == WX_SNOW && weatherIcon(82) == WX_RAIN && weatherIcon(86) == WX_SNOW && weatherIcon(99) == WX_STORM);
  }
  {  // drukarki 3D: odpowiedz Bambu Lab Menager
    const char *J = R"X({"czas":"2027-01-01 15:24:10","drukarki":[{"blad_druku":"0300_400C","czy_drukuje":true,"etap":"Pauza: koniec filamentu","filamenty":[{"aktywny":false,"kolor":"#F2F2EE","pozostalo_procent":78,"pusty":false,"slot":1,"typ":"PLA"},{"aktywny":true,"kolor":"#E2453C","pozostalo_procent":null,"pusty":false,"slot":2,"typ":"PETG"},{"aktywny":false,"kolor":"","pozostalo_procent":null,"pusty":true,"slot":3,"typ":""}],"hms":[{"kod":"HMS_0000_0001_0001_0007","waga":"krytyczny"}],"id":1,"nazwa":"Drukarka Żółta","nazwa_pliku":"Lampa_\"rodzinna\" \\ ślub 😀","online":true,"postep_procent":64,"pozostalo_minut":85,"przewidywany_koniec":"2027-01-01 16:49","status_pracy":"PAUSE","temp_dyszy":220.0,"temp_dyszy_cel":220.0,"temp_stolu":60.0,"temp_stolu_cel":60.0,"warstwa_aktualna":128,"warstwy_lacznie":200},{"blad_druku":"","czy_drukuje":false,"etap":"Bezczynna","filamenty":[],"hms":[],"id":2,"nazwa":"Druga","nazwa_pliku":"Oczekiwanie na kod","online":false,"postep_procent":0,"pozostalo_minut":0,"przewidywany_koniec":"","status_pracy":"OFFLINE","temp_dyszy":0,"temp_dyszy_cel":0,"temp_stolu":0,"temp_stolu_cel":0,"warstwa_aktualna":0,"warstwy_lacznie":0}]})X";
    PrinterData p[3];
    CHECK(printersParse(J, p, 3) == 2 && !strcmp(p[0].name, "Drukarka Żółta") && !strcmp(p[0].file, "Lampa \"rodzinna\" \\ ślub 😀") && !strcmp(p[0].stage, "Pauza: koniec filamentu"));
    CHECK(p[0].state == PS_PAUSE && p[0].pct == 64 && p[0].minutes == 85 && p[0].layer == 128 && p[0].layers == 200 && p[0].nozzle == 220 && p[0].bedSet == 60 && strlen(p[0].end) == 5 && !strcmp(p[0].err, "0300_400C"));
    CHECK(p[0].slots == 3 && !strcmp(p[0].slot[1].type, "PETG") && p[0].slot[1].active && p[0].slot[1].left == -1 && p[0].slot[0].left == 78 && p[0].slot[2].empty && p[0].slot[0].color == 0xF79D);
    CHECK(p[1].state == PS_OFFLINE && !p[1].file[0] && p[1].slots == 0 && printersParse(J, p, 1) == 1);
    std::string j = J;                       // ucieta odpowiedz nigdy nie przechodzi i nie czyta poza koniec
    for (size_t i = 0; i < j.size(); i++) { std::string c = j.substr(0, i); char *b = strdup(c.c_str()); CHECK(printersParse(b, p, 3) == -1); free(b); }
    CHECK(printersParse("{\"blad\":\"x\"}", p, 3) == -1 && printersParse("<html>", p, 3) == -1 && printersParse("{\"drukarki\":[]}", p, 3) == 0 && printersParse("{\"drukarki\":[1,null]}", p, 3) == 2);
    char o[6]; jstr("\"\\u017b\\u00f3\\u0142w\"", o, sizeof(o)); CHECK(!strcmp(o, "Żó")); jstr("\"\\u01", o, sizeof(o)); CHECK(!o[0]);
    for (const char *st : {"IDLE", "UNKNOWN", "FINISH"}) {           // wlaczona, ale nie drukuje: karta ma byc widoczna
      std::string q = std::string("{\"drukarki\":[{\"nazwa\":\"A1\",\"status_pracy\":\"") + st + "\"}]}";
      CHECK(printersParse(q.c_str(), p, 3) == 1 && p[0].state != PS_OFFLINE && printerShows(PV_ONLINE, p[0], p[0], 0, false) && !printerShows(PV_PRINTING, p[0], p[0], 0, false));
    }
    PrinterData a = {}, b = {};
    auto ev = [&](PrState x, PrState y, const char *st = "", const char *err = "") { a.state = x; b.state = y; strcpy(b.stage, st); strcpy(b.err, err); return printerEvent(a, b); };
    CHECK(ev(PS_RUN, PS_FINISH) == PE_DONE && ev(PS_PAUSE, PS_FAILED) == PE_FAILED && ev(PS_IDLE, PS_FINISH) == PE_NONE && ev(PS_OFFLINE, PS_FINISH) == PE_NONE && ev(PS_RUN, PS_OFFLINE) == PE_NONE && ev(PS_FINISH, PS_FINISH) == PE_NONE);
    CHECK(ev(PS_RUN, PS_PAUSE, "Pauza: koniec filamentu") == PE_PROBLEM && ev(PS_RUN, PS_PAUSE, "Pauza użytkownika") == PE_NONE && ev(PS_PAUSE, PS_PAUSE) == PE_NONE && ev(PS_RUN, PS_RUN, "", "0300_0001") == PE_PROBLEM);
    strcpy(a.err, "0300_0001"); CHECK(ev(PS_RUN, PS_RUN, "", "0300_0001") == PE_NONE);
    auto sh = [&](int m, PrState n, PrState l, uint32_t s, bool pin = false) { a.state = n; b.state = l; return printerShows(m, a, b, s, pin); };
    CHECK(sh(0, PS_OFFLINE, PS_OFFLINE, 9999) && !sh(1, PS_OFFLINE, PS_OFFLINE, 0) && sh(1, PS_IDLE, PS_IDLE, 0) && sh(1, PS_OFFLINE, PS_IDLE, 59) && !sh(1, PS_OFFLINE, PS_IDLE, 60));
    CHECK(!sh(2, PS_IDLE, PS_IDLE, 0) && sh(2, PS_PREPARE, PS_PREPARE, 0) && sh(2, PS_PAUSE, PS_PAUSE, 0) && !sh(2, PS_FAILED, PS_FAILED, 0) && sh(2, PS_FAILED, PS_FAILED, 0, true) && sh(2, PS_OFFLINE, PS_RUN, 30) && !sh(2, PS_OFFLINE, PS_RUN, 60) && !sh(2, PS_OFFLINE, PS_IDLE, 5));
    {   // przygotowanie, parametry i szpula zewnetrzna
      PrinterData a[MAX_PRINTERS]; char t[64];
      CHECK(printersParse("{\"drukarki\":[{\"nazwa\":\"A1\",\"status_pracy\":\"RUNNING\",\"przygotowanie\":true,\"etap\":\"Poziomowanie stołu\",\"kroki\":[{\"n\":\"Nagrzewanie stołu\",\"s\":2},{\"n\":\"Poziomowanie stołu\",\"s\":1}],\"nadmuch\":87,\"predkosc\":\"Standard\",\"dysza_mm\":\"0.4\",\"wifi\":\"-45dBm\",\"zewnetrzna\":{\"aktywny\":true,\"pusty\":false,\"typ\":\"PETG\",\"kolor\":\"#FF0000\"}},{\"nazwa\":\"stara\",\"status_pracy\":\"RUNNING\",\"kroki\":[{\"n\":\"x\",\"s\":1}]}]}", a, MAX_PRINTERS) == 2);
      CHECK(a[0].state == PS_PREPARE && a[0].steps == 2 && a[0].step[0].st == 2 && !strcmp(a[0].step[1].name, "Poziomowanie stołu") && a[0].fan == 87 && !strcmp(a[0].nozzleMm, "0,4") && a[0].ext.active && a[0].ext.color == 0xF800 && a[0].ext.left == -1);
      printerSpool(a[0], t, sizeof(t)); CHECK(!strcmp(t, "PETG, szpula zewnętrzna") && a[0].used() == &a[0].ext);
      CHECK(a[1].state == PS_RUN && a[1].fan == -1 && !a[1].speed[0] && !a[1].steps && !a[1].ext.active && !a[1].used());
      a[1].slots = 2; a[1].slot[1].active = true; strcpy(a[1].slot[1].type, "PLA"); printerSpool(a[1], t, sizeof(t)); CHECK(!strcmp(t, "PLA, slot 2"));
      a[1].state = PS_PAUSE; strcpy(a[1].stage, "Pauza: koniec filamentu"); printerReason(a[1], t, sizeof(t)); CHECK(!strcmp(t, "Koniec filamentu"));
      strcpy(a[1].stage, "Pauza użytkownika"); printerReason(a[1], t, sizeof(t)); CHECK(!strcmp(t, "Pauza użytkownika"));
      strcpy(a[1].stage, "Drukowanie"); printerReason(a[1], t, sizeof(t)); CHECK(!strcmp(t, "Wstrzymany"));
      a[1].state = PS_RUN; strcpy(a[1].err, "0300_400C"); printerReason(a[1], t, sizeof(t)); CHECK(!strcmp(t, "Błąd 0300 400C"));
    }
    char h[64];
    auto ad = [&](const char *t, const char *host, int port) { PrinterAddr x; return printerAddr(t, x) && !strcmp(x.host, host) && x.port == port; };
    CHECK(ad("192.168.1.10:8088", "192.168.1.10", 8088) && ad("192.168.1.10", "192.168.1.10", 8088) && ad("http://10.0.0.2:81/monitor.json", "10.0.0.2", 81) && ad("172.16.0.1", "172.16.0.1", 8088) && ad("172.31.255.254/", "172.31.255.254", 8088) && ad("192.168.100.200:65535", "192.168.100.200", 65535));
    for (const char *t : {"", "druk.example.com", "https://druk.example.com", "https://192.168.1.10", "menager.lan", "8.8.8.8", "172.15.0.1", "172.32.0.1", "192.169.1.1", "127.0.0.1", "192.168.1", "192.168.1.256", "192.168.1.1000", "192.168.1.10.5", "192.168.1.10:0", "192.168.1.10:8x", "192.168.1.10:70000", "192.168.1.10:-1", "192.168.1.10:", "192.168.1.10@a.pl", "192.168.1.10\r\nX", "192.168..1", "http://"}) { PrinterAddr x; bool ok = !printerAddr(t, x); if (!ok) printf("  %s\n", t); CHECK(ok); }
    {   // sprawdzenie odczytu krok po kroku
      char o[320]; PrCheck c = {}; printerAddr("192.168.24.41", c.addr);
      auto st = [&](int a, int b, int d, const char *in, const char *why) {
        int x = printerStep(c, 0, o, sizeof(o)); bool hit = strstr(o, in) != nullptr, full = strlen(o) < sizeof(o) - 1;
        int y = printerStep(c, 1, o, sizeof(o)); hit |= strstr(o, in) != nullptr; full &= strlen(o) < sizeof(o) - 1;
        int z = printerStep(c, 2, o, sizeof(o)); hit |= strstr(o, in) != nullptr;
        bool ok = x == a && y == b && z == d && hit && full && (*why ? strstr(printerWhy(c), why) != nullptr : !*printerWhy(c));
        if (!ok) printf("  %d %d %d %s | %s\n", x, y, z, in, printerWhy(c)); return ok; };
      c.conn = PC_REFUSED; c.printers = -1; CHECK(st(0, -1, -1, "192.168.24.41, port 8088: odrzucone", "brak połączenia"));
      c.conn = PC_SILENT; CHECK(st(0, -1, -1, "brak odpowiedzi", "nie odpowiada"));
      c.conn = PC_OK; c.ms = 12; CHECK(st(1, 0, -1, "nie odpowiedział", "nie odpowiada"));
      c.code = 403; CHECK(st(1, 0, -1, "kod 403", "nie wpuszcza")); c.code = 302; CHECK(st(1, 0, -1, "do logowania", "nie wpuszcza")); c.code = 404; CHECK(st(1, 0, -1, "kod 404", "nie ma danych")); c.code = 500; CHECK(st(1, 0, -1, "kod 500", "odrzucił"));
      c.code = 200; c.bytes = 900; c.html = true; CHECK(st(1, 0, -1, "zwykle logowanie", "nie wpuszcza")); c.html = false; c.big = true; CHECK(st(1, 0, -1, "za duży", "za duży")); c.big = false;
      CHECK(st(1, 1, 0, "nieznany format", "niezrozumiała")); c.printers = 0; CHECK(st(1, 1, 0, "żadnej drukarki", "żadnej drukarki")); c.printers = 1; CHECK(st(1, 1, 1, "(900 B)", "")); c.noMem = true; CHECK(st(1, 0, -1, "pamięci", "pamięci"));
    }
    {   // powiadomienia kilku drukarek
      PrinterAlerts q; PrinterData a = {}, b = {}; strcpy(a.name, "A1"); strcpy(b.name, "P1S"); a.state = b.state = PS_FINISH;
      CHECK(!q.top() && !q.count()); q.ack(); CHECK(!q.count());
      q.add(PE_DONE, 0, a, 5, "20:17"); q.add(PE_DONE, 1, b, 5, "20:17"); CHECK(q.count() == 2 && q.top()->idx == 0 && !strcmp(q.top()->done, "20:17"));      // obie skonczyly w tym samym odczycie
      q.ack(); CHECK(q.count() == 1 && !strcmp(q.top()->p.name, "P1S")); q.ack(); CHECK(!q.top());
      q.add(PE_DONE, 0, a, 1, ""); q.add(PE_PROBLEM, 1, b, 2, ""); CHECK(q.top()->e == PE_PROBLEM && q.top()->idx == 1);                                         // czekajaca drukarka pierwsza
      b.state = PS_RUN; q.update(1, b); CHECK(q.count() == 1 && q.top()->e == PE_DONE); q.update(0, a); CHECK(q.count() == 1);                                 // ruszyla dalej: znika tylko jej powiadomienie
      q.add(PE_FAILED, 0, a, 3, ""); CHECK(q.count() == 1 && q.top()->e == PE_FAILED); strcpy(b.name, "A1"); q.add(PE_DONE, 1, b, 4, ""); CHECK(q.count() == 2);  // nowsze tej samej zastepuje; taka sama nazwa to nadal dwie drukarki
      a.state = PS_PREPARE; q.update(0, a); CHECK(q.count() == 1 && q.top()->idx == 1);
      for (int i = 0; i < 5; i++) { sprintf(a.name, "D%d", i); q.add(PE_DONE, 2, a, i, ""); } CHECK(q.count() == MAX_PRINTERS && !strcmp(q.item(MAX_PRINTERS - 1).p.name, "D4")); q.clear(); CHECK(!q.top());
    }
    minutesText(h, 64, 59); CHECK(!strcmp(h, "59 min")); minutesText(h, 64, 125); CHECK(!strcmp(h, "2 h 05 min"));
  }
  printf("%d sprawdzen, bledow: %d\n", total, bad);
  return bad ? 1 : 0;
}
