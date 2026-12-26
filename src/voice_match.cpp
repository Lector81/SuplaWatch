#include "voice_match.h"
#include "config.h"

// ---------------- Dopasowanie komend ----------------
// Maly alfabet ASCII: male litery bez polskich znakow, reszta -> spacja
String voiceNormalize(const String &in) {
  String o;
  for (size_t i = 0; i < in.length(); i++) {
    uint8_t c = in[i];
    if (c == 0xC4 && i + 1 < in.length()) {
      uint8_t d = in[++i];
      o += (d == 0x85 || d == 0x84) ? 'a' : (d == 0x87 || d == 0x86) ? 'c' : (d == 0x99 || d == 0x98) ? 'e' : ' ';
    } else if (c == 0xC5 && i + 1 < in.length()) {
      uint8_t d = in[++i];
      o += (d == 0x82 || d == 0x81) ? 'l' : (d == 0x84 || d == 0x83) ? 'n' : (d == 0x9B || d == 0x9A) ? 's' : (d == 0xBA || d == 0xB9 || d == 0xBC || d == 0xBB) ? 'z' : ' ';
    } else if (c == 0xC3 && i + 1 < in.length()) {
      uint8_t d = in[++i];
      o += (d == 0xB3 || d == 0x93) ? 'o' : ' ';
    } else if (c >= 'A' && c <= 'Z') o += (char)(c + 32);
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += (char)c;
    else o += ' ';
  }
  return o;
}

static int lev(const String &a, const String &b) {
  int n = a.length(), m = b.length();
  if (n > 23 || m > 23) return 99;
  int d[24][24];
  for (int i = 0; i <= n; i++) d[i][0] = i;
  for (int j = 0; j <= m; j++) d[0][j] = j;
  for (int i = 1; i <= n; i++)
    for (int j = 1; j <= m; j++)
      d[i][j] = min(min(d[i - 1][j] + 1, d[i][j - 1] + 1), d[i - 1][j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1));
  return d[n][m];
}

static const int MAXTOK = 16;
static int tokenize(const String &norm, String *out, int maxOut) {
  int n = 0, pos = 0;
  while (pos < (int)norm.length() && n < maxOut) {
    while (pos < (int)norm.length() && norm[pos] == ' ') pos++;
    int e = pos;
    while (e < (int)norm.length() && norm[e] != ' ') e++;
    if (e > pos) out[n++] = norm.substring(pos, e);
    pos = e;
  }
  return n;
}

// Tolerancja bledow rozpoznania: krotkie slowa dokladnie, srednie +-1, dlugie +-2 znaki.
// Zwraca liczbe roznic albo -1, gdy slowo nie pasuje.
static int tokenMatch(const String &want, const String &heard, int bonus = 0) {
  // "wlacz" i "wylacz" roznia sie jedna litera, a znacza cos przeciwnego
  if (want.startsWith("wyl") != heard.startsWith("wyl") && (want.startsWith("wl") || heard.startsWith("wl"))) return -1;
  int len = want.length();
  int tol = len <= 4 ? 0 : (len <= 7 ? 1 : 2);
  if (len >= 5) tol += bonus;
  int d = lev(want, heard);
  return d <= tol ? d : -1;
}

// Ile slow frazy znaleziono w tekscie; -1 gdy fraza pusta. all = czy wszystkie, dist = suma roznic liter
static int phraseScore(const String &phrase, const String *heard, int nHeard, bool dropShort, bool &all, int &dist, int bonus = 0) {
  String pt[MAXTOK];
  int np = tokenize(voiceNormalize(phrase), pt, MAXTOK);
  int used = 0, found = 0;
  dist = 0;
  for (int i = 0; i < np; i++) {
    if (dropShort && pt[i].length() <= 2) continue;   // "ok", "hej" - rozpoznawane niepewnie (okej / okay)
    used++;
    int best = -1;
    for (int j = 0; j < nHeard; j++) {
      int d = tokenMatch(pt[i], heard[j], bonus);
      if (d >= 0 && (best < 0 || d < best)) best = d;
    }
    if (best >= 0) { found++; dist += best; }
  }
  all = used > 0 && found == used;
  return used > 0 ? found : -1;
}

VoiceMatch voiceMatch(const String &text) {
  VoiceMatch r = {VM_NONE, false, OP_HOLD, 0};
  String heard[MAXTOK * 2];
  int nh = tokenize(voiceNormalize(text), heard, MAXTOK * 2);
  bool all = false;
  int dist = 0;
  int ws = phraseScore(cfg.voiceWake, heard, nh, true, all, dist, 1);   // slowo wywolawcze: wieksza tolerancja ("OK Supla" -> "OK Pla")
  r.wake = ws < 0 ? true : all;   // puste slowo wywolawcze = bez wymagania
  if (!r.wake) return r;

  int bestScore = 0, bestDist = 0;
  bool tie = false;
  auto consider = [&](const String &phrase, ChanOp op, int used) {
    bool a = false;
    int d = 0;
    int sc = phraseScore(phrase, heard, nh, false, a, d);
    if (sc < 0 || !a || sc < bestScore) return;
    if (sc == bestScore) {
      // Tyle samo slow: wygrywa tylko fraza uslyszana co do litery ("otworz brame" / "otworz bramy"), inaczej niejednoznaczne
      if (bestDist == 0 && d > 0) return;
      if (!(d == 0 && bestDist > 0)) { tie = true; return; }
    }
    bestScore = sc;
    bestDist = d;
    tie = false;
    r.op = op;
    r.used = used;
  };
  for (int i = 0; i < cfg.chCount; i++) {
    consider(cfg.ch[i].phraseA, OP_A, i);
    consider(cfg.ch[i].phraseB, OP_B, i);
  }
  if (cfg.bothFirst && cfg.bothSecond) consider(cfg.bothPhrase, OP_BOTH, 0);
  if (bestScore > 0) r.result = tie ? VM_AMBIGUOUS : VM_OK;
  return r;
}

String voicePrompt(int maxBytes) {
  String p = cfg.voiceWake;
  auto add = [&](const String &s) {
    if (s.length() && (int)(p.length() + 2 + s.length()) <= maxBytes) p += (p.length() ? ". " : "") + s;
  };
  for (int i = 0; i < cfg.chCount; i++) { add(cfg.ch[i].phraseA); add(cfg.ch[i].phraseB); }
  add(cfg.bothPhrase);
  add("Ustaw budzik");
  add("Obudź mnie");
  add("Przypomnij mi");
  add("Jaka jest pogoda");
  add("Jaka będzie jutro pogoda");
  return p;
}
