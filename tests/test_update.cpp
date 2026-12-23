// Aktualizacja z internetu: prawdziwy updater.cpp i weryfikacja podpisu BearSSL, udawany serwer z przekierowaniami jak na GitHubie.
// Argumenty: folder z suplawatch.txt i SuplaWatch.bin przygotowany przez tools/podpisz.py tym samym kluczem co src/update_key.h
#include <WiFi.h>
#include "../src/updater.cpp"
#include <fstream>
#include <iterator>
#include <map>
int fakeStep = 0;
uint32_t fakeMs = 1; int fakeBacklight = 0, restarts = 0;
static int bad = 0;
static void say(const char *t, bool ok) { printf("%s: %s\n", ok ? "ok  " : "BLAD", t); bad += !ok; }
void logf(const char *, ...) {}
static std::map<std::string, std::string> web;      // adres -> cala odpowiedz HTTP
static std::string resp, wrote, lastUrl, hostNow; static size_t rp; static uint16_t portNow;
static int noNet = 0, cutAt = 0, cuts = 0; static bool ranges = true;
bool GroqTls::connect(const char *h, uint16_t p) { if (noNet > 0) { noNet--; err_ = -101; return false; } hostNow = h; portNow = p; resp.clear(); rp = 0; return true; }
bool GroqTls::write(const uint8_t *d, size_t n) { resp.append((const char *)d, n); return true; }
bool GroqTls::flush() {
  std::string path = resp.substr(4, resp.find(" HTTP") - 4);
  lastUrl = hostNow + path;
  size_t rg = resp.find("Range: bytes=");
  long from = rg == std::string::npos ? 0 : atol(resp.c_str() + rg + 13);
  resp = web.count(lastUrl) ? web[lastUrl] : "HTTP/1.1 404 Not Found\r\nContent-Length: 3\r\n\r\nnie";
  if (resp.compare(9, 3, "200") == 0) {
    size_t b = resp.find("\r\n\r\n") + 4;
    if (from && ranges) { std::string body = resp.substr(b + from); resp = "HTTP/1.1 206 Partial Content\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body; }
    if (cuts > 0 && resp.size() > (size_t)cutAt) { cuts--; resp.resize(cutAt); }
  }
  return true;
}
int GroqTls::read(uint8_t *b, size_t n) { size_t k = std::min(std::min(n, resp.size() - rp), (size_t)(1 + rp % 977)); memcpy(b, resp.data() + rp, k); rp += k; return (int)k; }
void GroqTls::stop() {}
static bool act = false, ended = false;
bool otaActive() { return act; }
void otaBegin(uint32_t, bool) { act = true; wrote.clear(); ended = false; }
bool otaWrite(const uint8_t *d, int n) { wrote.append((const char *)d, n); return true; }
bool otaEnd() { ended = true; return true; }
void otaAbort(const char *) { act = false; }
String otaError() { return ""; }
static int asked = -1;
bool audioUpdate(bool i) { asked = i; return true; }
static std::string file(std::string p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), {}); }
static std::string ok(const std::string &b) { return "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(b.size()) + "\r\n\r\n" + b; }

int main(int, char **v) {
  std::string txt = file(std::string(v[1]) + "/suplawatch.txt"), fw = file(std::string(v[1]) + "/SuplaWatch.bin");
  say("1.10.0 > 1.9.9", verCompare("1.10.0", "1.9.9") > 0); say("1.2 = 1.2.0", verCompare("1.2", "1.2.0") == 0); say("1.1.4 < 1.2.0", verCompare("1.1.4", "1.2.0") < 0);
  char b[200];
  auto url = [&](const char *in, const char *want) { bool r = updBaseUrl(in, b, sizeof(b)); say(in, want ? r && !strcmp(b, want) : !r); };
  const char *gh = "https://github.com/Lector81/SuplaWatch/releases/latest/download";
  url("Lector81/SuplaWatch", gh); url("https://github.com/Lector81/SuplaWatch/", gh); url(UPDATE_URL, gh);
  url("https://dom.pl/sw/", "https://dom.pl/sw"); url("dom.pl", "https://dom.pl"); url("dom.pl/a/b", "https://dom.pl/a/b");
  url("http://dom.pl/sw", nullptr); url("", nullptr); url("jan", nullptr); url("dom.pl/a b", nullptr); url("github.com/jan", nullptr);

  std::string base = "github.com/Lector81/SuplaWatch/releases/latest/download/", cdn = "release-assets.githubusercontent.com/x?sig=" + std::string(1300, 'k');
  auto redir = [](std::string to) { return "HTTP/1.1 302 Found\r\nServer: github.com\r\nlocation: https://" + to + "\r\nContent-Length: 0\r\n\r\n"; };
  web[base + "SuplaWatch.bin"] = redir("github.com/Lector81/SuplaWatch/releases/download/v9/SuplaWatch.bin");
  web["github.com/Lector81/SuplaWatch/releases/download/v9/SuplaWatch.bin"] = redir(cdn);
  web[cdn] = ok(fw);
  auto check = [&](const std::string &t) { web[base + "suplawatch.txt"] = ok(t); updaterCheck(); updaterRun(false); };
  updaterCheck(); updaterRun(false); say("brak pliku na serwerze", state == UP_ERROR);
  check(txt); say("podpis poprawny, jest nowsza wersja", state == UP_AVAILABLE); printf("     %s\n", updaterVersion().c_str());
  std::string t2 = txt; t2[t2.find("sha256=") + 9] ^= 1; check(t2); say("zmieniona suma w opisie odrzucona", state == UP_ERROR);
  t2 = txt; t2.replace(t2.find("version=") + 8, 1, "8"); check(t2); say("zmieniony numer wersji odrzucony", state == UP_ERROR); updaterInstall(); say("po bledzie nie da sie instalowac", state == UP_ERROR);
  check("<html>"); say("smieci zamiast opisu", state == UP_ERROR); check(std::string(5000, 'a')); say("za dlugi opis", state == UP_ERROR);
  auto inst = [&] { act = false; check(txt); updaterInstall(); updaterRun(true); };
  inst(); say("pobrano przez przekierowania, plik identyczny, restart", state == UP_DONE && wrote == fw && ended && restarts == 1 && percent == 100);
  state = UP_IDLE; cutAt = 400000; cuts = 4; inst(); say("zerwane 4 razy: wznawia i sklada identyczny plik", state == UP_DONE && wrote == fw && cuts == 0);
  state = UP_IDLE; ranges = false; cutAt = 900000; cuts = 1; inst(); say("serwer bez wznawiania: tez dobry plik", state == UP_DONE && wrote == fw); ranges = true;
  state = UP_IDLE; noNet = 2; check(txt); say("sprawdzanie ponawia polaczenie", state == UP_AVAILABLE); cuts = 2; cutAt = 150; check(txt); say("urwany opis czytany od nowa", state == UP_AVAILABLE);
  noNet = 99; check(txt); say("brak sieci: komunikat", state == UP_ERROR); printf("     %s\n", updaterMessage().c_str()); noNet = 0; restarts = 1;
  state = UP_IDLE; std::string f2 = fw; f2[fw.size() / 2] ^= 1; web[cdn] = ok(f2); inst(); say("podmieniony plik nie zostaje uruchomiony", state == UP_ERROR && !ended && !act && restarts == 1);
  web[cdn] = ok(fw).substr(0, fw.size() / 2); inst(); say("przerwane pobieranie", state == UP_ERROR && !ended && !act);
  web[cdn] = ok(fw + "xx"); inst(); say("plik dluzszy niz w opisie", state == UP_ERROR && !ended);
  web[cdn] = redir(cdn); inst(); say("petla przekierowan", state == UP_ERROR && !ended);
  web[cdn] = "HTTP/1.1 302 Found\r\nLocation: http://x.pl/a\r\n\r\n"; inst(); say("przekierowanie na zwykle http odrzucone", state == UP_ERROR && !ended);
  printf(bad ? "BLEDY: %d\n" : "wszystko dobrze\n", bad);
  return bad;
}
