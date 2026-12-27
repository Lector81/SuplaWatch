#include "weather_say.h"
#include <vector>
using std::string;

static bool ends(const string &s, const char *e) { size_t n = strlen(e); return s.size() >= n && !s.compare(s.size() - n, n, e); }
static bool starts(const string &s, const char *p) { return !s.compare(0, strlen(p), p); }

static std::vector<string> split(const char *t, const char *sep) {
  std::vector<string> v(1);
  for (; *t; t++) if (strchr(sep, *t)) { if (v.back().size()) v.push_back(""); } else v.back() += *t;
  if (v.back().empty()) v.pop_back();
  return v;
}

int weatherQuestion(const char *norm, int wday) {
  static const char *const DAY[] = {"niedziel", "poniedzial", "wtor", "srod", "czwart", "piatek", "sobot"};
  bool wx = false, will = false, odd = false;
  int day = -1;
  for (const string &w : split(norm, " ")) {
    if (starts(w, "pogod") || starts(w, "prognoz") || w == "pogada") wx = true;
    else if (starts(w, "bedzi") || w == "zapowiada") will = true;
    else if (starts(w, "pojutrz")) day = 2;
    else if (starts(w, "jutr")) day = 1;
    else if (starts(w, "weekend") || starts(w, "tydzien") || starts(w, "tygod") || starts(w, "wczoraj") || starts(w, "miesiac")) odd = true;
    else if (starts(w, "piatk")) day = (5 - wday + 7) % 7;
    else for (int i = 0; i < 7; i++) if (starts(w, DAY[i])) day = (i - wday + 7) % 7;
  }
  if (!wx) return WQ_NONE;
  if (day >= 0) return day;
  if (odd) return WQ_WHEN;
  return will ? 0 : WQ_NOW;
}

// ---- Miejscownik nazw miejscowosci ----
struct Rule { const char *end, *to; };
static const Rule WORDS[] = {      // cale slowa, ktorych nie obejmuja koncowki
  {"Łódź", "Łodzi"}, {"Bydgoszcz", "Bydgoszczy"}, {"Radom", "Radomiu"}, {"Bytom", "Bytomiu"}, {"Oświęcim", "Oświęcimiu"}, {"Gniezno", "Gnieźnie"}, {"Krosno", "Krośnie"},
  {"Jasło", "Jaśle"}, {"Wisła", "Wiśle"}, {"Zakopane", "Zakopanem"}, {"Sól", "Soli"}, {"Dwór", "Dworze"}, {"Golub", "Golubiu"}, {"Międzyzdroje", "Międzyzdrojach"},
  {"Limanowa", "Limanowej"}, {"Czeladź", "Czeladzi"}, {"Krasnystaw", "Krasnymstawie"}, {"Las", "Lesie"}, {"Miasto", "Mieście"}, {"Most", "Moście"}, {"Wieś", "Wsi"}, {"Lidzbark", "Lidzbarku"},
  {"Białystok", "Białymstoku"}, {"Brześć", "Brześciu"}, {"Wiedeń", "Wiedniu"}, {"Oslo", "Oslo"}, {"Hel", "Helu"}, {"Brok", "Broku"}, {"Sucha", "Suchej"}, {"Jelcz", "Jelczu"}, {"Kowary", "Kowarach"}, {"Zdrój", "Zdroju"}, {"Chodzież", "Chodzieży"}, {"Końskie", "Końskich"},
  {"Łaziska", "Łaziskach"}, {"Leszczyny", "Leszczynach"}, {"Siemiatycze", "Siemiatyczach"}, {"Gołdap", "Gołdapi"}, {"Brzeszcze", "Brzeszczach"}, {"Pobiedziska", "Pobiedziskach"}, {"Wesoła", "Wesołej"}, {"Olesno", "Oleśnie"},
  {"Zawadzkie", "Zawadzkiem"}, {"Kalwaria", "Kalwarii"}, {"Sofia", "Sofii"}, {"Kolonia", "Kolonii"}, {"Bolonia", "Bolonii"}, {"Marsylia", "Marsylii"}, {"Nicea", "Nicei"}, {"Antalya", "Antalyi"}, {"Tokio", "Tokio"},
  {"Chicago", "Chicago"}, {"Toronto", "Toronto"}, {"Sydney", "Sydney"}, {"Monachium", "Monachium"}, {"Drezno", "Dreźnie"}, {"Frankfurt", "Frankfurcie"}};
static const Rule ADJ[] = {        // przymiotniki w nazwach wielowyrazowych (i samodzielna "Biała")
  {"Nowa", "Nowej"}, {"Nowy", "Nowym"}, {"Stara", "Starej"}, {"Stary", "Starym"}, {"Biała", "Białej"}, {"Biały", "Białym"}, {"Wielka", "Wielkiej"}, {"Wielki", "Wielkim"},
  {"Mała", "Małej"}, {"Mały", "Małym"}, {"Zielona", "Zielonej"}, {"Stalowa", "Stalowej"}, {"Czarna", "Czarnej"}, {"Czarny", "Czarnym"}, {"Czerwona", "Czerwonej"}, {"Górna", "Górnej"},
  {"Górny", "Górnym"}, {"Dolna", "Dolnej"}, {"Dolny", "Dolnym"}, {"Jelenia", "Jeleniej"}, {"Górnicza", "Górniczej"}, {"Kamienna", "Kamiennej"}, {"Suchy", "Suchym"}, {"Długa", "Długiej"}, {"Wysoka", "Wysokiej"},
  {"Dobre", "Dobrym"}, {"Stare", "Starym"}, {"Nowe", "Nowym"}, {"Murowana", "Murowanej"}, {"Kościelna", "Kościelnej"}, {"Królewska", "Królewskiej"}, {"Opatowska", "Opatowskiej"}, {"Święta", "Świętej"}};
static const Rule ENDS[] = {       // pierwsza pasujaca koncowka
  {"ice", "icach"}, {"yce", "ycach"}, {"ce", "cach"}, {"ki", "kach"}, {"gi", "gach"}, {"y", "ach"}, {"e", "u"},
  {"ko", "ku"}, {"go", "gu"}, {"cho", "chu"}, {"ło", "le"}, {"ro", "rze"}, {"sto", "ście"}, {"to", "cie"}, {"do", "dzie"}, {"co", "cu"}, {"lo", "lu"}, {"jo", "ju"}, {"o", "ie"},
  {"ia", "i"}, {"cja", "cji"}, {"ja", "i"}, {"la", "li"}, {"ła", "le"}, {"ra", "rze"}, {"ka", "ce"}, {"ga", "dze"}, {"da", "dzie"}, {"sta", "ście"}, {"ta", "cie"}, {"cha", "sze"}, {"ca", "cy"}, {"dza", "dzy"},
  {"cza", "czy"}, {"sza", "szy"}, {"rza", "rzy"}, {"ża", "ży"}, {"a", "ie"},
  {"ów", "owie"}, {"ław", "ławiu"}, {"ród", "rodzie"}, {"hód", "hodzie"}, {"órz", "orzu"}, {"niec", "ńcu"}, {"iec", "cu"}, {"ec", "cu"}, {"iek", "ku"}, {"ek", "ku"},
  {"ń", "niu"}, {"ść", "ściu"}, {"ć", "ciu"}, {"dź", "dziu"}, {"ź", "ziu"}, {"ś", "siu"}, {"ł", "le"}, {"st", "ście"}, {"t", "cie"}, {"d", "dzie"}, {"sz", "szu"}, {"cz", "czu"}, {"rz", "rzu"}, {"dz", "dzu"}, {"ch", "chu"},
  {"r", "rze"}, {"n", "nie"}, {"m", "mie"}, {"w", "wie"}, {"b", "bie"}, {"p", "pie"}, {"s", "sie"}, {"z", "zie"}, {"k", "ku"}, {"g", "gu"}, {"c", "cu"}, {"j", "ju"}, {"l", "lu"}, {"ż", "żu"}};

static bool plural(const string &w) { return ends(w, "ce") || ends(w, "y") || ends(w, "ki") || ends(w, "gi"); }
static bool swap(string &w, const char *end, const char *to) {
  if (!ends(w, end)) return false;
  w.replace(w.size() - strlen(end), string::npos, to);
  return true;
}
template <size_t N> static bool whole(string &w, const Rule (&r)[N]) {
  for (const Rule &x : r) if (w == x.end) { w = x.to; return true; }
  return false;
}

static void locative(std::vector<string> &w, size_t i, const std::vector<string> &orig) {
  string &s = w[i];
  bool multi = w.size() > 1;
  bool many = i ? plural(orig[0]) : multi && plural(orig[1]) && !ends(orig[1], "ski") && !ends(orig[1], "cki") && !ends(orig[1], "dzki");
  if ((multi || s == "Biała") && whole(s, ADJ)) return;
  if (whole(s, WORDS)) return;
  if (orig[0] == "Ostrów" && multi && orig[1] == "Mazowiecka" && !i) { s = "Ostrowi"; return; }
  if (orig[0] == "Łaziska" && i) { swap(s, "e", "ych"); return; }
  if (orig[0] == "Wysokie" && multi) { swap(s, "ie", "iem"); return; }      // Wysokie Mazowieckie
  if (multi) {
    for (const char *k : {"sk", "ck", "dzk"}) {
      string a = string(k) + "a", i1 = string(k) + "i", e = string(k) + "ie";
      if (swap(s, a.c_str(), (string(k) + "iej").c_str()) || swap(s, i1.c_str(), (string(k) + "im").c_str()) || swap(s, e.c_str(), (string(k) + (many ? "ich" : "im")).c_str())) return;
    }
    if (i && (swap(s, "ne", many ? "nych" : "nym") || swap(s, "ny", "nym"))) return;
    if (!i && (swap(s, "we", many ? "wych" : "wym") || swap(s, "ałe", many ? "ałych" : "ałym"))) return;
  }
  for (const Rule &x : ENDS) if (swap(s, x.end, x.to)) return;
}

string cityIn(const char *city) {
  string out, all = city;
  std::vector<string> w = split(city, " -"), orig = w;
  if (w.empty()) return out;
  size_t at = 0;
  for (size_t i = 0; i < w.size(); i++) {
    if (w[i] == "nad" || w[i] == "pod" || w[i] == "koło" || w[i][0] == '(') break;      // dalej nic sie nie odmienia
    locative(w, i, orig);
  }
  for (size_t i = 0; i < w.size(); i++) {      // te same odstepy i myslniki co w nazwie
    size_t p = all.find(orig[i], at);
    out += all.substr(at, p - at) + w[i];
    at = p + orig[i].size();
  }
  const string &f = orig[0];
  bool we = f.size() > 1 && (f[0] == 'W' || f[0] == 'F') && !strchr("aeiouyAEIOUY", f[1]) && (uint8_t)f[1] != 0xC3 && !(starts(f.substr(1), "ą") || starts(f.substr(1), "ę"));
  return (f == "Hel" ? "na " : we || starts(f, "Lwów") ? "we " : "w ") + out;
}

// ---- Zdania ----
string degreesText(int t10) {
  int a = abs(t10), n = a / 10;
  char t[40];
  if (a % 10) snprintf(t, sizeof(t), "%s%d,%d stopnia", t10 < 0 ? "minus " : "", n, a % 10);
  else snprintf(t, sizeof(t), "%s%d %s", t10 < 0 ? "minus " : "", n, n == 1 ? "stopień" : n % 10 >= 2 && n % 10 <= 4 && (n < 12 || n > 14) ? "stopnie" : "stopni");
  return string(t) + " Celsjusza";
}

int ymdAfter(time_t now, int days) {
  struct tm t;
  localtime_r(&now, &t);
  t.tm_mday += days;
  t.tm_hour = 12;
  t.tm_isdst = -1;
  mktime(&t);
  return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}

static bool falls(int c) { return (c >= 51 && c <= 81) || c == 85 || c == 86; }      // "pada ..."; ulewa, burza i mgla "sa"
static string cap(string s) { if (s.size() && s[0] >= 'a' && s[0] <= 'z') s[0] -= 32; return s; }

string skyText(int code, bool day) { return day && code <= 1 ? "słonecznie" : weatherText(code); }
string sayWeather(const char *where, int code, bool day) { return cap(where) + (falls(code) ? " pada " : " jest ") + skyText(code, day) + "."; }

void sayNow(const char *where, int code, bool day, int t10, string &say, string &note) {
  char t[12];
  weatherTemp(t, sizeof(t), t10);
  int n = abs(t10) / 10;
  bool pl = abs(t10) % 10 == 0 && n % 10 >= 2 && n % 10 <= 4 && (n < 12 || n > 14);
  string x = skyText(code, day);
  say = cap(where) + (x.size() ? (falls(code) ? " pada " : " jest ") + x + " i" : string()) + (pl ? " są " : " jest ") + degreesText(t10) + ".";
  note = string("Teraz ") + t + "°" + (x.size() ? ", " + x : string());
}

void sayDay(const char *where, int days, int wday, const WeatherDay &d, string &say, string &note) {
  static const char *const ON[] = {"w niedzielę", "w poniedziałek", "we wtorek", "w środę", "w czwartek", "w piątek", "w sobotę"};
  string when = cap(days == 0 ? "dzisiaj" : days == 1 ? "jutro" : days == 2 ? "pojutrze" : ON[(wday + days) % 7]), x = skyText(d.code, true);
  auto num = [](int v) { return (v < 0 ? "minus " : "") + std::to_string(abs(v)); };
  string t = d.lo == d.hi ? "około " + num(d.hi) : "od " + num(d.lo) + " do " + num(d.hi);
  say = when + " " + where + " będzie " + (falls(d.code) ? "padać " : "") + (x.size() ? x + ", " : string()) + t + (abs(d.hi) == 1 ? " stopnia" : " stopni") + " Celsjusza.";
  note = when + " " + (d.lo == d.hi ? "" : "od " + std::to_string(d.lo) + "° do ") + std::to_string(d.hi) + "°" + (x.size() ? ", " + x : string());
}
