// Strona konfiguracyjna. Bez hasla mozna tylko nadac haslo. Do pierwszego polaczenia z SUPLA widac wylacznie dane polaczenia.
#include "webui.h"
#include "config.h"
#include "eventlog.h"
#include "supla_api.h"
#include "audio.h"
#include "alarms.h"
#include "tts.h"
#include "voice.h"
#include "weather.h"
#include "printer.h"
#include "weather_say.h"
#include "greeting.h"
#include "ota.h"
#include "webauth.h"
#include <esp_random.h>
#include "updater.h"
#include "version.h"
#include "ui.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <mbedtls/sha256.h>

static WebServer server(80);
static DNSServer dns;
static bool portal = false;
static String scanOptions;

void webSetScan(const String &o) { scanOptions = o; }

static String esc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else if (c == '\'') o += "&#39;";
    else o += c;
  }
  return o;
}

// ---------------- Logowanie (samo haslo, sesja w ciasteczku) ----------------
// Znacznik sesji = SHA-256(tajny klucz panelu + klucz sprawdzajacy haslo): przetrwa restart panelu, a zmiana hasla wylogowuje wszystkich.
static String sessionToken() {
  uint8_t h[32];
  mbedtls_sha256_context c;
  mbedtls_sha256_init(&c);
  mbedtls_sha256_starts(&c, 0);
  mbedtls_sha256_update(&c, cfg.authKey, sizeof(cfg.authKey));
  mbedtls_sha256_update(&c, (const uint8_t *)"web", 3);
  mbedtls_sha256_update(&c, (const uint8_t *)cfg.webKey.c_str(), cfg.webKey.length());
  mbedtls_sha256_finish(&c, h);
  mbedtls_sha256_free(&c);
  char hex[65];
  for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", h[i]);
  return String(hex);
}

static bool sameText(const String &a, const String &b) {   // porownanie w stalym czasie
  uint8_t d = a.length() != b.length();
  for (size_t i = 0; i < a.length() && i < b.length(); i++) d |= a[i] ^ b[i];
  return d == 0;
}

static bool webKeyOk(const String &k) {     // sol i klucz z przegladarki: 96 cyfr szesnastkowych
  uint8_t t[WEBKEY_LEN / 2];
  return waUnhex(k.c_str(), t, sizeof(t));
}

static bool loggedIn() {
  if (!cfg.webKey.length()) return false;
  String ck = server.header("Cookie");
  int i = ck.indexOf("sc=");
  return i >= 0 && sameText(ck.substring(i + 3, i + 67), sessionToken());
}

static void setSession() {
  server.sendHeader("Set-Cookie", "sc=" + sessionToken() + "; Path=/; HttpOnly; SameSite=Strict");
}

static void redirect(const char *to) {
  server.sendHeader("Location", to, true);
  server.send(302, "text/plain", "");
}

static bool authOK() {
  if (loggedIn()) return true;
  redirect("/");
  return false;
}

// ---------------- Strona wysylana kawalkami (lista kanalow bywa dluga, a pamieci jest malo) ----------------
static const char PAGE_HEAD[] PROGMEM =
  "<!doctype html><html lang=pl><head><meta charset=utf-8>"
  "<meta name=viewport content='width=device-width,initial-scale=1'><title>Supla Watch</title><style>"
  ":root{color-scheme:dark;--bg:#0f1412;--card:#19211d;--line:#2c3833;--fg:#eaf1ed;--mut:#9db0a6;--ac:#1fb544}"
  "[hidden]{display:none!important}*{box-sizing:border-box}body{font:16px/1.5 system-ui,sans-serif;max-width:760px;margin:0 auto;padding:16px;background:var(--bg);color:var(--fg)}"
  "h1{font-size:1.35em;margin:.2em 0 .7em}h2{font-size:1.05em;margin:0 0 .6em}"
  "nav{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:18px}nav a{padding:8px 12px;border-radius:8px;color:var(--mut);text-decoration:none;background:var(--card)}"
  "nav a.on{background:var(--ac);color:#04150a;font-weight:600}"
  ".c{background:var(--card);border-radius:12px;padding:16px;margin-bottom:14px}"
  "label{display:block;margin:12px 0 4px;color:var(--mut);font-size:.9em}label.k{display:flex;gap:10px;align-items:flex-start;color:var(--fg);font-size:1em}"
  "input:not([type=checkbox]),select{width:100%;padding:10px;border-radius:8px;border:1px solid var(--line);background:#0f1412;color:var(--fg);font:inherit}"
  "input[type=checkbox]{width:20px;height:20px;margin:2px 0 0;accent-color:var(--ac);flex:none}"
  "input.sw{appearance:none;-webkit-appearance:none;width:44px;height:24px;border-radius:12px;background:#46564f;position:relative;transition:background .15s;cursor:pointer}"
  "input.sw:before{content:'';position:absolute;left:3px;top:3px;width:18px;height:18px;border-radius:50%;background:#fff;transition:left .15s}"
  "input.sw:checked{background:var(--ac)}input.sw:checked:before{left:23px}"
  "input:focus,select:focus,button:focus-visible,a:focus-visible{outline:2px solid var(--ac);outline-offset:1px}"
  "button{padding:11px 18px;border:0;border-radius:8px;background:var(--ac);color:#04150a;font:inherit;font-weight:600;cursor:pointer}"
  // pole liczbowe z wlasnymi przyciskami; systemowe strzalki sa male i slabo widoczne na ciemnym tle
  ".num{display:flex;gap:6px}.num input{flex:1;min-width:0;appearance:textfield;-moz-appearance:textfield}"
  ".num input::-webkit-inner-spin-button,.num input::-webkit-outer-spin-button{-webkit-appearance:none;margin:0}"
  ".num button{width:46px;padding:0;background:var(--line);color:var(--fg);flex:none}.num button:hover{background:var(--ac);color:#04150a}"
  "button.g{background:var(--line);color:var(--fg)}button.d{background:#b3312c;color:#fff}"
  ".m{color:var(--mut);font-size:.88em;margin:.4em 0}.e{background:#4a1f1c;padding:10px 14px;border-radius:8px;margin-bottom:14px}"
  "table{width:100%;border-collapse:collapse}td{padding:6px 0;vertical-align:top}td:first-child{color:var(--mut);width:36%;padding-right:10px}"
  ".ok{background:#17492a;padding:10px 14px;border-radius:8px;margin-bottom:14px}"
  ".st{color:var(--mut);font-size:.88em}.two{display:grid;grid-template-columns:1fr 1fr;gap:0 12px}@media(max-width:460px){.two{grid-template-columns:1fr}}"
  "a{color:#6fdc8c}</style></head><body>";

static String buf;
static void out(const String &s) {
  buf += s;
  if (buf.length() > 1200) { server.sendContent(buf); buf = ""; }
}
static void pageBegin() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  buf = "";
  buf.reserve(1800);
  server.sendContent_P(PAGE_HEAD);
}
static void pageEnd() {
  out("<script>document.addEventListener('click',function(e){var b=e.target.closest('.num button');if(!b)return;var i=b.parentNode.querySelector('input');"
      "if(b.value>0)i.stepUp();else i.stepDown();i.dispatchEvent(new Event('input',{bubbles:true}))})</script></body></html>");
  if (buf.length()) server.sendContent(buf);
  buf = String();
  server.sendContent("");
}

static void nav(const char *active) {
  static const char *const items[][2] = {{"/", "Stan"}, {"/kanaly", "Kanały"}, {"/glos", "Głos"}, {"/ekran", "Ekran i dźwięk"}, {"/budzik", "Budzik"}, {"/siec", "Połączenie"}, {"/aktualizacja", "Aktualizacja"}, {"/system", "System"}};
  out("<nav>");
  for (auto &i : items) out(String("<a href=") + i[0] + (strcmp(i[0], active) == 0 ? " class=on>" : ">") + i[1] + "</a>");
  out("</nav>");
}

static void field(const char *label, const char *name, const String &val, const char *extra = "", const char *type = "text") {
  out(String("<label for=") + name + ">" + label + "</label><input id=" + name + " name=" + name + " type=" + type + " value=\"" + esc(val) + "\" " + extra + ">");
}
static void secret(const char *label, const char *name, bool saved, const char *extra = "") {   // zapisanej wartosci nigdy nie wysylamy
  out(String("<label for=") + name + ">" + label + "</label><input id=" + name + " name=" + name + " type=password autocomplete=new-password " +
      (saved ? "placeholder='zapisane - zostaw puste, aby nie zmieniać' " : "") + extra + ">");
}
static void check(const char *label, const char *name, bool on) {
  out(String("<label class=k><input type=checkbox name=") + name + " value=1" + (on ? " checked" : "") + "><span>" + label + "</span></label>");
}
static void saveBtn(const char *t) { out(String("<p><button>") + t + "</button></p></form>"); }
static void saveBtns() {   // zmiany dzialaja od razu; restart tylko na zyczenie
  out("<p style='display:flex;gap:8px;flex-wrap:wrap'><button>Zapisz</button><button class=g name=rb value=1>Zapisz i uruchom ponownie</button></p></form>");
}
static void savedNote() { if (server.hasArg("ok")) out("<div class=ok role=status>Zapisano. Zmiany już działają.</div>"); }

// Po restarcie: co 2 s sprawdza, czy panel juz odpowiada, i dopiero wtedy przechodzi na podany adres
static const char WAIT_JS[] =
  "function wroc(u){var t0=Date.now();function p(){var c=new AbortController(),k=setTimeout(function(){c.abort()},3000);"
  "fetch('/',{cache:'no-store',signal:c.signal}).then(function(r){clearTimeout(k);if(!r.ok)throw 0;location.replace(u)})"
  ".catch(function(){clearTimeout(k);if(Date.now()-t0>120000){var w=document.getElementById('cz');if(w)w.textContent='Panel nie odpowiada. Sprawdź adres na jego ekranie (przesuń palcem od góry w dół).'}setTimeout(p,2000)})}setTimeout(p,5000)}";

static void restartPage(const String &msg, bool reload) {
  pageBegin();
  out("<h1>Zapisano</h1><div class=c>" + msg + "</div>");
  if (reload) out(String("<p class=m id=cz>Strona odświeży się sama, gdy panel będzie gotowy.</p><script>") + WAIT_JS + ";wroc('/')</script>");
  pageEnd();
  delay(800);
  ESP.restart();
}

static String linkName() {
  String d = suplaLinkDetail();
  switch (suplaStatus.link) {
    case SL_OK: return "połączono";
    case SL_CONNECTING: return "łączenie...";
    default: return d.length() ? d : String("brak połączenia");
  }
}

static void connectionFields(bool withWifiHint) {
  out("<div class=c><h2>Wi-Fi</h2>");
  field("Nazwa sieci (SSID)", "ssid", cfg.wifiSsid, "list=ssids required maxlength=32 autocomplete=off");
  out("<datalist id=ssids>" + scanOptions + "</datalist>");
  secret("Hasło Wi-Fi", "wpass", cfg.wifiPass.length() > 0, "maxlength=64");
  if (withWifiHint) out("<p class=m>Panel obsługuje tylko sieci 2,4 GHz.</p>");
  out("</div><div class=c><h2>SUPLA Cloud</h2>");
  field("Adres serwera", "server", cfg.server, "placeholder='np. svr12.supla.org' required autocapitalize=off");
  field("E-mail konta", "email", cfg.email, "required autocomplete=off", "email");
  secret("Hasło konta (opcjonalne)", "spass", cfg.suplaPass.length() > 0);
  if (cfg.suplaPass.length()) check("Usuń zapisane hasło konta", "clearspass", false);
  out("<p class=m>Bez hasła konta: w SUPLA Cloud włącz rejestrację aplikacji (zakładka Aplikacje), a po zgłoszeniu się panelu "
      "przypisz mu identyfikator dostępu. Panel zobaczy tylko kanały z lokalizacji tego identyfikatora.</p></div>");
}

static void newPassFields(const char *title) {
  out(String("<div class=c><h2>") + title + "</h2>");
  // pola bez "name": samo haslo nigdy nie jest wysylane, tylko sol i klucz sprawdzajacy
  out("<label for=p1>Nowe hasło (co najmniej 8 znaków)</label><input id=p1 type=password autocomplete=new-password minlength=8 required>"
      "<label for=p2>Powtórz hasło</label><input id=p2 type=password autocomplete=new-password minlength=8 required><input type=hidden name=ws><input type=hidden name=wk>"
      "<noscript><p class=e>Włącz JavaScript, żeby ustawić hasło.</p></noscript>");
  out("<p class=m>Zapomniane hasło zmienisz po przytrzymaniu klawisza BOOT na panelu przez 10 s i potwierdzeniu danymi z SUPLA Cloud.</p>"
      "<script>");
  out(AUTH_JS);
  out("p1.oninput=p2.oninput=function(){p2.setCustomValidity(p1.value==p2.value?'':'Hasła nie są takie same')};"
      "p1.form.onsubmit=function(){this.ws.value=A.sol();this.wk.value=A.klucz(p1.value,this.ws.value," + String(WEBAUTH_ITER) + ")}</script></div>");
}

// ---------------- Nadanie nowego hasla ----------------
// BOOT przytrzymany 10 s otwiera okno 15 minut. Nowe haslo zostaje przyjete dopiero, gdy serwer SUPLA potwierdzi, ze podano poprawny
// identyfikator dostepu z konta, z ktorego korzysta panel. Do tego czasu dziala stare haslo.
static uint32_t resetUntil = 0;
static int resetTries = 0;
static String resetTicket, resetKey;      // przegladarka, ktora czeka na wynik, i przygotowany przez nia klucz

static bool resetOpen() {
  if (resetUntil && (int32_t)(resetUntil - millis()) <= 0) resetUntil = 0;
  return resetUntil != 0 && cfg.webKey.length();
}
void webAllowReset() {
  resetUntil = (millis() + 15 * 60000UL) | 1;
  resetTries = 0;
  resetTicket = resetKey = "";
  logf("strona: klawisz BOOT odblokowal nadanie nowego hasla na 15 min");
}

// ---------------- Strony ----------------
static void pageLogin(const char *err) {
  pageBegin();
  out("<h1>Supla Watch</h1>");
  if (err) out(String("<div class=e role=alert>") + err + "</div>");
  out("<form method=post action=/login class=c id=lf><label for=p>Hasło</label><input id=p type=password autocomplete=current-password autofocus required>"
      "<input type=hidden name=w><input type=hidden name=d><noscript><p class=e>Włącz JavaScript, żeby się zalogować.</p></noscript>"
      "<p id=le role=alert></p><p><button id=lb>Wejdź</button></p>");
  if (resetOpen()) out("<p><a href=/nowe-haslo><b>Nadaj nowe hasło</b></a></p>");
  else out("<p class=m>Nie pamiętasz hasła? Przytrzymaj klawisz BOOT na panelu przez 10 s i odśwież tę stronę.</p>");
  out("</form><script>");
  out(AUTH_JS);
  out("lf.onsubmit=function(e){e.preventDefault();lb.disabled=true;lb.textContent='Sprawdzam...';fetch('/wyzwanie',{cache:'no-store'}).then(function(r){return r.text()}).then(function(t){"
      "var a=t.split('|');if(a.length!=2)throw 0;lf.w.value=a[1];lf.d.value=A.dowod(p.value,a[0]," + String(WEBAUTH_ITER) + ",a[1]);lf.submit()})"
      ".catch(function(){lb.disabled=false;lb.textContent='Wejdź';le.textContent='Panel nie odpowiada. Spróbuj ponownie.'})};"
      "onpageshow=function(){lb.disabled=false;lb.textContent='Wejdź'}</script>");
  pageEnd();
}

// Pierwsze uruchomienie: haslo (gdy go nie ma) i dane polaczenia - nic wiecej
static void pageSetup(const char *err) {
  pageBegin();
  out("<h1>Supla Watch - pierwsze uruchomienie</h1>");
  if (err) out(String("<div class=e role=alert>") + err + "</div>");
  if (configHasWifi() && loggedIn()) {
    bool wifi = WiFi.status() == WL_CONNECTED;
    out("<div class=c><h2>Stan połączenia</h2><table><tr><td>Wi-Fi<td>" + (wifi ? esc(WiFi.SSID()) + ", " + WiFi.localIP().toString() : String("brak połączenia")) +
        "<tr><td>Serwer SUPLA<td>" + esc(linkName()) + "</table><p class=m>Pozostałe ustawienia pojawią się po połączeniu z SUPLA. "
        "<a href=/>Odśwież</a> | <a href=/log>Dziennik</a></p></div>");
  }
  out("<form method=post action=/setup>");
  if (!cfg.webKey.length()) newPassFields("Hasło do tej strony");
  connectionFields(true);
  saveBtn("Zapisz i połącz");
  pageEnd();
}

static void pagePassOnly(const char *err) {   // panel juz skonfigurowany, ale bez hasla
  pageBegin();
  out("<h1>Supla Watch</h1>");
  if (err) out(String("<div class=e role=alert>") + err + "</div>");
  out("<form method=post action=/setup>");
  newPassFields("Nadaj hasło do tej strony");
  out("<p><button>Zapisz hasło</button></p></form>");
  pageEnd();
}

static void pageStatus() {
  pageBegin();
  out("<h1>Supla Watch</h1>");
  nav("/");
  bool wifi = WiFi.status() == WL_CONNECTED;
  out("<div class=c><h2>Połączenie</h2><table><tr><td>Wi-Fi<td>" + (wifi ? esc(WiFi.SSID()) + " (" + String(WiFi.RSSI()) + " dBm)" : String("brak połączenia")));
  out("<tr><td>Adres<td>" + (wifi ? WiFi.localIP() : WiFi.softAPIP()).toString() + "<tr><td>Serwer SUPLA<td>" + esc(linkName()) + "</table></div>");
  out("<div class=c><h2>Wybrane kanały</h2>");
  if (!cfg.chCount) out("<p>Nie wybrano jeszcze żadnych kanałów. <a href=/kanaly>Wybierz kanały</a></p>");
  else {
    out("<table>");
    for (int i = 0; i < cfg.chCount; i++) {
      SuplaUsed u;
      suplaUsedGet(i, u);
      out("<tr><td>" + esc(u.name) + "<td>" + esc(u.state[0] ? u.state : u.known ? "bez informacji o stanie" : "brak danych"));
    }
    out("</table>");
  }
  out("</div><div class=c><h2>Moduły</h2><table><tr><td>Głos<td>" + esc(voiceStatus()) + "<tr><td>Dźwięk<td>" + esc(audioStatus()) +
      "<tr><td>Wersja<td>" APP_VERSION "<tr><td>Wolna pamięć<td>" + String(ESP.getFreeHeap() / 1024) + " KB (największy blok " + String(ESP.getMaxAllocHeap() / 1024) + " KB)</table></div>");
  pageEnd();
}

static void handleRoot() {
  if (!cfg.webKey.length()) { if (cfg.setupDone) pagePassOnly(nullptr); else pageSetup(nullptr); return; }
  if (!loggedIn()) { pageLogin(nullptr); return; }
  if (!cfg.setupDone) { pageSetup(nullptr); return; }
  pageStatus();
}

static uint32_t loginBlockedUntil = 0;
static int loginFails = 0;

// Jednorazowe wyzwania do logowania, wazne 2 minuty
struct Challenge { char hex[33]; uint32_t at; };
static Challenge challenges[8];
static void handleChallenge() {
  if (!cfg.webKey.length()) { server.send(404, "text/plain", ""); return; }
  static int next = 0;
  Challenge &c = challenges[next];
  next = (next + 1) % 8;
  uint8_t r[16];
  esp_fill_random(r, sizeof(r));
  waHex(r, sizeof(r), c.hex);
  c.at = millis();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", cfg.webKey.substring(0, 32) + "|" + c.hex);
}
static bool takeChallenge(const String &w) {
  for (Challenge &c : challenges) {
    if (!c.hex[0] || w != c.hex) continue;
    bool fresh = millis() - c.at < 120000;
    c.hex[0] = 0;
    return fresh;
  }
  return false;
}

static void handleLogin() {
  if (!cfg.webKey.length()) { redirect("/"); return; }
  if (loginBlockedUntil && (int32_t)(loginBlockedUntil - millis()) <= 0) loginBlockedUntil = 0;
  if (loginBlockedUntil) { pageLogin("Za dużo prób. Poczekaj chwilę i spróbuj ponownie."); return; }
  if (!takeChallenge(server.arg("w"))) { pageLogin("Logowanie wygasło. Wpisz hasło jeszcze raz."); return; }
  if (!webauthCheck(cfg.webKey.c_str(), server.arg("w").c_str(), server.arg("d").c_str())) {
    if (++loginFails >= 5) { loginBlockedUntil = millis() + 30000; loginFails = 0; logf("strona: 5 blednych hasel, blokada na 30 s"); }
    pageLogin("Nieprawidłowe hasło.");
    return;
  }
  loginFails = 0;
  setSession();
  redirect("/");
}

static void handleNewPass() {
  if (!resetOpen()) { redirect("/"); return; }
  pageBegin();
  out("<h1>Nowe hasło do strony</h1>");
  if (!configHasSupla()) {
    out("<div class=e>Panel nie ma jeszcze danych SUPLA, więc nie da się potwierdzić, że to Twój panel. Przytrzymaj BOOT przez 20 s, żeby skasować ustawienia i zacząć od nowa.</div>");
    pageEnd();
    return;
  }
  out("<form method=post action=/nowe-haslo><div class=c><h2>Potwierdź, że to Twój panel</h2><p class=m>W SUPLA Cloud otwórz <b>Identyfikatory dostępu</b> i wybierz ten, z którego korzysta panel. "
      "<b>Numer</b> to ostatnia liczba w adresie tej strony: cloud.supla.org/access-identifiers/<b>1234</b>. <b>Hasło</b> jest w ramce Szczegóły, po kliknięciu ikony oka. "
      "Nie wpisuj numeru ani hasła lokalizacji lub aplikacji klienckiej, ani hasła do konta SUPLA.</p>"
      "<label for=ai>Numer identyfikatora dostępu</label><input id=ai name=ai inputmode=numeric pattern='[0-9]{1,9}' required autocomplete=off>"
      "<label for=ap>Hasło identyfikatora</label><input id=ap name=ap type=password maxlength=32 required autocomplete=off></div>");
  newPassFields("Nowe hasło");
  out("<p><button>Ustaw nowe hasło</button> <a href=/ style='margin-left:12px'>Anuluj</a></p></form>");
  pageEnd();
}

static void handleNewPassPost() {
  if (!resetOpen()) { redirect("/"); return; }
  String key = server.arg("ws") + server.arg("wk");
  const char *err = nullptr;
  if (server.arg("ws").length() != 32 || !webKeyOk(key)) err = "Nie udało się przygotować hasła. Odśwież stronę i spróbuj ponownie.";
  else if (suplaVerifyState() == SV_BUSY) err = "Trwa już sprawdzanie. Spróbuj za chwilę.";
  else if (!suplaVerifyStart(server.arg("ai").toInt(), server.arg("ap"))) err = "Podaj numer i hasło identyfikatora dostępu.";
  if (!err) {
    uint8_t r[16];
    char hex[33];
    esp_fill_random(r, sizeof(r));
    waHex(r, sizeof(r), hex);
    resetTicket = hex;
    resetKey = key;
    resetTries++;
  }
  pageBegin();
  out("<h1>Nowe hasło do strony</h1><div class=c><p id=s role=status>" + String(err ? err : "Sprawdzam w SUPLA, to potrwa kilka sekund...") + "</p><p id=b" + (err ? "" : " hidden") + "><a href=/nowe-haslo>Spróbuj ponownie</a></p></div>");
  if (!err) out("<script>var n=0;function t(){fetch('/nowe-haslo-stan?t=" + resetTicket + "',{cache:'no-store'}).then(function(r){return r.text()}).then(function(x){"
      "if(x=='0')throw 0;if(x=='1'){location.replace('/');return}s.textContent=x;b.hidden=false}).catch(function(){if(++n<60)setTimeout(t,1000);else{s.textContent='Panel nie odpowiada.';b.hidden=false}})}setTimeout(t,1500)</script>");
  pageEnd();
}

static void handleNewPassState() {
  String t = server.arg("t");
  server.sendHeader("Cache-Control", "no-store");
  if (!resetTicket.length() || !sameText(t, resetTicket)) { server.send(200, "text/plain; charset=utf-8", "Czas minął. Zacznij od nowa."); return; }
  SuplaVerify v = suplaVerifyState();
  if (v == SV_BUSY) { server.send(200, "text/plain", "0"); return; }
  bool open = resetOpen();
  resetTicket = "";
  if (v == SV_OK && open) {
    cfg.webKey = resetKey;
    resetUntil = 0;
    configSave();
    configDropOldPass();
    loginBlockedUntil = 0;
    logf("strona: nadano nowe haslo po potwierdzeniu w SUPLA");
    setSession();
    server.send(200, "text/plain", "1");
  } else {
    const char *m = v == SV_BAD ? "SUPLA odrzuciła te dane. Sprawdź, czy to numer i hasło identyfikatora dostępu, a nie lokalizacji lub aplikacji."
                  : v == SV_OTHER_ACCOUNT ? "Ten identyfikator jest z innego konta SUPLA niż panel."
                  : v == SV_DISABLED ? "Ten identyfikator dostępu jest wyłączony albo nieaktywny."
                  : "Nie udało się połączyć z SUPLA. Sprawdź internet i spróbuj ponownie.";
    if (v != SV_NET && resetTries >= 5) { resetUntil = 0; m = "Za dużo nieudanych prób. Przytrzymaj BOOT jeszcze raz."; }
    server.send(200, "text/plain; charset=utf-8", m);
  }
  resetKey = "";
}

static void handleLogout() {
  server.sendHeader("Set-Cookie", "sc=; Path=/; Max-Age=0");
  redirect("/");
}

static void readConnection() {
  String v = server.arg("ssid"); v.trim();
  if (v != cfg.wifiSsid) cfg.wifiPass = "";      // inna siec: stare haslo nie ma sensu
  cfg.wifiSsid = v;
  if (server.arg("wpass").length()) cfg.wifiPass = server.arg("wpass");
  v = server.arg("server"); v.trim();
  cfg.server = v;
  v = server.arg("email"); v.trim();
  cfg.email = v;
  if (server.hasArg("clearspass")) cfg.suplaPass = "";
  else if (server.arg("spass").length()) cfg.suplaPass = server.arg("spass");
}

// zwraca opis bledu albo nullptr
static const char *readNewPass() {
  String a = server.arg("ws") + server.arg("wk");
  if (server.arg("ws").length() != 32 || !webKeyOk(a)) return "Nie udało się zapisać hasła. Odśwież stronę i spróbuj ponownie.";
  cfg.webKey = a;
  configDropOldPass();
  return nullptr;
}

static void handleSetup() {
  bool fresh = !cfg.webKey.length();
  if (!fresh && !authOK()) return;
  if (fresh) {
    const char *err = readNewPass();
    if (err) {
      if (cfg.setupDone) { pagePassOnly(err); return; }
      pageSetup(err);
      return;
    }
    if (cfg.setupDone) {
      configSave();
      setSession();
      redirect("/");
      return;
    }
  }
  readConnection();
  configSave();
  logf("konfiguracja polaczenia zapisana, restart");
  setSession();
  restartPage("Panel uruchamia się ponownie i łączy z siecią <b>" + esc(cfg.wifiSsid) + "</b>. Połącz telefon z tą samą siecią i otwórz adres, "
              "który pokaże ekran panelu (także po przesunięciu palcem od góry w dół).", !portal);
}

// ---- Kanaly ----
static void channelRow(uint32_t id, const char *name, int func, const char *state, int used) {
  static const UsedChannel none;
  const UsedChannel &u = used >= 0 ? cfg.ch[used] : none;
  String n(id);
  ChanKind k = chanKind(func);
  out("<div class=c><label class=k style='margin:0'><input type=checkbox class=u name=u value=" + n + (used >= 0 ? " checked" : "") + "><span><b>" + esc(name) +
      "</b><br><span class=st>" + (func ? String(chanFuncName(func)) + ", " : String()) + "ID " + n + (state[0] ? ", " + esc(state) : String()) + "</span></span></label>");
  out("<fieldset style='border:0;padding:0;margin:0' id=f" + n + (used >= 0 ? ">" : " hidden disabled>"));
  if (k != CK_READONLY || func == 0) {
    out("<div class=two>");
    for (int j = 0; j < 2; j++) {
      ChanOp op = j ? OP_B : OP_A;
      String nm = String(j ? "b" : "a") + n;
      out("<div><label for=" + nm + ">Komenda głosowa " + String(j + 1) + ": " + chanOpLabel(func, op) + "</label><input class=v id=" + nm + " name=" + nm +
          " maxlength=60 value=\"" + esc(j ? u.phraseB : u.phraseA) + "\" placeholder=\"np. " + chanOpExample(func, op) + "\"></div>");
    }
    out("</div>");
  }
  out("<div class=two><div><label for=p" + n + ">Kolejność na liście</label><div class=num><input type=number min=1 max=99 id=p" + n + " name=p" + n + " value=" +
      (used >= 0 ? String(used + 1) : String("99")) + "><button type=button value=-1 aria-label='Zmniejsz numer'>▼</button><button type=button value=1 aria-label='Zwiększ numer'>▲</button></div></div>");
  out("</div>");
  // tylko tam, gdzie jest czujnik otwarcia albo dwustanowy; przy pomiarach (temperatura, wilgotnosc...) nie ma czego odwracac
  if (k == CK_GATE || k == CK_LOCK || (k == CK_READONLY && (chanSpeaks(func) || func == 0))) check("Odwróć logikę czujnika", ("i" + n).c_str(), u.invert);
  if (func == 40 || func == 45) out("<p class=m>Dotknięcie na ekranie panelu otwiera wykres temperatury.</p>");
  else if (func) {
    bool on = u.screen >= 0 ? u.screen > 0 : chanScreenDefault(func);
    out("<input type=hidden name=e" + n + " value=1><label class=k><input type=checkbox role=switch class=sw name=d" + n + " value=1" + (on ? " checked" : "") + "><span>" +
        (k == CK_READONLY ? "Podgląd na osobnym ekranie" : "Sterowanie na osobnym ekranie") + "<br><span class=st>" +
        (k == CK_READONLY ? "Dotknięcie kanału otwiera jego ekran" : "Włączone: dotknięcie otwiera ekran sterowania. Wyłączone: przytrzymanie 1 s od razu steruje") + "</span></span></label>");
  }
  if (chanWarns(func))
    out("<input type=hidden name=h" + n + " value=1><label class=k><input type=checkbox role=switch class=sw name=w" + n + " value=1" + (u.warn ? " checked" : "") + "><span>Ostrzegaj, gdy długo otwarte<br><span class=st>" +
        (k == CK_READONLY ? "" : "Wymaga czujnika otwarcia. ") + "Czas i sygnał ustawisz na stronie Ekran i dźwięk</span></span></label>");
  if (chanSpeaks(func) || func == 0) {
    out("<label class=k><input type=checkbox role=switch class=sw name=n" + n + " value=1" + (u.announce ? " checked" : "") + " data-say=" + n + "><span>Komunikat głosowy po zmianie stanu</span></label>");
    out("<div class=two id=say" + n + (u.announce ? ">" : " hidden>"));
    for (int j = 0; j < 2; j++) {
      char ex[136];
      announceText(func, name, j ? CE_ON : CE_OFF, j ? CE_OFF : CE_ON, ex, sizeof(ex));
      String nm = String(j ? "y" : "x") + n;
      out("<div><label for=" + nm + ">Treść: " + (k == CK_SWITCH || k == CK_HVAC ? (j ? "wyłączenie" : "włączenie") : (j ? "zamknięcie" : "otwarcie")) + "</label><input id=" + nm + " name=" + nm +
          " maxlength=90 value=\"" + esc(j ? u.sayOff : u.sayOn) + "\" placeholder=\"" + esc(ex) + "\"></div>");
    }
    out("</div>");
  }
  out("</fieldset></div>");
}

static void gateOptions(uint32_t cur) {
  out("<option value=0>-- brak --</option>");
  bool found = cur == 0;
  int n = suplaChannelCount();
  for (int i = 0; i < n; i++) {
    SuplaChanInfo c;
    if (!suplaChannelGet(i, c) || chanKind(c.func) != CK_GATE) continue;
    bool sel = (uint32_t)c.id == cur;
    found |= sel;
    out("<option value=" + String(c.id) + (sel ? " selected>" : ">") + esc(c.caption[0] ? c.caption : chanFuncName(c.func)) + "</option>");
  }
  if (!found) out("<option value=" + String(cur) + " selected>ID " + String(cur) + "</option>");
}

static void handleChannels() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageBegin();
  out("<h1>Kanały</h1>");
  nav("/kanaly");
  savedNote();
  int n = suplaChannelCount();
  out("<p class=m>Zaznacz kanały, które mają być na ekranie panelu (maksymalnie " + String(MAX_USED) + "). Wybrano: <b id=cnt>" + String(cfg.chCount) + "</b>. Puste pole komendy = komenda wyłączona. Kanały przypisane w SUPLA do innego kanału, na przykład czujnik bramy, nie są tu wymienione.</p>");
  if (!ttsReady()) out("<p class=m>Mówione komunikaty wymagają syntezy mowy - ustaw ją na stronie <a href=/glos>Głos</a>.</p>");
  if (!n) out("<div class=e>Lista kanałów pojawi się po połączeniu z SUPLA. Teraz widać tylko kanały wybrane wcześniej.</div>");
  if (n >= suplaChannelMax()) out("<div class=e>Panel pamięta najwyżej " + String(suplaChannelMax()) + " kanałów. Jeśli któregoś brakuje, ogranicz w SUPLA Cloud lokalizacje przypisane do identyfikatora dostępu panelu.</div>");
  out("<form method=post action=/save onsubmit='return ok()'><input type=hidden name=sec value=ch>");
  for (int i = 0; i < cfg.chCount; i++) {   // najpierw wybrane, w ich kolejnosci
    SuplaUsed u;
    suplaUsedGet(i, u);
    channelRow(cfg.ch[i].id, u.name, u.func, u.known ? u.state : "niewidoczny dla panelu", i);
  }
  for (int pass = 0; pass < 2; pass++)      // potem kanaly do sterowania, na koncu czujniki
    for (int i = 0; i < n; i++) {
      SuplaChanInfo c;
      if (!suplaChannelGet(i, c) || c.func == 0 || c.child) continue;   // czujnik bramy, termometr termostatu itp. widac przy kanale glownym
      if ((chanKind(c.func) == CK_READONLY) != (pass == 1)) continue;
      bool used = false;
      for (int j = 0; j < cfg.chCount; j++) used |= cfg.ch[j].id == (uint32_t)c.id;
      if (!used) channelRow(c.id, c.caption[0] ? c.caption : chanFuncName(c.func), c.func, c.state, -1);
    }
  out("<div class=c><h2>Otwórz obie bramy</h2><p class=m>Jedna komenda głosowa otwiera dwie bramy, drugą po ustawionym czasie.</p><div class=two><div><label for=both1>Pierwsza</label><select id=both1 name=both1>");
  gateOptions(cfg.bothFirst);
  out("</select></div><div><label for=both2>Druga</label><select id=both2 name=both2>");
  gateOptions(cfg.bothSecond);
  out("</select></div><div>");
  field("Komenda głosowa", "bothp", cfg.bothPhrase, "class=v maxlength=60 placeholder='np. otwórz bramy'");
  out("</div><div>");
  field("Druga brama po (s)", "gdelay", String(cfg.bothDelaySec), "min=0 max=600", "number");
  out("</div></div></div><p class=m>Komenda głosowa rusza bramę tylko wtedy, gdy czujnik pokazuje stan, z którego ma to sens: &bdquo;otwórz&rdquo; dla zamkniętej, &bdquo;zamknij&rdquo; dla otwartej. "
      "Brama bez czujnika albo częściowo otwarta nie reaguje na głos. Furtki, światła i rolety działają zawsze.</p>");
  saveBtns();
  out("<script>var U=[].slice.call(document.querySelectorAll('.u')),M=" + String(MAX_USED) + ";"
      "function cnt(){return U.filter(function(x){return x.checked}).length}"
      "U.forEach(function(x){x.onchange=function(){if(cnt()>M){x.checked=false;alert('Można wybrać najwyżej '+M+' kanałów.')}"
      "var f=document.getElementById('f'+x.value);f.hidden=f.disabled=!x.checked;document.getElementById('cnt').textContent=cnt()}});"
      "document.querySelectorAll('[data-say]').forEach(function(x){x.onchange=function(){document.getElementById('say'+x.dataset.say).hidden=!x.checked}});"
      "function ok(){var s={},d='';document.querySelectorAll('.v').forEach(function(i){if(i.closest('fieldset:disabled'))return;"
      "var t=i.value.trim().toLowerCase();if(t&&s[t])d=t;s[t]=1});"
      "return !d||confirm('Komenda \"'+d+'\" jest wpisana dwa razy i nie zadziała. Zapisać mimo to?')}</script>");
  pageEnd();
}

static void saveChannels() {
  struct Item { UsedChannel u; int pos; };
  static Item it[MAX_USED];
  int n = 0;
  for (int i = 0; i < server.args() && n < MAX_USED; i++) {
    if (server.argName(i) != "u") continue;
    uint32_t id = strtoul(server.arg(i).c_str(), nullptr, 10);
    bool dup = id == 0;
    for (int j = 0; j < n; j++) dup |= it[j].u.id == id;
    if (dup) continue;
    String s(id);
    UsedChannel &u = it[n].u;
    u.id = id;
    u.phraseA = server.arg("a" + s); u.phraseA.trim();
    u.phraseB = server.arg("b" + s); u.phraseB.trim();
    u.invert = server.hasArg("i" + s);
    u.screen = -1;
    if (server.hasArg("e" + s)) u.screen = server.hasArg("d" + s) ? 1 : 0;
    else for (int j = 0; j < cfg.chCount; j++) if (cfg.ch[j].id == id) u.screen = cfg.ch[j].screen;   // rodzaj kanalu nieznany: bez zmian
    u.warn = server.hasArg("w" + s);
    if (!server.hasArg("h" + s)) for (int j = 0; j < cfg.chCount; j++) if (cfg.ch[j].id == id) u.warn = cfg.ch[j].warn;
    u.announce = server.hasArg("n" + s);
    u.sayOn = server.arg("x" + s); u.sayOn.trim();
    u.sayOff = server.arg("y" + s); u.sayOff.trim();
    it[n].pos = server.arg("p" + s).toInt();
    n++;
  }
  for (int i = 1; i < n; i++)      // sortowanie stabilne wg pozycji
    for (int j = i; j > 0 && it[j].pos < it[j - 1].pos; j--) std::swap(it[j], it[j - 1]);
  for (int i = 0; i < n; i++) cfg.ch[i] = it[i].u;
  cfg.chCount = n;
  cfg.bothFirst = strtoul(server.arg("both1").c_str(), nullptr, 10);
  cfg.bothSecond = strtoul(server.arg("both2").c_str(), nullptr, 10);
  cfg.bothPhrase = server.arg("bothp"); cfg.bothPhrase.trim();
  cfg.bothDelaySec = constrain(server.arg("gdelay").toInt(), 0, 600);
}

// ---- Glos ----
static void handleVoice() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageBegin();
  out("<h1>Sterowanie głosem</h1>");
  nav("/glos");
  savedNote();
  out("<form method=post action=/save><input type=hidden name=sec value=voice><div class=c>");
  check("Włącz sterowanie głosem", "voice", cfg.voiceOn);
  check("Tryb testowy: rozpoznaje komendy i pokazuje je na ekranie, ale niczym nie steruje", "vtest", cfg.voiceTest);
  field("Słowo wywoławcze", "vwake", cfg.voiceWake, "maxlength=40 placeholder='np. OK Supla'");
  out("<p class=m>Mów: słowo wywoławcze i komenda, np. &bdquo;OK Supla, otwórz bramę&rdquo;. Komendy ustawiasz przy <a href=/kanaly>kanałach</a>.</p>"
      "<p class=m>Budzik i przypomnienia: &bdquo;OK Supla, obudź mnie jutro o siódmej&rdquo;, &bdquo;OK Supla, przypomnij za 20 minut o piekarniku&rdquo;, &bdquo;OK Supla, wyłącz budzik&rdquo;.</p><p class=m>Pogoda: &bdquo;OK Supla, jaka jest pogoda?&rdquo;, &bdquo;OK Supla, jaka będzie jutro pogoda?&rdquo;, także pojutrze albo w wybrany dzień tygodnia. Możesz podać inne miasto: &bdquo;OK Supla, jaka będzie jutro pogoda w Warszawie?&rdquo; Miejscowość ustawisz na stronie <a href=/ekran>Ekran i dźwięk</a>.</p><p class=m>"
      "Puste słowo wywoławcze nie jest zalecane, bo panel zareaguje na zwykłą rozmowę.</p></div>");
  out("<div class=c><h2>Rozpoznawanie mowy</h2><p class=m>Panel cały czas słucha mikrofonu, a po wykryciu mowy wysyła nagranie do Groq albo do Twojego serwera.</p>");
  secret("Klucz API Groq (console.groq.com)", "groqkey", cfg.groqKey.length() > 0);
  if (cfg.groqKey.length()) check("Usuń zapisany klucz Groq", "cleargroq", false);
  field("Własny serwer w sieci lokalnej (puste = Groq)", "sttu", cfg.sttUrl, "placeholder='np. http://192.168.8.50:8000' autocapitalize=off");
  secret("Hasło do własnego serwera (opcjonalne)", "sttt", cfg.sttToken.length() > 0);
  if (cfg.sttToken.length()) check("Usuń zapisane hasło serwera", "clearstt", false);
  out("</div><div class=c><h2>Mówione komunikaty</h2><label for=tts>Usługa syntezy mowy</label><select id=tts name=tts>");
  static const char *const prov[] = {"wyłączona", "Azure Speech", "ElevenLabs"};
  for (int i = 0; i < 3; i++) out("<option value=" + String(i) + (cfg.tts == i ? " selected>" : ">") + prov[i] + "</option>");
  out("</select><div id=t1>");
  secret("Klucz Azure Speech (KEY 1)", "azkey", cfg.azKey.length() > 0);
  field("Region zasobu", "azreg", cfg.azRegion, "maxlength=30 autocapitalize=off");
  out("<label for=azvoice>Głos</label><select id=azvoice name=azvoice>");
  static const char *const av[][2] = {{"pl-PL-ZofiaNeural", "Zofia"}, {"pl-PL-AgnieszkaNeural", "Agnieszka"}, {"pl-PL-MarekNeural", "Marek"}};
  for (auto &a : av) out(String("<option value=") + a[0] + (cfg.azVoice == a[0] ? " selected>" : ">") + a[1] + "</option>");
  out("</select></div><div id=t2>");
  secret("Klucz API ElevenLabs", "elkey", cfg.elKey.length() > 0);
  field("ID głosu", "elvoice", cfg.elVoice, "maxlength=40 autocapitalize=off");
  out("</div><div id=t0><label for=ttssd>Gdzie zapisywać nagrania</label><select id=ttssd name=ttssd>");
  out(String("<option value=0>pamięć urządzenia</option><option value=1") + (cfg.ttsSd ? " selected" : "") + ">karta SD (folder tts)</option></select>"
      "<p class=m>Gdy karty nie ma albo nie da się na niej zapisać, panel użyje pamięci urządzenia.</p>");
  out("</div><p class=m>Każde zdanie panel pobiera raz i zapisuje w pamięci, więc potem mówi także bez internetu. Do usługi trafiają nazwy kanałów i treść komunikatów. "
      "Komunikaty włączasz suwakiem przy <a href=/kanaly>kanale</a>.</p></div>");
  out("<div class=c><h2>Powitanie po ruchu rolety</h2><p class=m>Gdy wybrana roleta dojedzie do końca, panel powie np. &bdquo;Dzień dobry. Dziś mamy niedzielę, jest godzina 9:32. W Poznaniu jest słonecznie i jest 15 stopni Celsjusza.&rdquo; "
      "Podaje aktualny dzień, godzinę i pogodę dla miejscowości ze strony <a href=/ekran>Ekran i dźwięk</a>. Potrzebna jest synteza mowy.</p><label for=grch>Roleta</label><select id=grch name=grch><option value=0>wyłączone</option>");
  bool grFound = !cfg.greetChan;
  for (int i = 0, n = suplaChannelCount(); i < n; i++) {
    SuplaChanInfo c;
    if (!suplaChannelGet(i, c) || chanKind(c.func) != CK_SHUTTER) continue;
    bool sel = (uint32_t)c.id == cfg.greetChan;
    grFound |= sel;
    out("<option value=" + String((long)c.id) + (sel ? " selected>" : ">") + esc(c.caption[0] ? c.caption : chanFuncName(c.func)) + " (" + esc(c.state) + ")</option>");
  }
  if (!grFound) out("<option value=" + String((unsigned long)cfg.greetChan) + " selected>Kanał " + String((unsigned long)cfg.greetChan) + " (teraz niedostępny)</option>");
  out("</select><div id=gr1><label for=grwh>Kiedy</label><select id=grwh name=grwh>");
  static const char *const gw[] = {"gdy otworzy się całkowicie", "gdy zamknie się całkowicie", "w obu przypadkach"};
  for (int i = 0; i < 3; i++) out("<option value=" + String(i + 1) + (cfg.greetWhen == i + 1 ? " selected>" : ">") + gw[i] + "</option>");
  out("</select>");
  check("Tylko pierwszy raz w danym dniu", "gron", cfg.greetOnce);
  out("</div></div>");
  saveBtns();
  out("<div class=c><h2>Próba głosu</h2><p class=m>" + esc(audioStatus()) + "</p><form method=post action=/sound><button class=g name=c value=tts>Powiedz próbne zdanie</button> <button class=g name=c value=greet>Powiedz powitanie</button></form></div>"
      "<script>tts.onchange=function(){t0.hidden=tts.value==0;t1.hidden=tts.value!=1;t2.hidden=tts.value!=2};tts.onchange();grch.onchange=function(){gr1.hidden=grch.value==0};grch.onchange()</script>");
  pageEnd();
}

static String only(const String &in, const char *extra) {   // litery, cyfry i wskazane znaki - trafia do adresu i naglowkow HTTP
  String o;
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && strchr(extra, c))) o += c;
  }
  return o;
}

static void saveVoice() {
  String v;
  cfg.tts = constrain(server.arg("tts").toInt(), 0, 2);
  cfg.ttsSd = server.arg("ttssd") == "1";
  if (server.arg("azkey").length()) cfg.azKey = only(server.arg("azkey"), "");
  cfg.azRegion = only(server.arg("azreg"), "");
  cfg.azRegion.toLowerCase();
  cfg.azVoice = only(server.arg("azvoice"), "-");
  if (server.arg("elkey").length()) cfg.elKey = only(server.arg("elkey"), "_-");
  cfg.elVoice = only(server.arg("elvoice"), "");
  cfg.greetChan = strtoul(server.arg("grch").c_str(), nullptr, 10);
  cfg.greetWhen = constrain(server.arg("grwh").toInt(), 1, 3);
  cfg.greetOnce = server.hasArg("gron");
  cfg.voiceOn = server.hasArg("voice");
  cfg.voiceTest = server.hasArg("vtest");
  v = server.arg("vwake"); v.trim();
  cfg.voiceWake = v;
  v = server.arg("sttu"); v.trim();
  while (v.endsWith("/")) v.remove(v.length() - 1);
  cfg.sttUrl = v;
  if (server.hasArg("clearstt")) cfg.sttToken = "";
  else if (server.arg("sttt").length()) { v = server.arg("sttt"); v.trim(); cfg.sttToken = v; }
  if (server.hasArg("cleargroq")) cfg.groqKey = "";
  else if (server.arg("groqkey").length()) {
    v = server.arg("groqkey");
    v.trim();
    v.replace("\"", "");
    cfg.groqKey = v;
  }
}

// ---- Ekran i dzwiek ----
static String hm(int m) {
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", m / 60 % 24, m % 60);
  return String(b);
}

static void handleScreen() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageBegin();
  out("<h1>Ekran i dźwięk</h1>");
  nav("/ekran");
  savedNote();
  out("<form method=post action=/save><input type=hidden name=sec value=scr><div class=c><h2>Dotyk</h2>");
  check("Sterowanie dotykiem", "touch", cfg.touchAct);
  out("<p class=m>Po wyłączeniu ekran służy tylko do podglądu stanu i wykresów. Sposób sterowania (dotknięcie albo przytrzymanie) wybierasz przy każdym kanale.</p></div><div class=c><h2>Podświetlenie</h2><div class=two><div>");
  field("Jasność (10-100 %)", "bright", String(cfg.brightness), "min=10 max=100 required", "number");
  out("</div><div>");
  field("Jasność po przygaszeniu (0-100 %)", "diml", String(cfg.dimLevel), "min=0 max=100 required", "number");
  out("</div><div>");
  field("Przygaś po (s), 0 = nigdy", "dims", String(cfg.dimSec), "min=0 max=3600 required", "number");
  out("</div><div>");
  field("Wygaszacz po (s), 0 = tylko gestem", "savs", String(cfg.saverSec), "min=0 max=3600 required", "number");
  out("</div></div><p class=m>Pierwszy dotyk przygaszonego ekranu tylko go rozjaśnia. Wygaszacz pokazuje zegar i pogodę. Oba czasy liczą się od ostatniego dotknięcia. "
      "Wygaszacz wysuniesz też sam, przesuwając palcem po liście w prawo. Znika po dotknięciu, komunikacie i zmianie stanu kanału, ale nie przy zmianie temperatury.</p></div>"
      "<div class=c><h2>Temperatura na wygaszaczu</h2><label for=wxs0>Skąd pobierać</label><select id=wxs0 name=wxch>");
  out(String("<option value=0>Internet (Open-Meteo): temperatura i pogoda</option>"));
  bool wxFound = !cfg.wxChan;
  for (int i = 0, n = suplaChannelCount(); i < n; i++) {
    SuplaChanInfo c;
    if (!suplaChannelGet(i, c) || (c.func != 40 && c.func != 45)) continue;      // termometry, takze z pomiarem wilgotnosci
    bool sel = (uint32_t)c.id == cfg.wxChan;
    wxFound |= sel;
    out("<option value=" + String((long)c.id) + (sel ? " selected>" : ">") + "Czujnik: " + esc(c.caption[0] ? c.caption : chanFuncName(c.func)) + " (" + esc(c.state) + ")</option>");
  }
  if (!wxFound) out("<option value=" + String((unsigned long)cfg.wxChan) + " selected>Czujnik " + String((unsigned long)cfg.wxChan) + " (teraz niedostępny)</option>");
  out("</select><p class=m id=wxs1>Wygaszacz pokaże samą temperaturę i nazwę czujnika, bez opisu pogody i ikony. Z serwisem pogody panel połączy się tylko wtedy, gdy zapytasz o pogodę głosem.</p><div id=wxnet><label for=wxq>Miejscowość</label><div style='display:flex;gap:8px'><input id=wxq autocomplete=off placeholder='np. Kraków' value=\"" + esc(cfg.wxCity) + "\"><button type=button class=g id=wxs>Szukaj</button></div>"
      "<div id=wxr hidden><label for=wxl>Wybierz z listy</label><select id=wxl></select></div>"
      "<input type=hidden name=wxc value=\"" + esc(cfg.wxCity) + "\"><input type=hidden name=wxla value=" + String(cfg.wxLat) + "><input type=hidden name=wxlo value=" + String(cfg.wxLon) + "><p class=m id=wxm role=status>");
  WeatherData w;
  if (!cfg.wxCity.length()) out("Wpisz nazwę i naciśnij Szukaj. Puste pole = wygaszacz bez pogody.");
  else if (weatherGet(w)) {
    char t[12];
    weatherTemp(t, sizeof(t), w.temp10);
    out(esc(cfg.wxCity) + ", teraz: " + t + " °C, " + weatherText(w.code) + ".");
  }
  else out(*weatherError() ? "Nie udało się pobrać pogody: " + String(weatherError()) + ". Panel spróbuje ponownie." : String("Pobieram pogodę..."));
  out("</p>");
  field("Miejscowość w zdaniu", "wxin", cfg.wxIn, ("maxlength=60 placeholder='" + (cfg.wxCity.length() ? esc(cityIn(cfg.wxCity.c_str()).c_str()) : String("np. w Krakowie")) + "'").c_str());
  out("<p class=m>Tak panel powie, gdy zapytasz: &bdquo;OK Supla, jaka jest pogoda?&rdquo; Szary tekst to odmiana, którą panel ułożył sam. Wpisz własną tylko wtedy, gdy jest błędna.</p><p class=m>Dane: <a href=https://open-meteo.com target=_blank rel=noopener>Open-Meteo.com</a> (CC BY 4.0), miejscowości: GeoNames. Panel wysyła do serwisu tylko przybliżone położenie miejscowości.</p></div></div>"
      "<script>(function(){var g=function(i){return document.getElementById(i)},n=function(k){return document.querySelector('[name='+k+']')},L=[],q=g('wxq'),ok=q.value,z=g('wxs0');z.onchange=function(){g('wxs1').hidden=z.value=='0'};z.onchange();"
      "function set(c,a,o){n('wxc').value=c;n('wxla').value=a;n('wxlo').value=o;if(c!=ok){n('wxin').value='';n('wxin').placeholder='zapisz, a panel odmieni nazwę'}ok=c}"
      "function pick(){var r=L[g('wxl').value];q.value=r.name;set(r.name,Math.round(r.latitude*100),Math.round(r.longitude*100));g('wxm').textContent='Wybrano: '+r.name+'. Zapisz ustawienia.'}"
      "function find(){var t=q.value.trim();if(!t){set('',0,0);g('wxr').hidden=true;g('wxm').textContent='Bez pogody. Zapisz ustawienia.';return}g('wxm').textContent='Szukam...';"
      "fetch('https://geocoding-api.open-meteo.com/v1/search?count=8&language=pl&name='+encodeURIComponent(t)).then(function(r){return r.json()}).then(function(d){L=d.results||[];var s=g('wxl');s.textContent='';"
      "L.forEach(function(r,i){var o=document.createElement('option');o.value=i;o.textContent=[r.name,r.admin2,r.admin1,r.country].filter(Boolean).join(', ');s.appendChild(o)});g('wxr').hidden=!L.length;"
      "if(L.length)pick();else g('wxm').textContent='Nie znaleziono takiej miejscowości.'}).catch(function(){g('wxm').textContent='Nie udało się wyszukać. Sprawdź połączenie z internetem.'})}"
      "g('wxs').onclick=find;g('wxl').onchange=pick;q.onkeydown=function(e){if(e.key=='Enter'){e.preventDefault();find()}};"
      "q.form.addEventListener('submit',function(e){var t=q.value.trim();if(!t)set('',0,0);else if(t!=ok){e.preventDefault();g('wxm').textContent='Naciśnij Szukaj i wybierz miejscowość z listy.';q.focus()}})})()</script>");
  out("<div class=c><h2>Wykres temperatury</h2><label for=cdays>Pokazywany okres</label><select id=cdays name=cdays>");
  static const int cd[] = {1, 7, 30};
  static const char *const cn[] = {"24 godziny", "7 dni", "30 dni"};
  for (int i = 0; i < 3; i++) out("<option value=" + String(cd[i]) + (cfg.chartDays == cd[i] ? " selected>" : ">") + cn[i] + "</option>");
  out("</select><p class=m>Dotknięcie wykresu na panelu przełącza okres na chwilę. Historia pochodzi z SUPLA Cloud, a gdy jest niedostępna - z własnego zapisu panelu.</p></div><div class=c><h2>Dźwięk</h2>");
  check("Komunikaty i sygnały dźwiękowe", "snd", cfg.soundOn);
  field("Głośność (0-100)", "vol", String(cfg.volume), "min=0 max=100 required", "number");
  out("</div><div class=c><h2>Ostrzeżenie o otwarciu</h2><p class=m>Gdy brama, furtka, drzwi lub okno są otwarte dłużej niż ustawiony czas, panel pokazuje ostrzeżenie i co minutę gra sygnał, "
      "aż do zamknięcia albo naciśnięcia klawisza Wycisz. Włączasz je przy <a href=/kanaly>kanale</a>.</p><div class=two><div>");
  field("Ostrzegaj po (min)", "wmin", String(cfg.warnMin), "min=1 max=120 required", "number");
  out("</div><div><label for=wsnd>Sygnał</label><div style='display:flex;gap:8px'><select id=wsnd name=wsnd>");
  static const char *const sn[] = {"gong", "piski", "syrena"};
  for (int i = 0; i < 3; i++) out("<option value=" + String(i) + (cfg.warnSound == i ? " selected>" : ">") + sn[i] + "</option>");
  out("</select><button type=button class=g id=wplay>Odtwórz</button></div></div></div>");
  check("Cisza nocna: tylko ostrzeżenie na ekranie, bez dźwięku", "wq", cfg.warnQuiet);
  out("<div class=two id=wqt0><div>");
  field("Od", "wqf", hm(cfg.warnFrom), "required", "time");
  out("</div><div>");
  field("Do", "wqt", hm(cfg.warnTo), "required", "time");
  out("</div></div><p class=m id=wmsg role=status>&bdquo;Odtwórz&rdquo; gra na panelu wybrany sygnał z zapisaną głośnością.</p></div>");
  saveBtns();
  out("<script>(function(){var g=function(i){return document.getElementById(i)},q=document.querySelector('[name=wq]');q.onchange=function(){g('wqt0').hidden=!q.checked};q.onchange();"
      "g('wplay').onclick=function(){fetch('/sound',{method:'POST',redirect:'manual',body:new URLSearchParams({c:'w'+g('wsnd').value})}).then(function(r){"
      "if(r.status>=400)throw 0;g('wmsg').textContent=" + String(cfg.soundOn ? "'Panel odtwarza sygnał.'" : "'Dźwięki panelu są wyłączone. Włącz je wyżej i zapisz.'") + "}).catch(function(){g('wmsg').textContent='Nie udało się połączyć z panelem.'})}})()</script>");
  out("<div class=c><h2>Sprawdzenie dźwięku</h2><p class=m>" + esc(audioStatus()) + "</p><form method=post action=/sound style='display:flex;gap:8px;flex-wrap:wrap'>"
      "<button class=g name=c value=play>Odtwórz sygnał</button><button class=g name=c value=sd>Zamontuj kartę SD ponownie</button></form></div>");
  pageEnd();
}

static int parseHm(const String &s, int def) {
  int h, m;
  return sscanf(s.c_str(), "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60 ? h * 60 + m : def;
}

static void saveScreen() {
  cfg.warnMin = constrain(server.arg("wmin").toInt(), 1, 120);
  cfg.warnSound = constrain(server.arg("wsnd").toInt(), 0, 2);
  cfg.warnQuiet = server.hasArg("wq");
  cfg.warnFrom = parseHm(server.arg("wqf"), cfg.warnFrom);
  cfg.warnTo = parseHm(server.arg("wqt"), cfg.warnTo);
  int days = server.arg("cdays").toInt();
  cfg.chartDays = days == 1 || days == 30 ? days : 7;
  cfg.saverSec = constrain(server.arg("savs").toInt(), 0, 3600);
  String city = server.arg("wxc");
  city.trim();
  if (city.length() > 60) city = city.substring(0, 60);
  cfg.wxCity = city;
  String in = server.arg("wxin");
  in.trim();
  cfg.wxIn = in.length() > 80 ? String() : in;
  cfg.wxLat = constrain(server.arg("wxla").toInt(), -9000, 9000);
  cfg.wxLon = constrain(server.arg("wxlo").toInt(), -18000, 18000);
  if (server.hasArg("wxch")) cfg.wxChan = strtoul(server.arg("wxch").c_str(), nullptr, 10);
  cfg.touchAct = server.hasArg("touch");
  cfg.brightness = constrain(server.arg("bright").toInt(), 10, 100);
  cfg.dimLevel = constrain(server.arg("diml").toInt(), 0, 100);
  cfg.dimSec = constrain(server.arg("dims").toInt(), 0, 3600);
  cfg.soundOn = server.hasArg("snd");
  cfg.volume = constrain(server.arg("vol").toInt(), 0, 100);
}

static void savePrinters() {
  String pa = server.arg("prad");
  pa.trim();
  cfg.prAddr = pa.length() > 80 ? String() : pa;      // tak, jak wpisano; zly adres strona pokazuje z uwaga
  cfg.prShow = constrain(server.arg("prsh").toInt(), 0, 2);
  cfg.prSaver = server.hasArg("prsv");
  cfg.prAlert = server.hasArg("pral");
}

static void handleSound() {
  if (!authOK()) return;
  if (server.arg("c") == "tts") {
    audioSayNow("Synteza mowy działa. Tak będą brzmiały komunikaty panelu.");
    redirect("/glos");
    return;
  }
  if (server.arg("c") == "greet") {
    weatherAsk(WQ_GREET);
    redirect("/glos");
    return;
  }
  if (server.arg("c")[0] == 'w') {     // proba sygnalu ostrzezenia: w0, w1, w2
    audioWarnStop();
    audioWarn(constrain(server.arg("c").substring(1).toInt(), 0, 2), constrain(server.arg("v").toInt(), 0, 100));
  } else if (server.arg("c") == "sd") audioRemount();
  else audioBeep(1200);
  redirect("/ekran");
}

// ---- Budzik i przypomnienia ----
static void signalSelect(const char *label, const char *name, int val) {
  static const char *const sn[] = {"gong", "piski", "syrena"};
  out(String("<label for=") + name + ">" + label + "</label><div style='display:flex;gap:8px'><select id=" + name + " name=" + name + ">");
  for (int i = 0; i < 3; i++) out("<option value=" + String(i) + (val == i ? " selected>" : ">") + sn[i] + "</option>");
  out(String("</select><button type=button class='g pl' data-s=") + name + ">Odtwórz</button></div>");
}

static void handleAlarms() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  static const char *const dn[] = {"pn", "wt", "śr", "cz", "pt", "so", "nd"};
  time_t now;
  bool clock = alarmsClock(now);
  int e = server.hasArg("e") ? server.arg("e").toInt() : -1;
  if (e >= alarms.n) e = -1;
  Alarm a = {};
  a.on = true; a.minute = 7 * 60;
  if (e >= 0) a = alarms.a[e];
  pageBegin();
  out("<h1>Budzik i przypomnienia</h1>");
  nav("/budzik");
  savedNote();
  switch (server.arg("x").toInt()) {
    case 1: out("<div class=e role=alert>Panel nie zna jeszcze godziny. Poczekaj, aż połączy się z internetem.</div>"); break;
    case 2: out("<div class=e role=alert>Ten termin już minął. Wybierz późniejszy.</div>"); break;
    case 3: out("<div class=e role=alert>Wpisz treść przypomnienia.</div>"); break;
    case 4: out("<div class=e role=alert>Lista jest pełna (10 pozycji). Usuń coś, aby dodać nowe.</div>"); break;
    case 5: out("<div class=e role=alert>Podaj godzinę.</div>"); break;
  }
  if (!alarms.n) out("<div class=c><p class=m>Nic nie jest jeszcze ustawione.</p></div>");
  for (int i = 0; i < alarms.n; i++) {
    const Alarm &x = alarms.a[i];
    char d[40], when[48] = "";
    alarmDays(x, d, sizeof(d));
    time_t nx = x.snooze ? x.snooze : x.next;
    if (x.on && nx && clock) {
      struct tm t;
      localtime_r(&nx, &t);
      snprintf(when, sizeof(when), ", %s: %s %d:%02d", x.snooze ? "drzemka do" : "najbliższy raz", dn[(t.tm_wday + 6) % 7], t.tm_hour, t.tm_min);
    }
    out("<form class=c method=post action=/budzik><input type=hidden name=i value=" + String(i) + "><b style='font-size:1.3em'>" + hm(x.minute) + "</b> " + esc(x.text) +
        "<br><span class=st>" + (x.reminder ? "Przypomnienie, " : "Budzik, ") + d + (x.on ? when : ", wyłączone") +
        "</span><p style='display:flex;gap:8px;flex-wrap:wrap;margin-bottom:0'><button class=g name=a value=tog>" + (x.on ? "Wyłącz" : "Włącz") + "</button>"
        "<button class=g type=button onclick=\"location='/budzik?e=" + String(i) + "#f'\">Zmień</button><button class=g name=a value=del>Usuń</button></p></form>");
  }
  out(String("<form class=c id=f method=post action=/budzik><h2>") + (e >= 0 ? "Zmień" : "Dodaj") + "</h2><input type=hidden name=a value=save><input type=hidden name=i value=" + String(e) + "><div class=two><div><label for=rem>Rodzaj</label><select id=rem name=rem><option value=0>Budzik</option><option value=1" +
      (a.reminder ? " selected" : "") + ">Przypomnienie</option></select></div><div>");
  field("Godzina", "time", hm(a.minute), "required", "time");
  out("</div></div><label id=dl>Powtarzaj w dni</label><div role=group aria-labelledby=dl style='display:flex;gap:6px 14px;flex-wrap:wrap'>");
  for (int i = 0; i < 7; i++) out(String("<label class=k style='margin:4px 0'><input type=checkbox class=dy name=d") + String(i) + " value=1" + (a.days >> i & 1 ? " checked" : "") + "><span>" + dn[i] + "</span></label>");
  char iso[12] = "";
  if (e >= 0 && !a.days && a.date) snprintf(iso, sizeof(iso), "%04u-%02u-%02u", (unsigned)(a.date / 10000), (unsigned)(a.date / 100 % 100), (unsigned)(a.date % 100));
  out("</div><div id=dd>");
  field("Dzień (puste = najbliższy raz)", "date", iso, "", "date");
  out("</div>");
  field("Treść", "text", a.text, "maxlength=60 placeholder='np. Wyłącz piekarnik'");
  out("<p class=m>Bez zaznaczonych dni zadziała raz. Z włączoną syntezą mowy panel odczyta treść na głos.</p><p style='display:flex;gap:8px;flex-wrap:wrap'><button>Zapisz</button>" +
      String(e >= 0 ? "<button type=button class=g onclick=\"location='/budzik'\">Anuluj</button>" : "") + "</p></form>");
  out("<form class=c method=post action=/budzik><h2>Dźwięk i drzemka</h2><input type=hidden name=a value=set><div class=two><div>");
  signalSelect("Sygnał budzika", "also", cfg.alSound);
  out("</div><div>");
  signalSelect("Sygnał przypomnienia", "rmso", cfg.rmSound);
  out("</div><div>");
  field("Głośność (10-100)", "alvo", String(cfg.alVol), "min=10 max=100 required", "number");
  out("</div><div>");
  field("Drzemka (min)", "alsn", String(cfg.alSnooze), "min=1 max=60 required", "number");
  out("</div></div><p class=m id=am role=status>Budzik i przypomnienia mają własną głośność i działają także przy wyłączonych dźwiękach i w czasie ciszy nocnej. Budzik dzwoni najwyżej 10 minut, przypomnienie odzywa się 5 razy co minutę.</p><p><button>Zapisz</button></p></form>"
      "<p class=m>Panel musi znać godzinę, a bierze ją z internetu. Po zaniku prądu budzik zadziała dopiero po połączeniu z siecią.</p>"
      "<script>(function(){var g=function(i){return document.getElementById(i)},y=document.querySelectorAll('.dy');function u(){g('dd').hidden=[].some.call(y,function(c){return c.checked});g('text').required=g('rem').value==1}"
      "[].forEach.call(y,function(c){c.onchange=u});g('rem').onchange=u;u();[].forEach.call(document.querySelectorAll('.pl'),function(b){b.onclick=function(){"
      "fetch('/sound',{method:'POST',redirect:'manual',body:new URLSearchParams({c:'w'+g(b.dataset.s).value,v:g('alvo').value})}).then(function(r){if(r.status>=400)throw 0;g('am').textContent='Panel odtwarza sygnał.'})"
      ".catch(function(){g('am').textContent='Nie udało się połączyć z panelem.'})}})})()</script>");
  pageEnd();
}

static void handleAlarmPost() {
  if (!authOK()) return;
  String act = server.arg("a");
  int i = server.arg("i").toInt();
  time_t now;
  bool clock = alarmsClock(now);
  if (act == "set") {
    cfg.alSound = constrain(server.arg("also").toInt(), 0, 2);
    cfg.rmSound = constrain(server.arg("rmso").toInt(), 0, 2);
    cfg.alVol = constrain(server.arg("alvo").toInt(), 10, 100);
    cfg.alSnooze = constrain(server.arg("alsn").toInt(), 1, 60);
    configSave();
  } else if (act == "del") alarms.remove(i);
  else if (!clock) { redirect("/budzik?x=1"); return; }
  else if (act == "tog") alarms.toggle(i, now);
  else if (act == "save") {
    Alarm a = {};
    a.on = true;
    a.reminder = server.arg("rem") == "1";
    int m = parseHm(server.arg("time"), -1);
    if (m < 0) { redirect("/budzik?x=5"); return; }
    a.minute = m;
    for (int d = 0; d < 7; d++) if (server.hasArg("d" + String(d))) a.days |= 1 << d;
    String t = server.arg("text");
    for (size_t k = 0; k < t.length(); k++) if ((uint8_t)t[k] < 0x20) t.setCharAt(k, ' ');
    t.trim();
    size_t len = t.length() < sizeof(a.text) - 1 ? t.length() : sizeof(a.text) - 1;
    while (len < t.length() && len && ((uint8_t)t[len] & 0xC0) == 0x80) len--;     // nie tnij w srodku litery
    memcpy(a.text, t.c_str(), len);
    if (a.reminder && !len) { redirect("/budzik?x=3"); return; }
    int y, mo, d;
    if (!a.days) {
      if (sscanf(server.arg("date").c_str(), "%d-%d-%d", &y, &mo, &d) == 3 && y > 2000 && y < 2100 && mo >= 1 && mo <= 12 && d >= 1 && d <= 31) {
        a.date = y * 10000u + mo * 100 + d;
        if (alarmNext(a.minute, 0, a.date, now) <= now) { redirect("/budzik?x=2"); return; }
      } else a.date = alarmPickDate(a.minute, now);
    }
    if (alarms.set(i < 0 || i >= alarms.n ? -1 : i, a, now) < 0) { redirect("/budzik?x=4"); return; }
    char s[136];
    alarmSpeech(a, s, sizeof(s));
    if (s[0] && ttsReady()) audioPrepare(s);           // zdanie pobrane od razu, zeby bylo gotowe na czas
  }
  redirect("/budzik?ok=1");
}

// ---- Polaczenie ----
// POST: zacznij odczyt drukarek, zwraca numer ostatniego
static void handlePrinterStart() {
  if (!authOK()) return;
  if (printerCount()) server.send(200, "text/plain", String((unsigned long)printerCheckStart()));
  else server.send(409, "text/plain", "");
}
// GET ?n=numer: "0", dopoki nie ma nowszego wyniku, potem jego opis
static void handlePrinterCheck() {
  if (!authOK()) return;
  server.sendHeader("Cache-Control", "no-store");
  PrCheck c = printerCheck();
  if (c.seq == strtoul(server.arg("n").c_str(), nullptr, 10)) { server.send(200, "text/plain", "0"); return; }
  String s = "<p class=m>Adres panelu: " + WiFi.localIP().toString() + "</p>";
  char t[320];
  for (int i = 0; i < 3; i++) {
    int ok = printerStep(c, i, t, sizeof(t));
    if (ok >= 0) s += String(ok ? "<p>✅ " : "<p>❌ ") + esc(t) + "</p>";
  }
  PrinterData p;
  if (c.printers > 0) for (int i = 0; printerGet(i, p); i++) s += "<p class=m>" + esc(p.name) + (p.state == PS_OFFLINE ? ": wyłączona lub bez łączności z menedżerem</p>" : ": włączona</p>");
  server.send(200, "text/html; charset=utf-8", s);
}

static void handleNet() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageBegin();
  out("<h1>Połączenie</h1>");
  nav("/siec");
  savedNote();
  out("<form method=post action=/save><input type=hidden name=sec value=net>");
  connectionFields(false);
  out("<p class=m>Zmiana sieci lub serwera wymaga ponownego uruchomienia.</p>");
  saveBtn("Zapisz i uruchom ponownie");
  out("<form method=post action=/save><input type=hidden name=sec value=pr><div class=c><h2>Drukarki 3D</h2>");
  field("Adres Bambu Lab Menager", "prad", cfg.prAddr, "maxlength=80 inputmode=url placeholder='np. 192.168.1.10:8088'");
  out("<p class=m>Wpisz lokalny adres IP komputera z menedżerem, np. 192.168.1.10:8088 (bez portu: 8088). Nazwa domeny i adres z internetu nie zadziałają. Panel odczytuje drukarki co 10 s, także bez internetu. Drukarka pojawi się na początku listy, a dotknięcie otworzy ekran wydruku. Puste pole wyłącza drukarki.");
  PrinterAddr pa;
  if (cfg.prAddr.length() && !printerAddr(cfg.prAddr.c_str(), pa)) out(" <b>To nie jest lokalny adres IP, więc drukarki są wyłączone. Popraw adres i zapisz.</b>");
  else if (printerCount()) {
    PrinterData p;
    if (*printerError()) out(" Teraz: " + esc(printerError()) + ".");
    else if (!printerGet(0, p)) out(" Teraz: łączenie. Odśwież stronę za chwilę.");
    else {
      out(" Połączono: ");
      for (int i = 0; printerGet(i, p); i++) out(String(i ? ", " : "") + esc(p.name));
      out(".");
    }
  }
  out("</p>");
  if (printerCount()) {
    out("<p><button type=button class=g id=prt>Sprawdź odczyt</button></p><div id=prr role=status></div>"
        "<script>(function(){var b=document.getElementById('prt'),r=document.getElementById('prr'),a=document.getElementById('prad');"
        "function t(x){if(!x.ok)throw 0;return x.text()}function f(){r.textContent='Panel nie podał wyniku. Spróbuj jeszcze raz.';b.disabled=false}"
        "b.onclick=function(){if(a.value.trim()!=a.defaultValue){r.textContent='Najpierw zapisz zmieniony adres.';return}b.disabled=true;r.textContent='Sprawdzam, to może potrwać do pół minuty...';"
        "fetch('/prcheck',{method:'POST',redirect:'manual'}).then(t).then(function(n){var i=0;(function p(){fetch('/prcheck?n='+n,{cache:'no-store',redirect:'manual'}).then(t).then(function(x){"
        "if(x=='0'){if(++i>60)throw 0;setTimeout(p,700);return}r.innerHTML=x;b.disabled=false}).catch(f)})()}).catch(f)}})()</script>");
  }
  out("<label for=prsh>Karta drukarki na liście</label><select id=prsh name=prsh>");
  static const char *const ps[] = {"zawsze", "gdy drukarka jest włączona", "tylko podczas druku"};
  for (int i = 0; i < 3; i++) out("<option value=" + String(i) + (cfg.prShow == i ? " selected>" : ">") + ps[i] + "</option>");
  out("</select>");
  check("Postęp wydruku na wygaszaczu zamiast pogody", "prsv", cfg.prSaver);
  check("Powiadomienie o końcu wydruku i problemach", "pral", cfg.prAlert);
  out("<p class=m>W czasie ciszy nocnej powiadomienie pokazuje się tylko na ekranie.</p></div>");
  saveBtn("Zapisz drukarki");
  pageEnd();
}

// ---- System ----
static void pageSystem(const char *err) {
  pageBegin();
  out("<h1>System</h1>");
  nav("/system");
  if (err) out(String("<div class=e role=alert>") + err + "</div>");
  out("<form method=post action=/pass>");
  newPassFields("Zmień hasło");
  out("<p><button>Zmień hasło</button></p></form>");
  out("<div class=c><h2>Diagnostyka</h2><p><a href=/log>Dziennik zdarzeń</a> | <a href=/nettest>Test sieci</a> (do 30 s)</p></div>");
  out("<div class=c><h2>Panel</h2><div style='display:flex;gap:8px;flex-wrap:wrap'><form method=post action=/logout><button class=g>Wyloguj</button></form>"
      "<form method=post action=/reboot><button class=g>Uruchom ponownie</button></form>"
      "<form method=post action=/reset onsubmit=\"return confirm('Usunąć wszystkie ustawienia, także Wi-Fi i kanały?')\"><button class=d>Usuń konfigurację</button></form></div></div>");
  pageEnd();
}
static void handleSystem() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageSystem(nullptr);
}

// ---- Aktualizacja ----
static void handleUpdatePage() {
  if (!authOK()) return;
  if (!cfg.setupDone) { redirect("/"); return; }
  pageBegin();
  out("<h1>Aktualizacja</h1>");
  nav("/aktualizacja");
  if (server.hasArg("v")) {     // powrot po wgraniu: czy dziala ta wersja, ktora wyslano
    if (server.arg("v") == APP_VERSION) out("<div class=ok role=status>Aktualizacja zakończona, działa wersja " APP_VERSION ". Nie odłączaj zasilania jeszcze przez pół minuty.</div>");
    else out("<div class=e role=alert>Nowa wersja nie uruchomiła się poprawnie. Działa poprzednia: " APP_VERSION ".</div>");
  }
  out("<div class=c><table><tr><td>Zainstalowana wersja<td><b id=ver>" APP_VERSION "</b><tr><td>Zbudowana<td>" __DATE__ " " __TIME__ "</table></div>");
  out("<div class=c><h2>Z internetu</h2><p id=us role=status></p><p><button id=ub>Sprawdź</button></p>"
      "<div id=up hidden style='text-align:center'><progress id=uq max=100 value=0 aria-label=Postęp style='display:block;width:100%;height:14px;accent-color:var(--ac)'></progress><b id=un style='display:block;margin-top:6px;font-size:1.2em'>0%</b></div>"
      "<p class=h>Źródło: <a href='https://github.com/" UPDATE_URL "/releases' target=_blank rel=noopener>github.com/" UPDATE_URL "</a></p></div>");
  out("<form class=c id=uf><h2>Z pliku</h2><label for=fw>Plik .bin</label><input type=file id=fw accept=.bin required>"
      "<p class=m>Ustawienia, nagrania i historia temperatury zostają. Nie wyłączaj zasilania w trakcie i przez pół minuty po ponownym uruchomieniu.</p>"
      "<p><button id=go>Aktualizuj</button></p><div id=pr hidden style='text-align:center'><progress id=pb max=100 value=0 aria-label=Postęp style='display:block;width:100%;height:14px;accent-color:var(--ac)'></progress><b id=pt style='display:block;margin-top:6px;font-size:1.2em'>0%</b></div>"
      "<p id=ms role=status style='text-align:center'></p></form>"
      "<p class=m>Panel przyjmie tylko program Supla Watch dla tej płytki. Jeśli nowa wersja nie uruchomi się poprawnie, wróci poprzednia.</p>");
  out(String("<p class=m id=cz></p><script>") + WAIT_JS);
  // stan: liczba|wersja|komunikat|procent
  out(";function st(){fetch('/updstate',{cache:'no-store'}).then(function(r){return r.text()}).then(function(t){var a=t.split('|'),s=+a[0];"
      "us.className=s==6?'e':s==3||s==5?'ok':'';us.textContent=['Sprawdź, czy jest nowsza wersja.','Sprawdzam...','Masz najnowszą wersję.','Dostępna jest nowa wersja '+a[1]+'.','Pobieram wersję '+a[1]+'...','Wersja '+a[1]+' wgrana. Panel uruchamia się ponownie, strona odświeży się sama.',a[2]][s];"
      "ub.textContent=s==3?'Aktualizuj':'Sprawdź';ub.dataset.i=s==3?1:0;ub.hidden=s==4||s==5;ub.disabled=s==1;up.hidden=s!=4&&s!=5;uq.value=a[3];un.textContent=a[3]+'%';"
      "if(s==5||(s==4&&a[3]==100)){wroc('/aktualizacja?v='+a[1])}else if(s==1||s==4)setTimeout(st,700)}).catch(function(){if(!up.hidden)wroc('/aktualizacja?v='+(us.textContent.match(/[0-9.]+[0-9]/)||[''])[0]);else setTimeout(st,2000)})}"
      "ub.onclick=function(){fetch(ub.dataset.i==1?'/updinstall':'/updcheck',{method:'POST'}).then(st)};st()");
  out(";uf.onsubmit=function(e){e.preventDefault();var f=fw.files[0],x=new XMLHttpRequest(),done=0;go.disabled=true;pr.hidden=false;pb.value=0;pt.textContent='0%';ms.className='';ms.textContent='Wysyłam...';"
      "x.upload.onprogress=function(e){var p=Math.floor(100*e.loaded/e.total);pb.value=p;pt.textContent=p+'%';ms.textContent=p<100?'Wysyłam...':'Sprawdzam plik...'};"
      "function bad(t){go.disabled=false;pr.hidden=true;ms.className='e';ms.textContent=t}"
      "x.onload=function(){if(x.status!=200){bad(x.responseText||'Błąd '+x.status);return}done=1;ms.className='ok';ms.textContent='Wersja '+x.responseText+' wgrana. Panel uruchamia się ponownie, strona odświeży się sama.';"
      "wroc('/aktualizacja?v='+encodeURIComponent(x.responseText))};"
      "x.onerror=function(){if(!done)bad('Połączenie przerwane. Spróbuj ponownie.')};"
      "x.open('POST','/update');x.setRequestHeader('Content-Type','application/octet-stream');x.send(f)}</script>");
  pageEnd();
}

static void handleUpdState() {
  if (!loggedIn()) { server.send(403, "text/plain", ""); return; }
  String m = updaterMessage();
  m.replace("|", " ");
  server.send(200, "text/plain; charset=utf-8", String((int)updaterState()) + "|" + updaterVersion() + "|" + m + "|" + String(updaterPercent()));
}
static void handleUpdCheck() { if (!authOK()) return; updaterCheck(); server.send(200, "text/plain", ""); }
static void handleUpdInstall() { if (!authOK()) return; updaterInstall(); server.send(200, "text/plain", ""); }
static bool updAuth = false;
static void handleUpdateData() {      // kolejne porcje pliku
  HTTPRaw &u = server.raw();
  if (u.status == RAW_START) {
    updAuth = loggedIn() && !otaActive() && updaterState() != UP_DOWNLOADING;   // bez sesji nic nie zapisujemy
    if (updAuth) otaBegin((uint32_t)server.clientContentLength());
  } else if (!updAuth) return;
  else if (u.status == RAW_WRITE) otaWrite(u.buf, u.currentSize);
  else if (u.status == RAW_ABORTED) { updAuth = false; otaAbort("Połączenie przerwane."); }
}
static void handleUpdateDone() {
  if (!updAuth) { server.send(403, "text/plain; charset=utf-8", loggedIn() ? "Trwa inna aktualizacja." : "Zaloguj się ponownie."); return; }
  updAuth = false;
  if (!otaEnd()) { server.send(400, "text/plain; charset=utf-8", otaError().length() ? otaError() : String("Nie otrzymano pliku.")); return; }
  server.send(200, "text/plain; charset=utf-8", otaVersion());
  uiUpdate(100);
  delay(1000);
  ESP.restart();
}

static void handlePass() {
  if (!authOK()) return;
  const char *err = readNewPass();
  if (err) { pageSystem(err); return; }
  configSave();
  setSession();
  redirect("/");
}

static void handleSave() {
  if (!authOK()) return;
  String sec = server.arg("sec");
  const char *back = nullptr;
  bool list = sec == "ch", light = false;       // list = moze zmienic sie lista na ekranie, light = zmieniono jasnosc
  {
    CfgLock lock;
    if (sec == "ch") { saveChannels(); back = "/kanaly?ok=1"; }
    else if (sec == "voice") { saveVoice(); back = "/glos?ok=1"; }
    else if (sec == "scr") {
      bool touch = cfg.touchAct;
      int bright = cfg.brightness, dim = cfg.dimLevel;
      saveScreen();
      list = touch != cfg.touchAct;
      light = bright != cfg.brightness || dim != cfg.dimLevel;
      back = "/ekran?ok=1";
    }
    else if (sec == "pr") { savePrinters(); back = "/siec?ok=1"; }
    else if (sec == "net") readConnection();
    else { redirect("/"); return; }
    if (back) cfgGen = cfgGen + 1;
  }
  configSave();
  if (!back || server.hasArg("rb")) {
    logf("konfiguracja zapisana (%s), restart", sec.c_str());
    restartPage("Panel uruchamia się ponownie z nowymi ustawieniami.", true);
    return;
  }
  logf("konfiguracja zapisana (%s), bez restartu", sec.c_str());
  suplaConfigChanged();
  if (list) uiConfigChanged(); else uiSettingsChanged(light);
  redirect(back);
}

static void handleReboot() {
  if (!authOK()) return;
  restartPage("Panel uruchamia się ponownie.", true);
}

static void handleReset() {
  if (!authOK()) return;
  configErase();
  restartPage("Konfiguracja usunięta. Połącz się z siecią SuplaWatch, którą pokaże ekran panelu.", false);
}

static void handleLog() {
  if (!authOK()) return;
  String s = "== dziennik ==\n" + logDump() + "\n== SUPLA ==\n" + suplaDiag() + "\n== dzwiek ==\n" + audioStatus() + "\n== glos ==\n" + voiceStatus() + "\n";
  server.send(200, "text/plain; charset=utf-8", s);
}

static String tcpTest(const String &host, uint16_t port) {
  WiFiClient c;
  uint32_t t = millis();
  bool ok = c.connect(host.c_str(), port, 5000);
  c.stop();
  return host + ":" + port + " TCP " + (ok ? "OK" : "ODRZUCONE/BRAK") + " (" + String(millis() - t) + " ms)\n";
}

static String tlsTest(const String &host, uint16_t port = 443) {
  WiFiClientSecure c;
  c.setInsecure();
  uint32_t t = millis();
  bool ok = c.connect(host.c_str(), port);
  char eb[100] = "";
  c.lastError(eb, sizeof(eb));
  c.stop();
  return host + ":" + port + " TLS " + (ok ? "OK" : String("BLAD [") + eb + "]") + " (" + String(millis() - t) + " ms)\n";
}

static void handleNettest() {
  if (!authOK()) return;
  String h = cfg.server;
  h.trim();
  h.replace("https://", "");
  int sl = h.indexOf('/');
  if (sl > 0) h = h.substring(0, sl);
  String out = "== test sieci (moze potrwac do ok. 30 s) ==\n";
  out += "IP: " + WiFi.localIP().toString() + "  brama: " + WiFi.gatewayIP().toString() + "  DNS: " + WiFi.dnsIP().toString() + "\n";
  out += tcpTest(h, 2016);
  out += tcpTest(h, 443);
  out += tlsTest(h, 2016);
  out += tcpTest("www.google.com", 443);
  out += tlsTest("www.google.com");
  out += tlsTest("cloud.supla.org");
  server.send(200, "text/plain; charset=utf-8", out);
}

static void handleNotFound() {
  if (portal) {  // portal przechwytujacy: kazdy adres prowadzi do konfiguracji
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(404, "text/plain", "404");
  }
}

void webBegin(bool apMode) {
  portal = apMode;
  if (portal) dns.start(53, "*", WiFi.softAPIP());
  static const char *headers[] = {"Cookie"};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/login", HTTP_POST, handleLogin);
  server.on("/nowe-haslo", HTTP_GET, handleNewPass);
  server.on("/nowe-haslo", HTTP_POST, handleNewPassPost);
  server.on("/nowe-haslo-stan", HTTP_GET, handleNewPassState);
  server.on("/wyzwanie", HTTP_GET, handleChallenge);
  server.on("/logout", HTTP_POST, handleLogout);
  server.on("/setup", HTTP_POST, handleSetup);
  server.on("/kanaly", HTTP_GET, handleChannels);
  server.on("/glos", HTTP_GET, handleVoice);
  server.on("/ekran", HTTP_GET, handleScreen);
  server.on("/budzik", HTTP_GET, handleAlarms);
  server.on("/budzik", HTTP_POST, handleAlarmPost);
  server.on("/siec", HTTP_GET, handleNet);
  server.on("/prcheck", HTTP_GET, handlePrinterCheck);
  server.on("/prcheck", HTTP_POST, handlePrinterStart);
  server.on("/system", HTTP_GET, handleSystem);
  server.on("/aktualizacja", HTTP_GET, handleUpdatePage);
  server.on("/updstate", HTTP_GET, handleUpdState);
  server.on("/updcheck", HTTP_POST, handleUpdCheck);
  server.on("/updinstall", HTTP_POST, handleUpdInstall);
  server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateData);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/pass", HTTP_POST, handlePass);
  server.on("/sound", HTTP_POST, handleSound);
  server.on("/log", HTTP_GET, handleLog);
  server.on("/nettest", HTTP_GET, handleNettest);
  server.on("/reboot", HTTP_POST, handleReboot);
  server.on("/reset", HTTP_POST, handleReset);
  server.onNotFound(handleNotFound);
  server.begin();
}

void webSetPortal(bool on) {
  if (portal && !on) dns.stop();
  portal = on;
}

void webLoop() {
  if (portal) dns.processNextRequest();
  server.handleClient();
}
