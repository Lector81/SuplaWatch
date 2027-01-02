#include "ui.h"
#include "config.h"
#include "icons.h"
#include "wxicons.h"
#include "history.h"
#include "alarms.h"
#include "updater.h"
#include "version.h"
#include <time.h>
#include "touchlist.h"
#include "printer.h"
#include <Arduino_GFX_Library.h>
#include "pl_fonts.h"

// Piny wg oficjalnej wiki Waveshare dla ESP32-C6-Touch-LCD-1.83 (demo 06_gfx_helloworld)
#define LCD_SCK 1
#define LCD_DIN 2
#define LCD_DC 3
#define LCD_RST 4
#define LCD_CS 5
#define LCD_BL 6

static const int W = 240, H = 284;
static Arduino_DataBus *bus = new Arduino_HWSPI(LCD_DC, LCD_CS, LCD_SCK, LCD_DIN);
static Arduino_GFX *gfx = new Arduino_ST7789(bus, LCD_RST, 0 /* rotation */, true /* IPS */, W, H);

// ---------------- Rysowanie paskami ----------------
// Kazdy fragment ekranu skladany jest w pasku 240x20 (9,6 KB) i wysylany w calosci - bez migotania i bez bufora calego ekranu.
static const int STRIP = 20;
static uint16_t strip[W * STRIP];
static int oy = 0;                        // przesuniecie rysunku w pionie (zsuwany ekran stanu)
static int ox = 0;                        // i w poziomie (wygaszacz wysuwany z lewej)
static int sTop = 0, sBot = 0;            // wiersze ekranu objete paskiem

static inline uint16_t mix(uint16_t bg, uint16_t fg, int a) {   // a = 0..15
  int r = ((bg >> 11) * (15 - a) + (fg >> 11) * a) / 15;
  int g = (((bg >> 5) & 63) * (15 - a) + ((fg >> 5) & 63) * a) / 15;
  int b = ((bg & 31) * (15 - a) + (fg & 31) * a) / 15;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static void fillRect(int x, int y, int w, int h, uint16_t c) {
  x += ox;
  y += oy;
  int x1 = x + w > W ? W : x + w, y1 = y + h > sBot ? sBot : y + h;
  if (x < 0) x = 0;
  if (y < sTop) y = sTop;
  for (; y < y1; y++)
    for (int i = x; i < x1; i++) strip[(y - sTop) * W + i] = c;
}

// Zaokraglony prostokat; fillTo = do ktorego piksela (od lewej) uzyc koloru c2 (pasek postepu)
static void roundRect(int x, int y, int w, int h, int r, uint16_t c, int fillTo = 0, uint16_t c2 = 0) {
  int y0 = y + oy < sTop ? sTop - oy : y, y1 = y + h + oy > sBot ? sBot - oy : y + h;
  for (int j = y0; j < y1; j++) {
    int e = j - y < r ? r - (j - y) : (y + h - 1 - j < r ? r - (y + h - 1 - j) : 0), in = 0;
    if (e > 0) in = r - (int)(sqrtf((float)(r * r - (e - 0.5f) * (e - 0.5f))) + 0.5f);
    if (fillTo > in) fillRect(x + in, j, fillTo - in - (fillTo > w - in ? fillTo - (w - in) : 0), 1, c2);
    int s = fillTo > in ? fillTo : in;
    if (s < w - in) fillRect(x + s, j, w - in - s, 1, c);
  }
}

static void mask(const Mask &m, int x, int y, uint16_t c) {
  x += ox;
  int stride = (m.w + 1) / 2;
  for (int j = 0; j < m.h; j++) {
    int sy = y + j + oy;
    if (sy < sTop || sy >= sBot) continue;
    const uint8_t *row = m.data + j * stride;
    uint16_t *d = &strip[(sy - sTop) * W];
    for (int i = 0; i < m.w; i++) {
      int a = (i & 1) ? row[i >> 1] & 15 : row[i >> 1] >> 4;
      if (a && x + i >= 0 && x + i < W) d[x + i] = mix(d[x + i], c, a);
    }
  }
}

// UTF-8 -> kody czcionki: ASCII bez zmian, polskie znaki 0x80-0x91 (pl_fonts.h), stopien 0x92, inne znaki -> '?'
static int nextCode(const char *&p) {
  static const char pl[] = "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ";
  uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return c >= 0x20 && c < 0x7F ? c : ' ';
  int len = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
  int code = '?';
  if (len == 2 && *p) {
    if (c == 0xC2 && (uint8_t)*p == 0xB0) code = 0x92;
    for (int k = 0; k < 18; k++)
      if (pl[k * 2] == (char)c && pl[k * 2 + 1] == *p) { code = 0x80 + k; break; }
  }
  for (int i = 1; i < len && *p; i++) p++;
  return code;
}

static int degreeR(const GFXfont &f) { return f.yAdvance / 9 + 1; }
static int advance(const GFXfont &f, int code) {
  if (code == 0x92) return 2 * degreeR(f) + 3;
  return code >= f.first && code <= f.last ? f.glyph[code - f.first].xAdvance : 0;
}
static int widthOf(const GFXfont &f, const char *s) {
  int w = 0;
  while (*s) w += advance(f, nextCode(s));
  return w;
}

// y = linia bazowa. maxW > 0: za dlugi tekst konczy sie kropkami.
static void text(int x, int y, const GFXfont &f, uint16_t c, const char *s, int maxW = 0) {
  if (y + oy + f.yAdvance / 2 < sTop || y + oy - f.yAdvance > sBot) return;
  bool cut = maxW > 0 && widthOf(f, s) > maxW;
  int limit = cut ? x + maxW - 3 * advance(f, '.') : 100000;
  while (*s) {
    int code = nextCode(s);
    if (x + advance(f, code) > limit) { text(x, y, f, c, "..."); return; }
    if (code == 0x92) {
      int r = degreeR(f), cy = y - f.yAdvance * 11 / 20;
      for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++) {
          int d = i * i + j * j;
          if (d <= r * r + 1 && d >= (r - 1) * (r - 1)) fillRect(x + r + i, cy + j, 1, 1, c);
        }
    } else if (code >= f.first && code <= f.last) {
      const GFXglyph &g = f.glyph[code - f.first];
      const uint8_t *b = f.bitmap + g.bitmapOffset;
      int bit = 0;
      for (int j = 0; j < g.height; j++)
        for (int i = 0; i < g.width; i++, bit++)
          if (b[bit >> 3] & (0x80 >> (bit & 7))) fillRect(x + g.xOffset + i, y + g.yOffset + j, 1, 1, c);
    }
    x += advance(f, code);
  }
}
static void textC(int y, const GFXfont &f, uint16_t c, const char *s, int maxW = W - 24) {
  int w = widthOf(f, s);
  if (w > maxW) text((W - maxW) / 2, y, f, c, s, maxW);
  else text((W - w) / 2, y, f, c, s);
}

// Lamie tekst na linie o szerokosci maks. maxW pikseli (na spacjach; za dlugie slowo dzielone w dowolnym miejscu)
static int wrapLines(const String &s, int maxW, const GFXfont &f, String out[], int maxLines) {
  int line = 0;
  String cur;
  size_t i = 0;
  while (i < s.length() && line < maxLines) {
    int sp = s.indexOf(' ', i);
    String word = (sp < 0) ? s.substring(i) : s.substring(i, sp);
    i = (sp < 0) ? s.length() : sp + 1;
    while (widthOf(f, word.c_str()) > maxW && word.length() > 1) {
      int n = word.length();
      while (n > 1 && widthOf(f, word.substring(0, n).c_str()) > maxW) {
        n--;
        while (n > 1 && ((uint8_t)word[n] & 0xC0) == 0x80) n--;   // nie tnij w srodku znaku UTF-8
      }
      if (cur.length()) { out[line++] = cur; cur = ""; if (line >= maxLines) return line; }
      out[line++] = word.substring(0, n);
      word = word.substring(n);
      if (line >= maxLines) return line;
    }
    String trial = cur.length() ? cur + " " + word : word;
    if (cur.length() && widthOf(f, trial.c_str()) > maxW) {
      out[line++] = cur;
      cur = word;
    } else {
      cur = trial;
    }
  }
  if (line < maxLines && cur.length()) out[line++] = cur;
  return line;
}

template <typename F> static void paint(int y, int h, F draw) {
  for (int s = y; s < y + h; s += STRIP) {
    sTop = s;
    sBot = s + STRIP > y + h ? y + h : s + STRIP;
    memset(strip, 0, sizeof(strip));
    draw();
    gfx->draw16bitRGBBitmap(0, sTop, strip, W, sBot - sTop);
  }
}

// ---------------- Ekrany ----------------
static const int HEAD_H = 38;
static const int CARD_H = 60, CARD_GAP = 6;
static const uint32_t TOAST_MS = 5000;
#define C_CARD 0x18E4
#define C_HOLD 0x2B53
#define C_TOAST 0x31C9

static void homeBar();
static UiModel cur;
static int curtain = 0, curtainTo = 0;   // ile wierszy od gory zakrywa ekran stanu: 0 = schowany, H = caly
// Wygaszacz wysuwany z lewej
static int saver = 0, saverTo = 0;       // ile kolumn od lewej zakrywa: 0 = schowany, W = caly
static uint32_t activeAt = 0;            // ostatni dotyk, komunikat albo zmiana stanu
static bool saverDirty = false, saverArmed = false, saverFinger = false, saverHold = false;
static void saverActivity() { activeAt = millis(); saverTo = 0; }
static bool first = true, dirtyList = true, dirtyHead = true;
static uint32_t seenRev = 0;
static String toast;
static uint32_t toastAt = 0;
static TouchList list;
static Dimmer dimmer;
static int shownScroll = -1, shownPressed = -1, shownProgress = 0;
static uint32_t lastFrame = 0;

// Osobny ekran kanalu (dotkniecie na liscie): sterowanie wg funkcji, termostat albo wykres temperatury
enum View : uint8_t { V_LIST, V_CONTROL, V_HVAC, V_CHART, V_PRINTER };
static View view = V_LIST;
static int viewCh = 0;
static uint32_t chartId = 0;             // kanal, ktorego historie pokazuje wykres
static bool chartBack = false;           // wykres otwarty z ekranu termostatu: gest wraca do niego
static uint32_t viewTouchAt = 0;
static const uint32_t VIEW_IDLE_MS = 60000;   // po tym czasie bez dotyku wraca lista
// Uwaga: "now" z poczatku uiTick() bywa wczesniejsze niz millis() zapisane przy otwieraniu ekranu - porownywac ze znakiem.

static View viewFor(const SuplaUsed &u) { return (u.func == 40 || u.func == 45) ? V_CHART : u.kind == CK_HVAC ? V_HVAC : V_CONTROL; }
static bool holdable(const SuplaUsed &u) { return !u.screen && cfg.touchAct && u.kind != CK_READONLY; }

static uint16_t stateColor(const SuplaUsed &u) {
  if (suplaStatus.link != SL_OK) return C_GREY;   // bez polaczenia stan moze byc nieaktualny
  switch (u.color) {
    case CC_GREEN: return C_GREEN;
    case CC_RED: return C_RED;
    case CC_ORANGE: return C_ORANGE;
    case CC_YELLOW: return C_YELLOW;
    case CC_CYAN: return C_CYAN;
    default: break;
  }
  // brama lub furtka bez czujnika: neutralny kolor, zeby nie udawac stanu
  return u.known && !u.state[0] ? C_WHITE : C_GREY;
}

static int prN = 0, prIdx[MAX_PRINTERS];  // ile drukarek jest na poczatku listy (przed kanalami) i ktore to
static void drawCard(int i, int y) {
  SuplaUsed u;
  if (!suplaUsedGet(i, u)) return;
  bool held = list.pressed() == i + prN && holdable(u);
  bool tapped = list.pressed() == i + prN && u.known && u.screen && shownProgress > 0;   // kanal z osobnym ekranem tylko sie podswietla
  roundRect(8, y, 224, CARD_H, 10, tapped ? C_TOAST : C_CARD, held ? 224 * shownProgress / 100 : 0, C_HOLD);
  mask(kIcons[u.icon], 16, y + 8, stateColor(u));
  const int tx = 72, tw = 152;
  if (u.brief[0]) {
    text(tx, y + 25, kFontM, C_WHITE, u.name, tw);
    const GFXfont &f = u.offline ? kFontM : kFontL;
    text(tx, y + (u.offline ? 46 : 50), widthOf(f, u.brief) > tw ? kFontM : f, stateColor(u), u.brief, tw);
  } else {
    String l[2];
    int n = wrapLines(u.name, tw, kFontM, l, 2);
    if (n < 2) text(tx, y + 35, kFontM, C_WHITE, l[0].c_str(), tw);
    else {
      text(tx, y + 26, kFontM, C_WHITE, l[0].c_str(), tw);
      text(tx, y + 45, kFontM, C_WHITE, l[1].c_str(), tw);
    }
  }
}

static void mask2x(const Mask &m, int x, int y, uint16_t c);
static void homeBar();
// ---------------- Drukarki 3D ----------------
static int prPage = 0;                   // ekran drukarki: 0 = wydruk, 1 = parametry, 2 = filament
static uint32_t prSeen = 0;

static const char *printerWord(const PrinterData &p) {
  switch (p.state) {
    case PS_OFFLINE: return "offline";
    case PS_PREPARE: return "przygotowanie";
    case PS_RUN: return "drukuje";
    case PS_PAUSE: return "wstrzymana";
    case PS_FINISH: return "gotowe";
    case PS_FAILED: return "przerwany";
    default: return "bezczynna";
  }
}
static uint16_t printerColor(const PrinterData &p) {
  if (p.state == PS_OFFLINE) return C_GREY;
  if (p.state == PS_FAILED || p.state == PS_PAUSE || (p.printing() && p.err[0])) return C_RED;
  return p.state == PS_PREPARE ? C_ORANGE : p.state == PS_RUN || p.state == PS_FINISH ? C_GREEN : C_WHITE;
}
static void progressBar(int x, int y, int w, int h, int pct, uint16_t c) {
  roundRect(x, y, w, h, h / 2, C_TOAST);
  if (pct > 0) roundRect(x, y, h + (w - h) * pct / 100, h, h / 2, c);
}

static void drawPrinterCard(int i, int y) {
  PrinterData p;
  bool ok = printerGet(prIdx[i], p);
  uint16_t c = ok ? printerColor(p) : C_GREY;
  roundRect(8, y, 224, CARD_H, 10, list.pressed() == i && shownProgress > 0 ? C_TOAST : C_CARD);
  mask(kIcons[IC_PRINTER], 16, y + 8, c);
  const int tx = 72, tw = 152;
  text(tx, y + 23, kFontM, C_WHITE, ok ? p.name : "Drukarka 3D", tw);
  if (!ok) { text(tx, y + 45, kFontM, C_GREY, *printerError() ? (strstr(printerError(), "pamięci") ? "brak pamięci" : strstr(printerError(), "nie wpuszcza") ? "brak dostępu" : strstr(printerError(), "połączenia") ? "brak połączenia" : "brak danych") : "łączenie...", tw); return; }
  if (p.state == PS_RUN || (p.state == PS_PAUSE && p.pct)) {
    char t[32], m[16];
    minutesText(m, sizeof(m), p.minutes);
    snprintf(t, sizeof(t), "%d%%, %s", p.pct, p.state == PS_PAUSE ? "pauza" : m);
    text(tx, y + 43, kFontM, c, t, tw);
    progressBar(tx, y + 49, tw - 4, 6, p.pct, c);
  } else text(tx, y + 45, kFontM, c, printerWord(p), tw);
}

// Liczba z ikon cyfr i znak procentu, wysrodkowane w xc
static void bigPercent(const Mask *set, const GFXfont &f, int xc, int y, int v, uint16_t c) {
  char t[8];
  snprintf(t, sizeof(t), "%d", v);
  int w = widthOf(f, "%") + 4;
  for (const char *q = t; *q; q++) w += set[*q - '0'].w;
  int x = xc - w / 2;
  for (const char *q = t; *q; q++) { const Mask &m = set[*q - '0']; mask(m, x, y, c); x += m.w; }
  text(x + 4, y + set[0].h - 4, f, c, "%");
}

// Piksel o pokryciu a = 0..15, z uwzglednieniem przesuniecia rysunku
static inline void blend(int x, int y, uint16_t c, int a) {
  x += ox;
  y += oy;
  if (a <= 0 || x < 0 || x >= W || y < sTop || y >= sBot) return;
  uint16_t &d = strip[(y - sTop) * W + x];
  d = a >= 15 ? c : mix(d, c, a);
}
// Kreska o grubosci w z zaokraglonymi koncami i wygladzonymi krawedziami; ten sam punkt dwa razy = kolko. Wspolrzedne w 1/2 piksela.
// Uklad nie ma jednostki zmiennoprzecinkowej, dlatego liczby calkowite (1/16 piksela), a pierwiastek tylko przy brzegu.
static void stroke(int x0, int y0, int x1, int y1, int w, uint16_t c) {
  int r = w * 8, dx = (x1 - x0) * 8, dy = (y1 - y0) * 8, l2 = dx * dx + dy * dy, l = l2 ? (int)(sqrtf((float)l2) + 0.5f) : 0;
  int ya = (y0 < y1 ? y0 : y1) / 2 - w / 2 - 1, yb = (y0 > y1 ? y0 : y1) / 2 + w / 2 + 1;
  int xa = (x0 < x1 ? x0 : x1) / 2 - w / 2 - 1, xb = (x0 > x1 ? x0 : x1) / 2 + w / 2 + 1;
  if (ya + oy < sTop) ya = sTop - oy;
  if (yb + oy >= sBot) yb = sBot - oy - 1;
  for (int y = ya; y <= yb; y++)
    for (int x = xa; x <= xb; x++) {
      int px = x * 16 + 8 - x0 * 8, py = y * 16 + 8 - y0 * 8, dot = px * dx + py * dy, d;
      if (l && dot > 0 && dot < l2) d = abs(px * dy - py * dx) / l;
      else {
        if (l && dot >= l2) { px -= dx; py -= dy; }
        int d2 = px * px + py * py;
        if (d2 >= (r + 8) * (r + 8)) continue;
        d = r > 8 && d2 < (r - 8) * (r - 8) ? 0 : (int)sqrtf((float)d2);
      }
      int a = (r + 8 - d) * 15 / 16;
      blend(x, y, c, a > 15 ? 15 : a);
    }
}

// Linia dookola ekranu: postep od srodka gornej krawedzi zgodnie z zegarem. Grubosc 9, promien rogu 42.
static const int RT = 9, RR = 42;
static void ring(int pct, uint16_t c, uint16_t track) {
  const float arc = 58.9f, top = W / 2 - RR, side = H - 2 * RR, all = 4 * top + 2 * side + 4 * arc;
  float end = pct >= 100 ? all : pct <= 0 ? 0 : all * pct / 100;
  if (end > 0 && end < 5) end = 5;
  // proste odcinki: poczatek na obwodzie i w jakim kierunku rosna
  auto bar = [&](float s0, int len, int x, int y, int dx, int dy) {
    int n = (int)(end - s0 + 0.5f);
    n = n < 0 ? 0 : n > len ? len : n;
    for (int part = 0; part < 2; part++) {
      int a = part ? n : 0, m = part ? len - n : n;
      if (!m) continue;
      uint16_t k = part ? track : c;
      if (dx) fillRect(dx > 0 ? x + a : x - a - m, y, m, RT, k);
      else fillRect(x, dy > 0 ? y + a : y - a - m, RT, m, k);
    }
  };
  float s = 0;
  bar(s, (int)top, W / 2, 0, 1, 0);
  float s1 = s + top; s = s1 + arc;
  bar(s, (int)side, W - RT, RR, 0, 1);
  float s2 = s + side; s = s2 + arc;
  bar(s, (int)(2 * top), W - RR, H - RT, -1, 0);
  float s3 = s + 2 * top; s = s3 + arc;
  bar(s, (int)side, 0, H - RR, 0, -1);
  float s4 = s + side; s = s4 + arc;
  bar(s, (int)top, RR, 0, 1, 0);
  const float from[4] = {s1, s2, s3, s4};
  for (int q = 0; q < 4; q++) {                      // rogi: prawy gorny, prawy dolny, lewy dolny, lewy gorny
    int cx = q < 2 ? W - RR : RR, cy = q == 1 || q == 2 ? H - RR : RR;
    int x0 = q < 2 ? W - RR : 0, y0 = q == 1 || q == 2 ? H - RR : 0, ya = y0 + oy < sTop ? sTop - oy : y0, yb = y0 + RR + oy > sBot ? sBot - oy : y0 + RR;
    float part = (end - from[q]) / arc;
    for (int y = ya; y < yb; y++)
      for (int x = x0; x < x0 + RR; x++) {
        int dx = 2 * (x - cx) + 1, dy = 2 * (y - cy) + 1, d2 = dx * dx + dy * dy, a = 15;      // w polowkach piksela
        const int out = 2 * RR, in = 2 * (RR - RT);
        if (d2 >= (out + 1) * (out + 1) || d2 <= (in - 1) * (in - 1)) continue;
        if (d2 > (out - 1) * (out - 1)) a = (int)((out + 1 - sqrtf((float)d2)) * 7.5f);
        else if (d2 < (in + 1) * (in + 1)) a = (int)((sqrtf((float)d2) - in + 1) * 7.5f);
        uint16_t k = part >= 1 ? c : track;
        if (part > 0 && part < 1) {
          int u = q == 0 ? dx : q == 1 ? dy : q == 2 ? -dx : -dy, v = q == 0 ? -dy : q == 1 ? dx : q == 2 ? dy : -dx;
          k = atan2f((float)u, (float)v) < part * 1.5708f ? c : track;
        }
        blend(x, y, k, a);
      }
  }
  if (end <= 0 || end >= all) return;
  // zaokraglone konce
  float x, y, m = RR - RT / 2.0f, h = RT / 2.0f;
  auto corner = [&](int q, float t, int cx, int cy) {
    float g = t / arc * 1.5708f, sn = sinf(g), cs = cosf(g);
    x = cx + m * (q == 0 ? sn : q == 1 ? cs : q == 2 ? -sn : -cs);
    y = cy + m * (q == 0 ? -cs : q == 1 ? sn : q == 2 ? cs : -sn);
  };
  if (end < s1) { x = W / 2 + end; y = h; }
  else if (end < s1 + arc) corner(0, end - s1, W - RR, RR);
  else if (end < s2) { x = W - h; y = RR + end - s1 - arc; }
  else if (end < s2 + arc) corner(1, end - s2, W - RR, H - RR);
  else if (end < s3) { x = W - RR - (end - s2 - arc); y = H - h; }
  else if (end < s3 + arc) corner(2, end - s3, RR, H - RR);
  else if (end < s4) { x = h; y = H - RR - (end - s3 - arc); }
  else if (end < s4 + arc) corner(3, end - s4, RR, RR);
  else { x = RR + end - s4 - arc; y = h; }
  int ex = (int)(x * 2 + 0.5f), ey = (int)(y * 2 + 0.5f);
  stroke(W, RT, W, RT, RT, c);
  stroke(ex, ey, ex, ey, RT, c);
}
#define C_TRACK 0x1925
#define C_TRACKRED 0x3882

static void bigCheck(int y, uint16_t c) { stroke(184, 2 * y + 44, 226, 2 * y + 84, 7, c); stroke(226, 2 * y + 84, 296, 2 * y, 7, c); }        // 64x49
static void bigWarning(int y, uint16_t c) {                                                                                              // 56x48
  stroke(240, 2 * y + 4, 190, 2 * y + 90, 5, c); stroke(240, 2 * y + 4, 290, 2 * y + 90, 5, c); stroke(190, 2 * y + 90, 290, 2 * y + 90, 5, c);
  stroke(240, 2 * y + 36, 240, 2 * y + 58, 5, c); stroke(240, 2 * y + 74, 240, 2 * y + 74, 6, c);
}
// Napis wysrodkowany w jednym lub dwoch wierszach; y = linia bazowa ostatniego
static void textC2L(int y, const GFXfont &f, int step, uint16_t c, const char *s, int maxW = 196) {
  String l[2];
  int n = wrapLines(s, maxW, f, l, 2);
  for (int i = 0; i < n; i++) textC(y - (n - 1 - i) * step, f, c, l[i].c_str(), maxW);
}

static void spoolDot(int xc, int yc, int d, const PrSlot &s) {
  if (s.empty && !s.type[0]) { roundRect(xc - d / 2, yc - d / 2, d, d, d / 2, C_GREY); roundRect(xc - d / 2 + 1, yc - d / 2 + 1, d - 2, d - 2, d / 2 - 1, C_CARD); return; }
  roundRect(xc - d / 2 - 1, yc - d / 2 - 1, d + 2, d + 2, d / 2 + 1, C_GREY);      // obwodka: czarny filament tez musi byc widoczny
  roundRect(xc - d / 2, yc - d / 2, d, d, d / 2, s.color);
}
// Kropka w kolorze filamentu i "PLA, slot 2"
static void spoolLine(int y, const PrinterData &p) {
  char t[40];
  printerSpool(p, t, sizeof(t));
  if (!t[0]) return;
  const GFXfont &f = widthOf(kFontM, t) > 172 ? kFontS : kFontM;
  int w = widthOf(f, t) + 24, x = (W - w) / 2;
  spoolDot(x + 8, y - 5, 16, *p.used());
  text(x + 24, y, f, C_WHITE, t);
}

static void drawFilament(const PrinterData &p) {
  textC(32, kFontM, C_WHITE, "Filament");
  char t[24];
  if (p.ext.active || !p.slots) {                    // druk ze szpuli obok drukarki, z pominieciem AMS
    bool ams = p.slots > 0;
    int y = 48, h = ams ? 136 : 194, d = ams ? 48 : 72, yc = y + (ams ? 36 : 56), yt = yc + d / 2 + 30;
    roundRect(20, y, 200, h, 12, p.ext.active ? C_HOLD : C_CARD);
    spoolDot(120, yc, d, p.ext);
    roundRect(120 - d / 8, yc - d / 8, d / 4, d / 4, d / 8, p.ext.active ? C_HOLD : C_CARD);      // otwor szpuli
    textC(yt, p.ext.type[0] ? kFontL : kFontM, C_WHITE, p.ext.type[0] ? p.ext.type : "typ nieustawiony", 184);
    textC(yt + 22, kFontM, C_WHITE, "szpula zewnętrzna", 184);
    if (!ams) textC(yt + 42, kFontS, p.ext.active ? C_WHITE : C_GREY, "ilość nieznana");
    for (int i = 0; i < p.slots; i++) {              // AMS w tle: co jest zaladowane
      const PrSlot &s = p.slot[i];
      int x = 20 + i * 52;
      roundRect(x, 192, 44, 50, 8, C_CARD);
      spoolDot(x + 22, 208, 18, s);
      snprintf(t, sizeof(t), "%d", i + 1);
      text(x + 22 - widthOf(kFontS, t) / 2, 234, kFontS, C_GREY, t);
    }
    return;
  }
  for (int i = 0; i < p.slots; i++) {
    const PrSlot &s = p.slot[i];
    int x = i % 2 ? 124 : 20, y = i < 2 ? 48 : 148, xc = x + 48;
    roundRect(x, y, 96, 94, 10, s.active ? C_HOLD : C_CARD);
    spoolDot(xc, y + 27, 34, s);
    snprintf(t, sizeof(t), "%d. %s", i + 1, s.empty ? "pusty" : s.type);
    int w = widthOf(kFontM, t);
    text(w > 88 ? x + 4 : xc - w / 2, y + 65, kFontM, s.empty ? C_GREY : C_WHITE, t, 88);
    if (s.empty) continue;
    if (s.left < 0) snprintf(t, sizeof(t), "brak danych");
    else snprintf(t, sizeof(t), "%d%%", s.left);
    text(xc - widthOf(kFontS, t) / 2, y + 83, kFontS, s.active ? C_WHITE : C_GREY, t);
  }
}

static void drawParams(const PrinterData &p) {
  textC(32, kFontM, C_WHITE, "Parametry");
  int y = 70;
  auto row = [&](const char *name, const char *v) {
    if (!v[0]) return;
    text(24, y, kFontM, C_GREY, name);
    text(216 - widthOf(kFontM, v), y, kFontM, C_WHITE, v);
    y += 31;
  };
  char t[24];
  auto temp = [&](int now, int set) { if (set > 0) snprintf(t, sizeof(t), "%d / %d°", now, set); else snprintf(t, sizeof(t), "%d°", now); return (const char *)t; };
  row("Dysza", temp(p.nozzle, p.nozzleSet));
  row("Stół", temp(p.bed, p.bedSet));
  if (p.fan >= 0) { snprintf(t, sizeof(t), "%d%%", p.fan); row("Nadmuch", t); }
  row("Prędkość", p.speed);
  if (p.nozzleMm[0]) { snprintf(t, sizeof(t), "%s mm", p.nozzleMm); row("Średnica", t); }
  if (p.wifi[0]) { snprintf(t, sizeof(t), "%d dBm", atoi(p.wifi)); row("Wi-Fi", t); }
}

static int printerPages(const PrinterData &p) { return p.state == PS_OFFLINE ? 1 : p.slots || p.ext.active || p.ext.type[0] ? 3 : 2; }

static void drawPrinter() {              // caly ekran, razem z miejscem naglowka
  PrinterData p;
  if (!printerGet(viewCh, p)) {
    textC(25, kFontM, C_WHITE, "Drukarka 3D");
    mask2x(kIcons[IC_PRINTER], (W - 88) / 2, 52, C_GREY);
    textC(176, kFontM, C_WHITE, *printerError() ? "Brak danych" : "Łączenie...");
    String l[3];
    int n = wrapLines(printerError(), 212, kFontS, l, 3);
    for (int i = 0; i < n; i++) textC(200 + i * 16, kFontS, C_GREY, l[i].c_str());
    homeBar();
    return;
  }
  uint16_t c = printerColor(p);
  int pages = printerPages(p), page = prPage < pages ? prPage : 0;
  ring(p.state == PS_PREPARE ? 8 : p.state == PS_FINISH ? 100 : p.printing() || p.state == PS_FAILED ? p.pct : 0, c, c == C_RED ? C_TRACKRED : C_TRACK);
  char t[64], m[24];
  const int tw = 176;                    // szerokosc gornego napisu: miesci sie miedzy zaokraglonymi rogami
  if (page == 2) drawFilament(p);
  else if (page == 1) drawParams(p);
  else if (p.state == PS_RUN || p.state == PS_PAUSE) {
    textC(32, kFontM, C_WHITE, p.file[0] ? p.file : p.name, tw);
    bigPercent(kTempBig, kFontL, 120, 48, p.pct, C_WHITE);
    if (p.state == PS_PAUSE) {
      textC(142, kFontL, C_RED, "Pauza");
      printerReason(p, t, sizeof(t));
      if (strcmp(t, "Wstrzymany")) textC(168, kFontM, C_WHITE, t, 212);
    } else {
      minutesText(m, sizeof(m), p.minutes);
      textC(142, kFontL, c, m);
      if (p.err[0]) { printerReason(p, t, sizeof(t)); textC(168, kFontM, C_RED, t, 212); }
      else if (p.end[0]) { snprintf(t, sizeof(t), "koniec %s", p.end); textC(168, kFontM, C_WHITE, t); }
    }
    if (p.layers) { snprintf(t, sizeof(t), "warstwa %d z %d", p.layer, p.layers); textC(190, kFontM, C_GREY, t); }
    spoolLine(222, p);
  } else if (p.state == PS_PREPARE) {
    textC(32, kFontM, C_ORANGE, "Przygotowanie", tw);
    if (p.steps) {
      String l[2];
      int n = wrapLines(p.stage, 200, kFontL, l, 2);
      for (int i = 0; i < n; i++) textC(n > 1 ? 72 + i * 28 : 86, kFontL, C_WHITE, l[i].c_str(), 204);
      for (int i = 0; i < p.steps; i++) {
        int y = 138 + i * 28, st = p.step[i].st;
        if (st == 2) { stroke(54, 2 * y - 10, 62, 2 * y - 2, 3, C_GREEN); stroke(62, 2 * y - 2, 78, 2 * y - 20, 3, C_GREEN); }
        else { roundRect(27, y - 12, 13, 13, 6, st ? C_ORANGE : C_GREY); if (!st) roundRect(29, y - 10, 9, 9, 4, C_BLACK); }
        text(50, y, kFontM, st ? C_WHITE : C_GREY, p.step[i].name, 172);
      }
    } else {                             // starszy menedzer: sama nazwa etapu
      mask2x(kIcons[IC_PRINTER], (W - 88) / 2, 60, c);
      textC2L(206, kFontM, 20, C_WHITE, p.stage);
    }
  } else if (p.state == PS_FINISH) {
    textC(32, kFontM, C_WHITE, p.name, tw);
    bigCheck(58, C_GREEN);
    textC(150, kFontL, C_WHITE, "Gotowe");
    textC2L(196, kFontM, 20, C_WHITE, p.file);
    if (p.bed >= 35) { snprintf(t, sizeof(t), "stół stygnie: %d°", p.bed); textC(228, kFontM, C_ORANGE, t); }
  } else if (p.state == PS_FAILED) {
    textC(32, kFontM, C_RED, p.name, tw);
    bigWarning(54, C_RED);
    textC(150, kFontL, C_WHITE, "Przerwany");
    textC2L(196, kFontM, 20, C_WHITE, p.file);
    snprintf(t, sizeof(t), "przy %d%%", p.pct);
    textC(228, kFontM, C_GREY, t);
  } else {
    textC(32, kFontM, C_WHITE, p.name, tw);
    mask2x(kIcons[IC_PRINTER], (W - 88) / 2, 56, c);
    textC(182, kFontL, c, printerWord(p));
    if (p.state != PS_OFFLINE) { snprintf(t, sizeof(t), "dysza %d°, stół %d°", p.nozzle, p.bed); textC(210, kFontM, C_GREY, t); }
  }
  for (int i = 0; pages > 1 && i < pages; i++) roundRect(W / 2 - 3 + (2 * i - pages + 1) * 7, 255, 7, 7, 3, i == page ? C_WHITE : 0x4A8B);
}

static bool toastOn() { return toast.length() && millis() - toastAt < TOAST_MS; }

static void drawList() {
  if (!cfg.chCount && !prN) {
    String l[8];
    int n = wrapLines(cur.empty, 200, kFontM, l, 8);
    for (int i = 0; i < n; i++) textC(HEAD_H + 90 + (i * 2 - n) * 11, kFontM, C_WHITE, l[i].c_str());
  }
  int sc = list.scroll();
  for (int i = 0; i < list.count; i++) {
    int y = list.top + i * list.pitch - sc;
    if (y + CARD_H > sTop && y < sBot) { if (i < prN) drawPrinterCard(i, y); else drawCard(i - prN, y); }
  }
  if (alarms.n) homeBar();      // z dolu mozna wysunac liste budzikow
  if (list.maxScroll() > 0) {   // wskaznik polozenia na liscie
    int total = list.maxScroll() + list.height, bh = (list.height - 24) * list.height / total;
    fillRect(235, list.top + 4 + (list.height - 24 - bh) * sc / list.maxScroll(), 3, bh, C_GREY);
  }
}

// ---------------- Ekran sterowania ----------------
static const int SL_X = 26, SL_W = 188, SL_Y = 118;        // suwak 0-100 %
static const int BT_Y = 178, BT_H = 62;                    // rzad przyciskow
static const int TP_Y = 108, TP_H = 56, TP_W = 56, TP_X[2] = {12, 172};   // termostat: minus i plus

enum Glyph : uint8_t { G_NONE, G_UP, G_DOWN, G_STOP, G_ON, G_OFF };
struct Btn { const char *label; Glyph g; ChanOp op; bool active; };
struct Btns { int n; Btn b[3]; };

static bool canControl(const SuplaUsed &u) { return cfg.touchAct && u.known && !u.offline && suplaStatus.link == SL_OK; }

// Przyciski zalezne od funkcji i stanu kanalu
static Btns buttonsFor(const SuplaUsed &u) {
  switch (u.kind) {
    case CK_GATE:
      if (u.event == CE_NONE) return {1, {{"Otwórz / zamknij", G_NONE, OP_HOLD, false}}};       // bez czujnika: tylko impuls
      return {3, {{"Otwórz", G_UP, OP_A, false}, {"Impuls", G_STOP, OP_HOLD, false}, {"Zamknij", G_DOWN, OP_B, false}}};
    case CK_LOCK: return {1, {{"Otwórz", G_NONE, OP_A, false}}};
    case CK_SWITCH: return {2, {{"Włącz", G_ON, OP_A, u.event == CE_ON}, {"Wyłącz", G_OFF, OP_B, u.event == CE_OFF}}};
    case CK_SHUTTER: return {3, {{"Otwórz", G_UP, OP_A, false}, {"Stop", G_STOP, OP_STOP, false}, {"Zamknij", G_DOWN, OP_B, false}}};
    case CK_VALVE: return {2, {{"Otwórz", G_NONE, OP_A, u.event == CE_ON}, {"Zamknij", G_NONE, OP_B, u.event == CE_OFF}}};
    case CK_HVAC: return {3, {{"Wyłącz", G_OFF, OP_B, u.mode == HM_OFF}, {"Ręcznie", G_ON, OP_MANUAL, u.mode == HM_MANUAL}, {"Program", G_ON, OP_PROGRAM, u.mode == HM_PROGRAM}}};
    default: return {0, {}};
  }
}
static int btnW(int n) { return n == 1 ? 216 : n == 2 ? 104 : 70; }
static int btnX(int n, int i) { return n == 1 ? 12 : n == 2 ? 12 + i * 112 : 10 + i * 75; }

static int slDrag = -1;                 // procent pod palcem albo -1
static int slTarget = -1;               // ustawiony cel, do czasu osiagniecia
static uint32_t slTargetAt = 0;
static int btDown = -1, tpDown = -1;
static int tSet = INT16_MIN;            // termostat: nowa temperatura zadana (dziesiate), INT16_MIN = brak zmian
static bool tSent = false;
static uint32_t tAt = 0;

static void triangle(int cx, int cy, int r, bool up, uint16_t c) {
  for (int j = 0; j <= r; j++) fillRect(cx - j, up ? cy - r / 2 + j : cy + r / 2 - j, 2 * j + 1, 1, c);
}

// Ikona powiekszona 2x z wygladzaniem (interpolacja krycia)
static void mask2x(const Mask &m, int x, int y, uint16_t c) {
  int stride = (m.w + 1) / 2;
  auto at = [&](int i, int j) -> int {
    if (i < 0 || j < 0 || i >= m.w || j >= m.h) return 0;
    uint8_t b = m.data[j * stride + (i >> 1)];
    return (i & 1) ? b & 15 : b >> 4;
  };
  for (int j = 0; j < m.h * 2; j++) {
    int sy = y + j + oy;
    if (sy < sTop || sy >= sBot) continue;
    uint16_t *d = &strip[(sy - sTop) * W];
    int j0 = (j - 1) >> 1, fy = (j & 1) ? 1 : 3;            // srodki pikseli przesuniete o 1/4
    for (int i = 0; i < m.w * 2; i++) {
      int i0 = (i - 1) >> 1, fx = (i & 1) ? 1 : 3;
      int a = (at(i0, j0) * (4 - fx) + at(i0 + 1, j0) * fx) * (4 - fy) + (at(i0, j0 + 1) * (4 - fx) + at(i0 + 1, j0 + 1) * fx) * fy;
      a = (a + 8) / 16;
      if (a && x + i >= 0 && x + i < W) d[x + i] = mix(d[x + i], c, a);
    }
  }
}

static void drawButtons(const SuplaUsed &u, bool live) {
  Btns k = buttonsFor(u);
  for (int i = 0; i < k.n; i++) {
    int x = btnX(k.n, i), bw = btnW(k.n), cx = x + bw / 2;
    const Btn &b = k.b[i];
    roundRect(x, BT_Y, bw, BT_H, 10, live && (btDown == i || b.active) ? C_HOLD : C_CARD);
    uint16_t c = live ? C_WHITE : C_GREY, bg = live && (btDown == i || b.active) ? C_HOLD : C_CARD;
    int gy = BT_Y + 21;
    switch (b.g) {
      case G_UP: case G_DOWN: triangle(cx, gy, 13, b.g == G_UP, c); break;
      case G_STOP: fillRect(cx - 8, gy - 8, 16, 16, c); break;
      case G_ON: roundRect(cx - 9, gy - 9, 18, 18, 9, c); break;
      case G_OFF: roundRect(cx - 9, gy - 9, 18, 18, 9, c); roundRect(cx - 6, gy - 6, 12, 12, 6, bg); break;
      default: break;
    }
    text(cx - widthOf(kFontM, b.label) / 2, b.g == G_NONE ? BT_Y + 37 : BT_Y + 51, kFontM, c, b.label);
  }
  if (k.n && !cfg.touchAct) textC(260, kFontS, C_GREY, "sterowanie wyłączone w ustawieniach");
}

static void homeBar() { roundRect(85, 275, 70, 4, 2, C_GREY); }     // podpowiedz gestu powrotu: przesun od dolu do gory

static void drawControl() {
  SuplaUsed u;
  suplaUsedGet(viewCh, u);
  bool live = canControl(u);
  if (chanHasSlider(u.func)) {
    bool shutter = u.kind == CK_SHUTTER;
    char t[32];
    int shown = slDrag >= 0 ? slDrag : u.pos;
    if (u.offline || !u.known) snprintf(t, sizeof(t), "offline");
    else if (shown < 0) snprintf(t, sizeof(t), "Pozycja nieznana");
    else snprintf(t, sizeof(t), "%d%%", shown);
    textC(76, u.offline || shown < 0 ? kFontM : kFontL, slDrag >= 0 ? C_CYAN : live ? C_WHITE : C_GREY, t);
    if (slDrag < 0 && slTarget >= 0) { snprintf(t, sizeof(t), "cel %d%%", slTarget); textC(95, kFontS, C_CYAN, t); }
    uint16_t fill = !live ? C_GREY : shutter ? C_HOLD : C_YELLOW;
    roundRect(SL_X - 6, SL_Y - 6, SL_W + 12, 12, 6, C_CARD);
    if (shown > 0) roundRect(SL_X - 6, SL_Y - 6, 12 + SL_W * shown / 100, 12, 6, fill);
    if (slDrag < 0 && slTarget >= 0) fillRect(SL_X + SL_W * slTarget / 100 - 1, SL_Y - 14, 3, 28, C_CYAN);
    if (shown >= 0) roundRect(SL_X + SL_W * shown / 100 - 14, SL_Y - 14, 28, 28, 14, live ? C_WHITE : C_GREY);
    const char *l = shutter ? "otwarte" : "0%", *r = shutter ? "zamknięte" : "100%";
    text(20, SL_Y + 32, kFontS, C_GREY, l);
    text(220 - widthOf(kFontS, r), SL_Y + 32, kFontS, C_GREY, r);
  } else {
    bool btn = u.kind != CK_READONLY;
    int y = btn ? 48 : 78;
    mask2x(kIcons[u.icon], (W - 88) / 2, y, stateColor(u));
    const char *st = u.offline ? "offline" : u.kind == CK_READONLY && u.brief[0] ? u.brief : u.state[0] ? u.state : u.known ? "stan nieznany" : "brak danych";
    textC(y + 116, widthOf(kFontL, st) > 216 ? kFontM : kFontL, u.state[0] && !u.offline ? stateColor(u) : C_GREY, st);
  }
  drawButtons(u, live);
  homeBar();
}

static void tempText(char *o, int n, int v) { snprintf(o, n, "%s%d,%d", v < 0 ? "-" : "", abs(v) / 10, abs(v) % 10); }

static void drawHvac() {
  SuplaUsed u;
  suplaUsedGet(viewCh, u);
  bool live = canControl(u);
  char t[48], a[12], b[12];
  if (u.offline || !u.known) textC(76, kFontM, C_GREY, "offline");
  else if (u.hasTemp) { tempText(a, sizeof(a), (int)lroundf(u.temp * 10)); snprintf(t, sizeof(t), "%s °C", a); textC(74, kFontL, C_WHITE, t); }
  else textC(74, kFontM, C_GREY, "brak pomiaru");
  if (!u.offline) textC(93, kFontS, stateColor(u), u.mode == HM_OFF ? "wyłączony" : u.color == CC_ORANGE ? "grzeje" : u.color == CC_CYAN ? "chłodzi" : "czeka");

  bool can = live && u.set.ok;
  for (int i = 0; i < 2; i++) {
    roundRect(TP_X[i], TP_Y, TP_W, TP_H, 10, can && tpDown == i ? C_HOLD : C_CARD);
    uint16_t c = can ? C_WHITE : C_GREY;
    fillRect(TP_X[i] + 18, TP_Y + 26, 21, 4, c);
    if (i) fillRect(TP_X[i] + 26, TP_Y + 18, 4, 21, c);
  }
  if (u.set.ok) {
    bool pend = tSet != INT16_MIN;
    int lo = pend ? tSet : u.set.lo;
    tempText(a, sizeof(a), lo);
    if (u.set.dual) { tempText(b, sizeof(b), lo + u.set.hi - u.set.lo); snprintf(t, sizeof(t), "%s-%s", a, b); }
    else snprintf(t, sizeof(t), "%s°", a);
    textC(TP_Y + 14, kFontS, C_GREY, "zadana");
    textC(TP_Y + 42, u.set.dual ? kFontM : kFontL, pend ? C_CYAN : u.mode == HM_OFF ? C_GREY : C_WHITE, t);
  } else textC(TP_Y + 34, kFontS, C_GREY, "brak zadanej");
  drawButtons(u, live);
  homeBar();
}

static int hitButton(const Btns &k, int x, int y) {
  if (y < BT_Y - 4 || y >= BT_Y + BT_H + 4) return -1;
  for (int i = 0; i < k.n; i++) if (x >= btnX(k.n, i) - 2 && x < btnX(k.n, i) + btnW(k.n) + 3) return i;
  return -1;
}

// Dotyk na ekranie sterowania. true = wyslij polecenie z a. swiped = palec wykonal gest powrotu (przyciski juz nie dzialaja).
static bool controlTouch(bool down, bool edge, bool swiped, int x, int y, uint32_t now, UiAction &a) {
  static bool sliding = false, stopSent = false;
  static int x0 = 0, y0 = 0;
  static uint32_t t0 = 0, repeatAt = 0;
  int s0 = slDrag, b0 = btDown, p0 = tpDown, v0 = tSet;
  bool send = false;
  a.used = viewCh;
  a.param = 0;
  SuplaUsed u;
  suplaUsedGet(viewCh, u);
  Btns k = buttonsFor(u);
  bool live = canControl(u), slider = view == V_CONTROL && chanHasSlider(u.func);

  auto step = [&](int dir) {
    int v = tSet != INT16_MIN ? tSet : u.set.lo;
    v = dir > 0 ? (v >= 0 ? v / 5 + 1 : -((-v - 1) / 5)) * 5 : (v > 0 ? (v - 1) / 5 : -(-v / 5 + 1)) * 5;    // na siatke co 0,5 stopnia
    int hi = u.func == 426 ? 800 : u.func == 425 ? 500 : 400, lo = u.func == 425 ? -500 : 50;
    tSet = v < lo ? lo : v > hi ? hi : v;
    tSent = false;
    tAt = now;
  };

  if (edge) {
    x0 = x; y0 = y; t0 = now;
    stopSent = false;
    sliding = live && slider && y >= SL_Y - 28 && y <= SL_Y + 28;
    btDown = live && !sliding ? hitButton(k, x, y) : -1;
    tpDown = -1;
    if (view == V_HVAC && live && u.set.ok && y >= TP_Y - 6 && y < TP_Y + TP_H + 6) tpDown = x < TP_X[0] + TP_W + 14 ? 0 : x > TP_X[1] - 14 ? 1 : -1;
    if (tpDown >= 0) { step(tpDown ? 1 : -1); repeatAt = now + 500; }
  }
  if (down) {
    if (sliding) {
      int p = (x - SL_X) * 100 / SL_W;
      p = p < 0 ? 0 : p > 100 ? 100 : p;
      slDrag = (y < SL_Y - 70 || y > SL_Y + 70) ? -1 : (p + 2) / 5 * 5;     // skok co 5 %; odsuniecie palca od suwaka = rezygnacja
    }
    if (btDown >= 0 && (swiped || abs(y - y0) > 14 || abs(x - x0) > 30)) btDown = -1;      // przesuniecie palca = rezygnacja
    if (btDown >= 0 && k.b[btDown].op == OP_STOP && !stopSent && now - t0 >= 70) {          // stop nie czeka na puszczenie palca
      a.op = OP_STOP; slTarget = -1; send = stopSent = true;
    }
    if (tpDown >= 0 && (swiped || abs(y - y0) > 30)) tpDown = -1;
    if (tpDown >= 0 && (int32_t)(now - repeatAt) >= 0) { step(tpDown ? 1 : -1); repeatAt = now + 180; }
  } else {
    if (slDrag >= 0) { a.op = OP_SET; a.param = slDrag; slTarget = slDrag; slTargetAt = now; send = true; }
    else if (btDown >= 0 && btDown < k.n && !stopSent) {
      a.op = k.b[btDown].op;
      send = true;
      if (u.kind == CK_SHUTTER) { slTarget = a.op == OP_A ? 0 : a.op == OP_B ? 100 : -1; slTargetAt = now; }
    }
    slDrag = btDown = tpDown = -1;
    sliding = false;
  }
  if (slTarget >= 0) {
    int d = u.pos - slTarget;
    if ((u.pos >= 0 && d >= -1 && d <= 1) || now - slTargetAt > 120000) { slTarget = -1; dirtyList = true; }
  }
  if (tSet != INT16_MIN && tpDown < 0) {
    if (!tSent && now - tAt >= 900 && !send) {     // kilka szybkich dotkniec = jedno polecenie
      a.op = OP_TEMP; a.param = tSet; send = tSent = true; tAt = now;
    } else if (tSent && (u.set.lo == tSet || now - tAt > 15000)) tSet = INT16_MIN;
  }
  if (s0 != slDrag || b0 != btDown || p0 != tpDown || v0 != tSet || send) dirtyList = true;
  return send;
}

// ---------------- Wykres temperatury ----------------
static const int CH_X = 38, CH_W = 192, CH_Y = 104, CH_H = 138;
static int16_t colLo[CH_W], colHi[CH_W];      // najmniejsza i najwieksza wartosc w kolumnie pikseli
static int chMin = 0, chMax = 0, chStep = 0, chLo = 0, chHi = 0;   // dziesiate czesci stopnia
static uint32_t chEnd = 0;                    // koniec osi czasu (UTC)
static int chDays = 7;                        // pokazywany okres; dotkniecie wykresu przelacza
static uint32_t chRev = 0;

static int chartY(int v) { return CH_Y + CH_H - 1 - (int)((int32_t)(v - chMin) * (CH_H - 1) / (chMax - chMin)); }

static void loadChart() {
  SuplaUsed u;
  suplaUsedGet(viewCh, u);
  chEnd = (uint32_t)time(nullptr);
  chRev = historyRev();
  historyColumns(chartId, chEnd, chDays, colLo, colHi, CH_W);
  if (u.hasTemp) {      // biezacy pomiar jako ostatni punkt
    int v = (int)lroundf(u.temp * 10);
    if (v < colLo[CH_W - 1]) colLo[CH_W - 1] = v;
    if (v > colHi[CH_W - 1]) colHi[CH_W - 1] = v;
  }
  chLo = 32767; chHi = -32768;
  for (int i = 0; i < CH_W; i++) {
    if (colHi[i] < colLo[i]) continue;
    if (colLo[i] < chLo) chLo = colLo[i];
    if (colHi[i] > chHi) chHi = colHi[i];
  }
  if (chHi < chLo) { chStep = 0; return; }
  static const int steps[] = {10, 20, 50, 100, 200, 500};
  for (int st : steps) {
    chStep = st;
    chMin = (chLo >= 0 ? chLo / st : -((-chLo + st - 1) / st)) * st;
    chMax = (chHi >= 0 ? (chHi + st - 1) / st : -(-chHi / st)) * st;
    if (chMax - chMin < 2 * st) chMax = chMin + 2 * st;
    if ((chMax - chMin) / st <= 5) break;
  }
}

static void drawChart() {
  homeBar();
  SuplaUsed u;
  suplaUsedGet(viewCh, u);
  char t[48], a[12], b[12];
  if (u.hasTemp) { tempText(a, sizeof(a), (int)lroundf(u.temp * 10)); snprintf(t, sizeof(t), "%s °C", a); text(16, 72, kFontL, C_CYAN, t); }
  else text(16, 68, kFontM, C_GREY, u.offline ? "offline" : "brak pomiaru");
  HistState hs = historyState(chartId);
  snprintf(t, sizeof(t), "%s%s", chDays == 1 ? "24 godziny" : chDays == 7 ? "7 dni" : "30 dni", hs == HS_LOADING ? ", pobieram..." : hs == HS_FAILED ? ", zapis własny" : "");
  text(16, 92, kFontS, hs == HS_LOADING ? C_YELLOW : C_GREY, t);
  if (!chStep) { textC(170, kFontM, C_GREY, "Brak danych"); return; }
  tempText(a, sizeof(a), chLo); tempText(b, sizeof(b), chHi);
  snprintf(t, sizeof(t), "maks. %s", b); text(224 - widthOf(kFontS, t), 58, kFontS, C_GREY, t);
  snprintf(t, sizeof(t), "min. %s", a); text(224 - widthOf(kFontS, t), 73, kFontS, C_GREY, t);

  for (int v = chMin; v <= chMax; v += chStep) {
    int y = chartY(v);
    fillRect(CH_X, y, CH_W, 1, C_CARD);
    snprintf(t, sizeof(t), "%d°", v / 10);
    text(CH_X - 4 - widthOf(kFontS, t), y + 4, kFontS, C_GREY, t);
  }
  // os czasu: godziny (24 h), dni tygodnia (7 dni) albo daty (30 dni)
  static const char *const day[] = {"nd", "pn", "wt", "śr", "cz", "pt", "so"};
  int32_t span = chDays * 86400;
  time_t start = (time_t)chEnd - span;
  struct tm tm;
  localtime_r(&start, &tm);
  tm.tm_hour = tm.tm_min = tm.tm_sec = 0;
  int stepH = chDays == 1 ? 6 : 24;
  for (int d = 0; d < (chDays == 1 ? 9 : chDays + 2); d++) {
    struct tm q = tm;
    q.tm_hour = chDays == 1 ? d * stepH : 0;
    q.tm_mday += chDays == 1 ? 0 : d;
    q.tm_isdst = -1;
    time_t m0 = mktime(&q);
    if (chDays == 30 && q.tm_wday != 1) continue;                      // miesiac: linia i data w kazdy poniedzialek
    int x = CH_X + (int)((int64_t)(m0 - start) * (CH_W - 1) / span);
    if (x > CH_X && x < CH_X + CH_W) fillRect(x, CH_Y, 1, CH_H, C_CARD);
    if (chDays == 7) { snprintf(t, sizeof(t), "%s", day[q.tm_wday]); x += CH_W / 14; }     // nazwa dnia na srodku doby
    else if (chDays == 1) snprintf(t, sizeof(t), "%d:00", q.tm_hour);
    else snprintf(t, sizeof(t), "%d.%02d", q.tm_mday, q.tm_mon + 1);
    int tw = widthOf(kFontS, t);
    if (x - tw / 2 >= CH_X - 8 && x + tw / 2 <= CH_X + CH_W + 2) text(x - tw / 2, CH_Y + CH_H + 14, kFontS, C_GREY, t);
  }
  const int join = chDays == 1 ? 6 : 2;       // najwieksza przerwa miedzy sasiednimi punktami, ktora jeszcze laczy linia
  int prev = -1, px = 0;
  for (int i = 0; i < CH_W; i++) {
    if (colHi[i] < colLo[i]) continue;
    int y0 = chartY(colHi[i]), y1 = chartY(colLo[i]);
    if (prev >= 0 && i - px <= join) {        // polacz z poprzednim punktem, ale nie przez luke w danych
      if (prev < y0) y0 = prev;
      if (prev > y1) y1 = prev;
    }
    int mid = chartY((colHi[i] + colLo[i]) / 2);
    if (prev >= 0 && i - px > 1 && i - px <= join) {    // rzadkie punkty: odcinek ukosny zamiast schodkow
      for (int k = 1; k < i - px; k++) fillRect(CH_X + px + k, prev + (mid - prev) * k / (i - px) - 1, 1, 2 + abs(mid - prev) / (i - px), C_CYAN);
      y0 = chartY(colHi[i]); y1 = chartY(colLo[i]);
    }
    fillRect(CH_X + i, y0 - 1, 1, y1 - y0 + 2, C_CYAN);
    prev = mid;
    px = i;
  }
  if (px == CH_W - 1) roundRect(CH_X + CH_W - 4, prev - 3, 7, 7, 3, C_WHITE);
}

static void openView(View v, int i) {
  view = v;
  viewCh = i;
  viewTouchAt = millis();
  slDrag = slTarget = btDown = tpDown = -1;
  tSet = INT16_MIN;
  if (v == V_CHART) {
    SuplaUsed u;
    chartId = suplaUsedGet(i, u) ? u.tempId : 0;
    chartBack = u.kind == CK_HVAC;
    chDays = cfg.chartDays;
    historyRequest(chartId, chDays);
    loadChart();
  }
  if (v == V_LIST) list.block();
  dirtyHead = dirtyList = true;
}

static void drawHead() {
  if (toastOn()) {     // komunikat zaslania tylko naglowek, zeby lista i stan kanalow byly caly czas widoczne
    String l[2];
    int n = wrapLines(toast, 204, kFontM, l, 2);
    roundRect(8, 0, 224, HEAD_H - 2, 10, C_TOAST);
    for (int i = 0; i < n; i++) textC(n > 1 ? 15 + i * 16 : 23, kFontM, C_WHITE, l[i].c_str());
    return;
  }
  if (view == V_PRINTER) { drawPrinter(); return; }      // linia dookola obejmuje tez naglowek
  if (view != V_LIST) {
    SuplaUsed u;
    suplaUsedGet(viewCh, u);
    textC(25, kFontM, C_WHITE, u.name);
    return;
  }
  mask(kLogoSmall, 14, 6, C_GREEN);
  text(50, 26, kFontM, C_WHITE, cur.linkText.c_str(), 130);
  text(222 - widthOf(kFontM, cur.clock.c_str()), 26, kFontM, C_GREY, cur.clock.c_str());
}

static void drawStatus() {
  mask(kLogoBig, (W - kLogoBig.w) / 2, 8, C_GREEN);
  textC(136, kFontL, C_WHITE, cur.title.c_str());
  int y = 152;
  for (const UiRow &r : cur.rows) {
    if (!r.value.length()) continue;
    roundRect(18, y + 1, 8, 8, 4, r.color);
    text(32, y + 9, kFontS, C_GREY, r.label.c_str());
    String l[2];
    int n = wrapLines(r.value, r.bars >= 0 ? 158 : 196, kFontM, l, 2);
    for (int i = 0; r.bars >= 0 && i < 4; i++) {
      int h = 5 + i * 4;
      fillRect(196 + i * 7, y + 26 - h, 5, h, i >= r.bars ? C_CARD : r.bars >= 3 ? C_GREEN : r.bars == 2 ? C_ORANGE : C_RED);
    }
    for (int i = 0; i < n; i++) text(32, y + 25 + i * 16, kFontM, C_WHITE, l[i].c_str());
    y += 32 + (n - 1) * 16;
  }
  if (cur.hint.length()) textC(270, kFontS, C_GREY, cur.hint.c_str());
}

static void setBacklight(int pct) { ledcWrite(LCD_BL, 255 * pct / 100); }

void uiBegin() {
  if (!gfx->begin()) Serial.println("gfx->begin() nie powiodlo sie");
  gfx->fillScreen(C_BLACK);
  ledcAttach(LCD_BL, 5000, 8);
  setBacklight(cfg.brightness);
  list.top = HEAD_H;
  list.height = H - HEAD_H;
  list.pitch = CARD_H + CARD_GAP;
  list.gap = CARD_GAP;
  dimmer.timeoutMs = (uint32_t)cfg.dimSec * 1000UL;
}

void uiConfigChanged() {
  dimmer.timeoutMs = (uint32_t)cfg.dimSec * 1000UL;
  dimmer.wake(millis());
  openView(V_LIST, 0);   // lista mogla sie zmienic pod palcem
  dirtyList = true;
  saverActivity();
}

void uiSettingsChanged(bool light) {
  dimmer.timeoutMs = (uint32_t)cfg.dimSec * 1000UL;
  if (light) dimmer.wake(millis());
}

void uiWake() { dimmer.wake(millis()); }

void uiToast(const String &msg) {
  toast = msg;
  toastAt = millis();
  dirtyHead = true;
  saverActivity();
}

static int updPct = -1;
static void drawUpdate() {
  mask(kLogoBig, (W - kLogoBig.w) / 2, 24, C_GREEN);
  textC(160, kFontM, C_WHITE, updPct >= 100 ? "Uruchamiam ponownie..." : "Aktualizacja");
  roundRect(20, 180, 200, 14, 7, C_CARD);
  if (updPct > 0) roundRect(20, 180, 14 + 186 * updPct / 100, 14, 7, C_GREEN);
  char t[8];
  snprintf(t, sizeof(t), "%d%%", updPct < 0 ? 0 : updPct);
  textC(222, kFontL, C_WHITE, t);
  textC(262, kFontS, C_GREY, "Nie wyłączaj zasilania");
}
void uiUpdate(int percent) {
  updPct = percent;
  if (percent < 0) { first = true; curtain = curtainTo = 0; return; }      // nastepne uiRender() narysuje wszystko od nowa
  dimmer.wake(millis());
  setBacklight(cfg.brightness);
  paint(0, H, drawUpdate);
}

// ---------------- Strona aktualizacji (klawisz BOOT) ----------------
static bool updOpen = false, updBtnDown = false, updHold = false;   // updHold: palec, ktory wysunal strone, musi sie oderwac
static int updX = 0;                     // ile kolumn od prawej zakrywa: 0 = schowana, W = cala
static uint32_t updTouchAt = 0, updRev = 0;

static const char *updButton() {       // napis na przycisku albo nullptr, gdy nie ma co nacisnac
  if (cur.holdTitle.length()) return nullptr;      // ekran odliczania BOOT zaslania przycisk
  switch (updaterState()) {
    case UP_AVAILABLE: return "Aktualizuj";
    case UP_CHECKING: case UP_DOWNLOADING: case UP_DONE: return nullptr;
    default: return "Sprawdź";
  }
}

static void drawUpdPage() {
  if (cur.holdTitle.length()) {
    if (cur.holdDanger) fillRect(0, 0, W, 6, C_RED);
    textC(40, kFontM, cur.holdDanger ? C_RED : C_WHITE, cur.holdTitle.c_str());
    int y = 84;
    if (cur.holdLeft > 0) { textC(94, kFontL, C_WHITE, (String(cur.holdLeft) + " s").c_str()); y = 134; }
    String l[7];
    int n = wrapLines(cur.holdText, 216, kFontM, l, 7);
    for (int i = 0; i < n; i++) textC(y + i * 20, kFontM, cur.holdDanger ? C_WHITE : C_GREY, l[i].c_str());
    return;
  }
  textC(25, kFontM, C_WHITE, "Aktualizacja");
  textC(62, kFontS, C_GREY, "zainstalowana wersja");
  textC(90, kFontL, C_WHITE, APP_VERSION);
  UpdState s = updaterState();
  String t;
  uint16_t c = C_WHITE;
  switch (s) {
    case UP_CHECKING: t = "Sprawdzam..."; c = C_YELLOW; break;
    case UP_CURRENT: t = "Masz najnowszą wersję"; c = C_GREEN; break;
    case UP_AVAILABLE: t = "Dostępna nowa wersja " + updaterVersion(); c = C_CYAN; break;
    case UP_DOWNLOADING: t = "Pobieram wersję " + updaterVersion(); break;
    case UP_DONE: t = "Uruchamiam ponownie..."; c = C_GREEN; break;
    case UP_ERROR: t = updaterMessage(); c = C_ORANGE; break;
    default: t = "Sprawdź, czy jest nowsza wersja"; c = C_GREY; break;
  }
  String l[4];
  int n = wrapLines(t, 212, kFontM, l, 3);
  for (int i = 0; i < n; i++) textC(124 + i * 18, kFontM, c, l[i].c_str());
  if (s == UP_DOWNLOADING || s == UP_DONE) {
    int p = updaterPercent();
    roundRect(20, 180, 200, 14, 7, C_CARD);
    if (p > 0) roundRect(20, 180, 14 + 186 * p / 100, 14, 7, C_GREEN);
    char b[8];
    snprintf(b, sizeof(b), "%d%%", p);
    textC(222, kFontL, C_WHITE, b);
    textC(262, kFontS, C_GREY, "Nie wyłączaj zasilania");
    return;
  }
  const char *b = updButton();
  roundRect(12, BT_Y, 216, BT_H, 10, !b ? C_CARD : updBtnDown ? C_HOLD : s == UP_AVAILABLE ? C_GREEN : C_CARD);
  textC(BT_Y + 37, kFontM, !b ? C_GREY : s == UP_AVAILABLE && !updBtnDown ? C_BLACK : C_WHITE, b ? b : "Sprawdzam...");
  if (cur.hint.length()) textC(262, kFontS, C_GREY, cur.hint.c_str());      // takze odliczanie przy trzymaniu BOOT
  homeBar();
}

// ---------------- Wysuwane z dolu: ostrzezenie o otwarciu, dzwoniacy budzik lub przypomnienie, lista budzikow ----------------
enum Sheet : uint8_t { SH_WARN, SH_RING, SH_PRINT, SH_LIST };
static Sheet sheet = SH_WARN;            // co jest na wysuwanym ekranie
static bool listOpen = false;            // lista budzikow wysunieta gestem
static uint32_t listAt = 0, sheetRev = 0;
static Alarm ringRow;                    // tresc zostaje na czas zjezdzania
static int ringKey = 0, alarmTap = -1;
static TouchList alist;
int uiRingKey() { int k = ringKey; ringKey = 0; return k; }
int uiAlarmTapped() { int k = alarmTap; alarmTap = -1; return k; }

static bool warnOn = false, warnTouched = false, warnArmed = false;
static int warnBtn = -1;                 // wcisniety klawisz
static int warnY = 0;                    // ile wierszy od dolu zakrywa: 0 = schowane, H = cale
static UiModel::Warn warnRow[3];         // tresc zostaje na czas zjezdzania w dol
static int warnRows = 0;
static const int WB_Y = 224, WB_H = 52;  // klawisz
bool uiWarnTouched() { bool t = warnTouched; warnTouched = false; return t; }

static bool prOk = false;                // nacisnieto OK na powiadomieniu o wydruku
static PrEvent prEv = PE_NONE;           // tresc zostaje na czas zjezdzania
static String prName, prWhat, prNote, prSince, prHot;
static uint8_t prRing = 0;
bool uiPrinterOk() { bool t = prOk; prOk = false; return t; }

// Klawisz na powiadomieniu o wydruku jest wyzej i wezszy, bo dookola biegnie linia postepu
static int keyY() { return sheet == SH_PRINT ? 200 : WB_Y; }
static int keyH() { return sheet == SH_PRINT ? 48 : WB_H; }
static int sheetKeys() { return sheet == SH_RING ? 2 : 1; }
static void sheetButton(int i, int n, const char *label) {
  int in = sheet == SH_PRINT ? 16 : 0, w = n == 1 ? 216 - 2 * in : 106, x = 12 + in + i * 110;
  roundRect(x, keyY(), w, keyH(), 10, warnBtn == i ? C_HOLD : C_TOAST);
  text(x + (w - widthOf(kFontM, label)) / 2, keyY() + keyH() / 2 + 6, kFontM, C_WHITE, label);
}

static void drawWarn() {
  int n = warnRows > 3 ? 3 : warnRows;
  fillRect(0, 0, W, 36, C_RED);
  textC(24, kFontM, C_WHITE, warnRows > 3 ? ("Nadal otwarte: " + String(warnRows)).c_str() : "Nadal otwarte!");
  if (n == 1) {
    mask2x(kIcons[warnRow[0].icon], (W - 88) / 2, 46, C_RED);
    String l[2];
    int k = wrapLines(warnRow[0].name, 216, kFontM, l, 2);
    for (int i = 0; i < k; i++) textC(154 + i * 19, kFontM, C_WHITE, l[i].c_str());
    textC(k > 1 ? 208 : 194, kFontL, C_WHITE, warnRow[0].since.c_str());
  } else {
    for (int i = 0; i < n; i++) {
      int y = 41 + i * 60;
      roundRect(8, y, 224, 56, 10, C_CARD);
      mask(kIcons[warnRow[i].icon], 16, y + 6, C_RED);
      text(72, y + 23, kFontM, C_WHITE, warnRow[i].name.c_str(), 152);
      text(72, y + 45, kFontM, C_ORANGE, warnRow[i].since.c_str(), 152);
    }
  }
  sheetButton(0, 1, "Wycisz");
}

static void drawPrintSheet() {
  bool done = prEv == PE_DONE;
  uint16_t c = done ? C_GREEN : C_RED;
  ring(prRing, c, done ? C_TRACK : C_TRACKRED);
  textC(32, kFontM, done ? C_WHITE : C_RED, prName.c_str(), 176);
  if (done) {
    bigCheck(46, c);
    textC(122, kFontL, C_WHITE, "Gotowe");
    textC(146, kFontM, C_WHITE, prWhat.c_str(), 208);
    textC(166, kFontM, C_GREY, prNote.c_str(), 208);
    textC(188, kFontM, C_ORANGE, prHot.c_str(), 208);
  } else {
    String l[3];
    const GFXfont *f = &kFontL;
    int n = wrapLines(prWhat, 208, kFontL, l, 3);
    if (n > 2) n = wrapLines(prWhat, 208, *(f = &kFontM), l, 2);      // dlugi opis: mniejsza czcionka
    bigWarning(n > 1 ? 40 : 46, c);
    for (int i = 0; i < n; i++) textC(n > 1 ? 114 + i * 26 : 126, *f, C_WHITE, l[i].c_str(), 212);
    textC(n > 1 ? 162 : 154, kFontM, C_WHITE, prNote.c_str(), 208);
    textC(n > 1 ? 184 : 178, kFontM, C_GREY, prSince.c_str(), 208);
  }
  sheetButton(0, 1, "OK");
}

static void digit7(int x, int y, int d);
static void drawDigits(int y, bool colon);
static void drawRing() {
  const Alarm &a = ringRow;
  fillRect(0, 0, W, 36, a.reminder ? C_CYAN : C_GREEN);
  textC(24, kFontM, C_BLACK, a.reminder ? "Przypomnienie" : "Budzik");
  String l[4];
  if (a.reminder) {
    int n = wrapLines(a.text, 212, kFontL, l, 4);
    const GFXfont &f = widthOf(kFontL, a.text) > 212 * 4 ? kFontM : kFontL;
    if (&f == &kFontM) n = wrapLines(a.text, 212, kFontM, l, 4);
    for (int i = 0; i < n; i++) textC(124 + (2 * i - n + 1) * 15 , f, C_WHITE, l[i].c_str());
    char t[32];
    snprintf(t, sizeof(t), "ustawione na %d:%02d", a.minute / 60, a.minute % 60);
    textC(212, kFontS, C_GREY, t);
  } else {
    drawDigits(56, true);
    int n = wrapLines(a.text, 216, kFontM, l, 2);
    for (int i = 0; i < n; i++) textC(n > 1 ? 172 + i * 20 : 184, kFontM, C_WHITE, l[i].c_str());
  }
  char z[24];
  snprintf(z, sizeof(z), a.reminder ? "Za %d min" : "Drzemka", cfg.alSnooze);
  sheetButton(0, 2, z);
  sheetButton(1, 2, a.reminder ? "OK" : "Wyłącz");
}

static const int AL_Y = 40, AL_H = 178, AL_ROW = 54;
static void drawAlarms() {
  for (int i = 0; i < alarms.n; i++) {
    int y = AL_Y + i * (AL_ROW + 6) - alist.scroll();
    if (y + oy + AL_ROW <= sTop || y + oy >= sBot) continue;
    const Alarm &a = alarms.a[i];
    roundRect(8, y, 224, AL_ROW, 10, alist.pressed() == i ? C_TOAST : C_CARD);
    char t[8], d[40];
    snprintf(t, sizeof(t), "%d:%02d", a.minute / 60, a.minute % 60);
    text(16, y + 26, kFontL, a.on ? C_WHITE : C_GREY, t);
    alarmDays(a, d, sizeof(d));
    int dx = 16 + widthOf(kFontL, t) + 8;
    text(dx, y + 25, kFontS, a.on ? C_CYAN : C_GREY, d, 182 - dx);
    text(16, y + 45, kFontM, C_GREY, a.text[0] ? a.text : a.reminder ? "przypomnienie" : "budzik", 164);
    roundRect(186, y + 16, 40, 22, 11, a.on ? C_GREEN : 0x4A69);                 // przelacznik
    roundRect(a.on ? 206 : 188, y + 18, 18, 18, 9, C_WHITE);
  }
  if (alist.maxScroll() > 0) {
    int total = alist.maxScroll() + AL_H, bh = AL_H * AL_H / total;
    fillRect(235, AL_Y + (AL_H - bh) * alist.scroll() / alist.maxScroll(), 3, bh, C_GREY);
  }
  fillRect(0, 0, W, AL_Y - 4, C_BLACK);
  textC(24, kFontM, C_WHITE, "Budziki i przypomnienia");
  fillRect(0, AL_Y + AL_H, W, H - AL_Y - AL_H, C_BLACK);
  sheetButton(0, 1, "Zamknij");
}
static void drawSheet() { if (sheet == SH_RING) drawRing(); else if (sheet == SH_LIST) drawAlarms(); else if (sheet == SH_PRINT) drawPrintSheet(); else drawWarn(); }

// Przejmuje tresc z danych ekranu; false = nic sie nie zmienilo
static bool takeWarn(const UiModel &m) {
  bool diff = m.warnCount != warnRows;
  for (int i = 0; i < 3 && i < m.warnCount; i++) {
    diff |= m.warn[i].name != warnRow[i].name || m.warn[i].since != warnRow[i].since || m.warn[i].icon != warnRow[i].icon;
    warnRow[i] = m.warn[i];
  }
  warnRows = m.warnCount;
  return diff;
}

bool uiUpdateOpen() { return updOpen; }
void uiShowUpdate(bool on) {
  dimmer.wake(millis());
  updTouchAt = millis();
  if (updOpen == on) return;
  updOpen = on;                          // sama strona wjezdza i zjezdza w uiTick()
  updBtnDown = false;
  updHold = true;
  activeAt = millis();
}

// ---------------- Zsuwany ekran stanu ----------------
static bool headTap = false;             // dotknieto i puszczono naglowek (bez zsuwania ekranu stanu)
static bool curtainDone = false;         // czekamy na oderwanie palca po zwinieciu

static void drawSaver();
static void drawBody() {
  if (view == V_LIST) drawList();
  else if (view == V_CONTROL) drawControl();
  else if (view == V_HVAC) drawHvac();
  else if (view == V_PRINTER) drawPrinter();
  else drawChart();
}
// To, co jest pod spodem wysuwanego ekranu, dla jednego paska (nie przekracza granicy HEAD_H)
static void drawBase() {
  if (warnOn && warnY == H) drawSheet();
  else if (cur.showStatus) drawStatus();
  else if (curtain) { drawStatus(); homeBar(); }
  else if (saver) drawSaver();
  else if (sTop < HEAD_H) drawHead();
  else drawBody();
}
// Rysuje od wiersza from w dol: spod, a na nim draw() przesuniete o dx i dy
template <typename F> static void paintOver(int from, int dx, int dy, F draw) {
  for (int s = from; s < H;) {
    int limit = s < HEAD_H ? HEAD_H : s < dy ? dy : H;
    sTop = s;
    sBot = s + STRIP > limit ? limit : s + STRIP;
    memset(strip, 0, sizeof(strip));
    if (dx || s < dy) drawBase();
    if (s >= dy) {
      fillRect(dx, sTop, W - dx, sBot - sTop, C_BLACK);
      ox = dx;
      oy = dy;
      draw();
      ox = oy = 0;
    }
    gfx->draw16bitRGBBitmap(0, sTop, strip, W, sBot - sTop);
    s = sBot;
  }
}

static void paintCurtain() {
  for (int s = 0; s < H;) {
    int limit = s < curtain ? curtain : s < HEAD_H ? HEAD_H : H;       // pasek nie moze przekroczyc granicy ekranow
    sTop = s;
    sBot = s + STRIP > limit ? limit : s + STRIP;
    memset(strip, 0, sizeof(strip));
    if (s < curtain) { oy = curtain - H; drawStatus(); homeBar(); oy = 0; }
    else if (s < HEAD_H) drawHead();
    else drawBody();
    gfx->draw16bitRGBBitmap(0, sTop, strip, W, sBot - sTop);
    s = sBot;
  }
}

// ---------------- Wygaszacz: zegar i pogoda, wysuwany z lewej ----------------
static const int CK_Y1 = 48, CK_Y2 = 88, CK_H = 84;      // zegar: z pogoda i bez niej

// Cyfra siedmiosegmentowa 46x84; zgaszone segmenty ledwie widoczne, jak w prawdziwym zegarze. d: 0-9, 10 = kreska
static void digit7(int x, int y, int d) {
  static const uint8_t SEG[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40};   // bity: a b c d e f g
  const int w = 46, h = CK_H, t = 9, half = h / 2;
  for (int s = 0; s < 7; s++) {
    uint16_t c = SEG[d] >> s & 1 ? C_GREEN : 0x08A1;
    if (s == 0 || s == 3 || s == 6) {                // poziome, ze scietymi koncami
      int cy = y + (s == 0 ? t / 2 : s == 3 ? h - 1 - t / 2 : half);
      for (int k = -(t / 2); k <= t / 2; k++) fillRect(x + 6 + abs(k), cy + k, w - 12 - 2 * abs(k), 1, c);
    } else {                                         // pionowe
      int cx = x + (s == 1 || s == 2 ? w - 1 - t / 2 : t / 2), y0 = y + (s == 1 || s == 5 ? 6 : half + 2), n = half - 7;
      for (int k = -(t / 2); k <= t / 2; k++) fillRect(cx + k, y0 + abs(k), 1, n - 2 * abs(k), c);
    }
  }
}
static int clockY() { return cur.wxOn || cur.prOn ? CK_Y1 : CK_Y2; }
static void drawDigits(int y, bool steady) {
  static const int X[] = {13, 65, 0, 129, 181};
  for (int i = 0; i < 5; i++) {
    if (i == 2) continue;
    char c = cur.clock.length() == 5 ? cur.clock[i] : '-';
    digit7(X[i], y, c >= '0' && c <= '9' ? c - '0' : 10);
  }
  if (steady || cur.clock.length() != 5 || millis() / 1000 % 2 == 0)
    for (int k = 0; k < 2; k++) roundRect(115, y + 24 + k * 28, 10, 10, 3, C_GREEN);
}
static void drawClock() { drawDigits(clockY(), false); }
// Temperatura wysrodkowana w x; znak stopnia nie przesuwa liczby
static void drawTemp(const Mask *set, int x, int y, int t10) {
  char t[12];
  weatherTemp(t, sizeof(t), t10);
  auto glyph = [&](char c) -> const Mask & { return set[c == '-' ? 10 : c == ',' ? 12 : c - '0']; };
  int tw = set[11].w;
  for (const char *p = t; *p; p++) tw += glyph(*p).w;
  x -= tw / 2 - set[11].w / 4;
  for (const char *p = t; *p; p++) { const Mask &m = glyph(*p); mask(m, x, y, C_WHITE); x += m.w; }
  mask(set[11], x, y, C_WHITE);
}
static void textC2(int xc, int y, const GFXfont &f, uint16_t c, const char *s) { text(xc - widthOf(f, s) / 2, y, f, c, s); }
static void drawSaver() {
  textC(clockY() - 18, widthOf(kFontM, cur.date.c_str()) > W - 24 ? kFontS : kFontM, C_WHITE, cur.date.c_str());
  drawClock();
  if (cur.prOn) {          // trwa wydruk: postep zamiast pogody
    bigPercent(kTempDigits, kFontM, 62, 158, cur.prPct, C_WHITE);
    textC2(170, 174, kFontM, C_WHITE, cur.prLeft.c_str());
    textC2(170, 194, kFontS, C_GREY, cur.prEnd.c_str());
    progressBar(20, 212, 200, 10, cur.prPct, C_GREEN);
    textC(244, kFontM, C_GREY, cur.prFile.c_str());
    return;
  }
  if (!cur.wxOn) return;
  const WeatherData &w = cur.wx;
  if (cur.wxSensor) {      // czujnik SUPLA: sama temperatura i nazwa
    if (cur.wxOk) drawTemp(kTempBig, 120, 158, w.temp10);
    else textC(194, kFontM, C_GREY, "brak odczytu");
    textC(246, kFontM, C_GREY, cur.city.c_str());
    return;
  }
  const int ix = 26, iy = 144;
  WxIcon k = weatherIcon(w.code);
  if (k == WX_CLEAR) mask(w.day ? kWxSun : kWxMoon, ix, iy, C_YELLOW);
  else {
    if (k == WX_PARTLY) mask(w.day ? kWxSunBack : kWxMoonBack, ix, iy, C_YELLOW);
    mask(kWxCloud, ix, iy, k == WX_PARTLY || k == WX_FOG ? 0xD6BA : C_GREY);
    if (k == WX_RAIN) mask(kWxRain, ix, iy, C_CYAN);
    if (k == WX_SNOW) mask(kWxSnow, ix, iy, C_WHITE);
    if (k == WX_STORM) mask(kWxBolt, ix, iy, C_YELLOW);
    if (k == WX_FOG) mask(kWxFog, ix, iy, C_GREY);
  }
  drawTemp(kTempDigits, 166, 158, w.temp10);
  if (w.range) {
    char r[32];
    snprintf(r, sizeof(r), "od %d° do %d°", w.lo, w.hi);
    text(166 - widthOf(kFontS, r) / 2, 212, kFontS, C_GREY, r);
  }
  textC(240, kFontM, C_WHITE, weatherText(w.code));
  textC(262, kFontM, C_GREY, cur.city.c_str());
}
static bool sameSaver(const UiModel &a, const UiModel &b) {
  return a.clock == b.clock && a.date == b.date && a.city == b.city && a.prOn == b.prOn && (!a.prOn || (a.prPct == b.prPct && a.prLeft == b.prLeft && a.prFile == b.prFile && a.prEnd == b.prEnd)) && a.wxOn == b.wxOn && a.wxSensor == b.wxSensor && a.wxOk == b.wxOk &&
         (!a.wxOn || (a.wx.temp10 == b.wx.temp10 && a.wx.code == b.wx.code && a.wx.day == b.wx.day && a.wx.range == b.wx.range && a.wx.lo == b.wx.lo && a.wx.hi == b.wx.hi));
}
static void paintSaver() {
  for (int s = 0; s < H;) {
    int limit = s < HEAD_H ? HEAD_H : H;
    sTop = s;
    sBot = s + STRIP > limit ? limit : s + STRIP;
    memset(strip, 0, sizeof(strip));
    if (saver < W) { if (s < HEAD_H) drawHead(); else drawBody(); }
    if (saver > 0) {
      fillRect(0, sTop, saver, sBot - sTop, C_BLACK);
      ox = saver - W;
      drawSaver();
      ox = 0;
    }
    gfx->draw16bitRGBBitmap(0, sTop, strip, W, sBot - sTop);
    s = sBot;
  }
}

// Czy na wybranych kanalach zmienil sie stan inny niz pomiar. Pierwszy odczyt i powrot po braku lacznosci sie nie licza.
static bool statesChanged() {
  static uint32_t id[MAX_USED] = {0};
  static uint8_t ev[MAX_USED] = {0};
  bool changed = false;
  for (int i = 0; i < cfg.chCount; i++) {
    SuplaUsed u;
    uint8_t e = suplaUsedGet(i, u) && u.known && !u.offline && u.kind != CK_HVAC && suplaStatus.link == SL_OK ? (uint8_t)u.event : (uint8_t)CE_NONE;
    if (id[i] != cfg.ch[i].id) { id[i] = cfg.ch[i].id; ev[i] = CE_NONE; }
    if (e == CE_NONE) continue;
    if (ev[i] != CE_NONE && ev[i] != e) changed = true;
    ev[i] = e;
  }
  return changed;
}

static bool sameRows(const UiModel &a, const UiModel &b) {
  for (int i = 0; i < 3; i++)
    if (a.rows[i].label != b.rows[i].label || a.rows[i].value != b.rows[i].value || a.rows[i].color != b.rows[i].color || a.rows[i].bars != b.rows[i].bars) return false;
  return true;
}

void uiRender(const UiModel &m) {
  if (updPct >= 0) return;
  bool hint = m.hint != cur.hint || m.holdTitle != cur.holdTitle || m.holdText != cur.holdText || m.holdLeft != cur.holdLeft;
  if (updOpen || updX) {   // strona aktualizacji zaslania wszystko, dane zapamietaj na pozniej
    cur = m;
    first = false;
    if (updX == W && updOpen && (hint || updRev != updaterRev())) { updRev = updaterRev(); paint(0, H, drawUpdPage); }
    return;
  }
  int ring = alarms.ringing();
  if (!alarms.n) listOpen = false;
  Sheet want = ring >= 0 ? SH_RING : m.warnCount > 0 && !m.showStatus ? SH_WARN : m.prEvent != PE_NONE && !m.showStatus ? SH_PRINT : SH_LIST;
  bool show = want != SH_LIST || (listOpen && !m.showStatus);
  if (show && want != SH_LIST) listOpen = false;
  if (show && !m.showStatus && (saver || saverTo)) saverActivity();      // najpierw wygaszacz zjezdza w lewo
  else if (show) {
    activeAt = millis();
    bool diff = want != sheet || sheetRev != alarms.rev || (want == SH_RING && m.clock != cur.clock);
    if (want == SH_WARN) diff = takeWarn(m) || want != sheet;
    if (want == SH_RING) ringRow = alarms.a[ring];
    if (want == SH_PRINT) {
      diff = want != sheet || prEv != m.prEvent || prWhat != m.prWhat || prNote != m.prNote || prName != m.prName || prSince != m.prSince || prHot != m.prHot || prRing != m.prRing;
      if (prEv != m.prEvent || prName != m.prName || prWhat != m.prWhat) { warnArmed = false; warnBtn = -1; }      // inne powiadomienie pod palcem: OK trzeba nacisnac od nowa
      prEv = m.prEvent; prName = m.prName; prWhat = m.prWhat; prNote = m.prNote; prSince = m.prSince; prHot = m.prHot; prRing = m.prRing;
    }
    sheetRev = alarms.rev;
    cur = m;
    first = false;
    if (!warnOn || want != sheet) { warnArmed = warnTouched = prOk = false; warnBtn = -1; ringKey = 0; }
    sheet = want;
    if (!warnOn) warnOn = true;
    else if (diff && warnY == H) paint(0, H, drawSheet);
    return;
  }
  if (m.showStatus && sheet != SH_RING && (warnOn || warnY)) { warnOn = listOpen = false; warnY = 0; first = true; }
  if (warnOn || warnY) {   // koniec: zjezdza w dol
    warnOn = false;
    cur = m;
    return;
  }
  bool mode = first || m.showStatus != cur.showStatus;
  bool head = mode || m.linkColor != cur.linkColor || m.linkText != cur.linkText || m.clock != cur.clock;
  bool status = mode || m.linkColor != cur.linkColor || m.title != cur.title || m.hint != cur.hint || !sameRows(m, cur);
  if (seenRev != suplaStatus.rev && statesChanged()) saverActivity();
  if (!sameSaver(m, cur)) saverDirty = true;
  if (sheetRev != alarms.rev) { sheetRev = alarms.rev; dirtyList = true; }      // uchwyt listy budzikow na dole
  bool prDiff = prSeen != printerRev();
  prSeen = printerRev();
  bool body = mode || prDiff || m.linkColor != cur.linkColor || m.empty != cur.empty || seenRev != suplaStatus.rev;
  uint32_t seenRev0 = seenRev;
  cur = m;
  first = false;
  seenRev = suplaStatus.rev;
  if (cur.showStatus) {
    if (status) paint(0, H, drawStatus);
    dirtyList = dirtyHead = true;   // po powrocie do listy narysuj ja od nowa
    return;
  }
  if (body && view == V_CHART && (!prDiff || mode || seenRev0 != suplaStatus.rev)) loadChart();
  if (curtain == H && status) paintCurtain();      // dane na rozwinietym ekranie stanu
  dirtyHead |= head || (body && view != V_LIST);
  dirtyList |= body;
}

// Swiezo ustawiona, jeszcze nie wyslana temperatura - nie moze przepasc, gdy inny ekran zaslania termostat
static bool tempPending(UiAction &out) {
  if (view != V_HVAC || tSet == INT16_MIN || tSent) return false;
  out = {viewCh, OP_TEMP, tSet};
  return true;
}

bool uiTick(bool down, int x, int y, UiAction &out) {
  if (updPct >= 0) return false;
  // Pobieranie uruchomione ze strony WWW: ekran tez pokazuje postep, takze gdy byl przygaszony
  if (!updOpen && (updaterState() == UP_DOWNLOADING || updaterState() == UP_DONE)) uiShowUpdate(true);
  uint32_t now = millis();
  static int level = -1;
  bool pass = dimmer.touch(down, now);
  int want = dimmer.dimmed() ? cfg.dimLevel : cfg.brightness;
  if (level < 0) level = want;
  if (level != want && now - lastFrame >= 10) {   // gasnie lagodnie, rozjasnia sie od razu
    level = want > level ? want : level - 1;
    setBacklight(level);
  }

  // --- strona aktualizacji: wjezdza z prawej (BOOT albo gest w lewo), znika w prawo
  if (updOpen ? updX < W : updX > 0) {
    updX += updOpen ? 48 : -48;
    if (updX > 0) paintOver(0, W - updX, 0, drawUpdPage);
    if (updX == W) {                     // zaslonila wszystko: reszta wraca do listy
      bool send = tempPending(out);
      updRev = updaterRev();
      warnOn = listOpen = false;
      warnY = curtain = curtainTo = saver = saverTo = 0;
      if (view != V_LIST) openView(V_LIST, 0);
      return send;
    }
    if (updX == 0) { first = true; saverHold = true; }      // uiRender() narysuje zwykly ekran od nowa
    return false;
  }
  if (updOpen) {
    static bool was = false, sw = false;
    static int sx = 0, sy = 0;
    bool busy = updaterState() == UP_DOWNLOADING || updaterState() == UP_DONE || updaterState() == UP_CHECKING;
    if (busy) { dimmer.wake(now); updTouchAt = now; }
    if (!down) updHold = false;
    if (updHold) pass = false;
    if (pass && !was) { sx = x; sy = y; sw = false; updBtnDown = updButton() && y >= BT_Y && y < BT_Y + BT_H; }
    bool b0 = updBtnDown;
    if (pass) {
      updTouchAt = now;
      if (abs(y - sy) > 14 || abs(x - sx) > 14) updBtnDown = false;
      if ((sy >= 200 && sy - y >= 60) || (x - sx >= 50 && x - sx > abs(y - sy))) sw = true;
    }
    bool released = was && !pass;
    was = pass;
    if (b0 != updBtnDown) updRev = updaterRev() - 1;
    if (released && updBtnDown) {
      updBtnDown = false;
      if (updaterState() == UP_AVAILABLE) updaterInstall(); else updaterCheck();
      updRev = updaterRev() - 1;
    }
    if (updRev != updaterRev()) { updRev = updaterRev(); paint(0, H, drawUpdPage); }
    if (!busy && ((pass && sw) || (int32_t)(now - updTouchAt) > (int32_t)VIEW_IDLE_MS)) { was = false; uiShowUpdate(false); }
    return false;
  }

  // --- powiadomienie: wjezdza z dolu, zjezdza po nacisnieciu klawisza albo zamknieciu; poza klawiszem dotyk nic nie robi
  if (warnOn || warnY) {
    int to = warnOn ? H : 0;
    list.block();
    if (warnY != to) {
      int top = H - warnY;
      warnY += to > warnY ? 57 : -57;
      if (warnY > H) warnY = H;
      if (warnY < 0) warnY = 0;
      if (H - warnY < top) top = H - warnY;
      paintOver(top, 0, H - warnY, drawSheet);
      if (warnY == 0) { dirtyHead = dirtyList = true; saverHold = true; }
      if (warnY == H) {
        bool send = tempPending(out);
        curtain = curtainTo = 0;
        if (view != V_LIST) openView(V_LIST, 0);
        return send;
      }
      return false;
    }
    // Klawisze: dziala puszczenie palca na tym samym klawiszu; zjechanie z niego = rezygnacja
    static bool was = false;
    static int sy = 0;
    int b0 = warnBtn, key = down && y >= keyY() - 6 && x >= 6 && x < 234 ? (sheetKeys() == 2 && x >= 120 ? 1 : 0) : -1;
    bool edge = down && !was && warnArmed;
    was = down;
    if (!down) {
      if (warnBtn >= 0) {
        if (sheet == SH_WARN) warnTouched = true;        // glowna petla wycisza, a potem znika tresc
        else if (sheet == SH_RING) ringKey = warnBtn + 1;
        else if (sheet == SH_PRINT) prOk = true;
        else listOpen = warnOn = false;
      }
      warnBtn = -1;
      warnArmed = true;                  // palec, ktory byl na ekranie wczesniej, sie nie liczy
    } else if (edge) { warnBtn = key; sy = y; }
    else if (key != warnBtn) warnBtn = -1;
    if (sheet == SH_LIST && warnOn) {
      if (edge || down) listAt = now;
      alist.top = AL_Y; alist.height = AL_H; alist.pitch = AL_ROW + 6; alist.gap = 6;
      if (alist.count != alarms.n) { alist.count = alarms.n; alist.layoutChanged(); }
      int sc = alist.scroll(), pr = alist.pressed();
      alist.update(down && warnArmed && key < 0 && sy < WB_Y - 6, y, now);
      if (alist.tapped >= 0) alarmTap = alist.tapped;
      if (down && warnArmed && sy < AL_Y && y - sy >= 40) { listOpen = warnOn = false; }         // przeciagniecie naglowka w dol
      if ((int32_t)(now - listAt) > 30000) { listOpen = warnOn = false; }
      if (sc != alist.scroll() || pr != alist.pressed()) paint(AL_Y, AL_H, drawSheet);
    }
    if (b0 != warnBtn) paint(keyY(), keyH(), drawSheet);
    return false;
  }
  if (first || cur.showStatus) {
    curtain = curtainTo = 0;
    saver = saverTo = 0;
    activeAt = now;
    if (view != V_LIST) openView(V_LIST, 0);
    list.cancel();
    return false;
  }
  // --- wygaszacz: wysuwa sie z lewej po czasie albo gestem w prawo, znika w lewo po dotknieciu, komunikacie i zmianie stanu
  {
    static bool was = false, swipe = false;
    static int sx = 0, sy = 0;
    if (down) activeAt = now;
    if (!saver && !saverTo) {
      bool home = view == V_LIST && !curtain && !curtainTo;
      if (pass && !was) { sx = x; sy = y; swipe = home; }
      if (!pass) swipe = false;
      if (swipe && abs(x - sx) > 14 && abs(x - sx) > abs(y - sy)) list.block();     // ruch w bok niczym nie steruje
      if (swipe && abs(y - sy) > 40) swipe = false;
      bool idle = cfg.saverSec && !down && (int32_t)(now - activeAt) >= (int32_t)cfg.saverSec * 1000;
      if (swipe && sx - x >= 50) { swipe = was = false; uiShowUpdate(true); return false; }      // gest w lewo: aktualizacja z prawej
      if (home && ((swipe && x - sx >= 50) || idle)) { saverTo = W; saverArmed = !down; saverFinger = false; swipe = false; }
    }
    was = pass;
    if (saver || saverTo) {
      static uint32_t sec = 0;
      if (!down) {
        if (saverFinger) saverTo = 0;
        saverArmed = true;                 // palec, ktory wysunal wygaszacz, go nie zamyka
      }
      saverFinger = down && saverArmed;
      if (saver != saverTo) {
        saver += saverTo > saver ? 48 : -48;
        paintSaver();
        saverDirty = false;
        if (saver == 0) { dirtyHead = dirtyList = true; saverHold = true; }
      } else if (saverDirty) { saverDirty = false; paint(0, H, drawSaver); }
      else if (sec != now / 1000) { sec = now / 1000; paint(clockY(), CK_H, drawClock); }
      list.block();
      if (saver || saverTo) return false;
    }
    if (saverHold) { if (down) pass = false; else saverHold = false; }
  }
  // --- lista budzikow i przypomnien: gest od dolnej krawedzi w gore, tylko gdy cos jest ustawione
  {
    static bool was = false, bottom = false;
    static int sy = 0;
    if (pass && !was) { sy = y; bottom = y >= 258 && alarms.n > 0 && view == V_LIST && !curtain && !curtainTo; }
    was = pass;
    if (!pass) bottom = false;
    if (bottom) {
      if (sy - y >= 50) {
        listOpen = warnOn = true;
        sheet = SH_LIST;
        warnArmed = bottom = was = false;
        warnBtn = -1;
        listAt = now;
        sheetRev = alarms.rev;
        alist.cancel();
      }
      pass = false;
    }
  }
  // --- ekran stanu zsuwany gestem od gory
  {
    static bool was = false, pull = false;
    static int sy = 0, my = 0;
    headTap = pull && was && !pass && abs(my - sy) < 24;
    if (pass) my = y;
    if (!pass) pull = false;
    if (pass && !was) { sy = y; pull = curtain == 0 && curtainTo == 0 && y < HEAD_H + 6; }
    was = pass;
    if (pull && pass && y - sy >= 40) { curtainTo = H; pull = false; list.block(); }
    if (curtain || curtainTo) {
      if (pass && sy - y >= 40) curtainTo = 0;      // zwija tylko przesuniecie w gore (albo utrata i powrot polaczenia)
      if (curtain != curtainTo) {
        curtain += curtainTo > curtain ? 57 : -57;
        if (curtain >= H) curtain = H;
        if (curtain <= 0) { curtain = 0; dirtyHead = dirtyList = true; }
        paintCurtain();
      }
      if (curtain || curtainTo) return false;
      list.block();                 // palec, ktory zwinal ekran, nie steruje lista
      curtainDone = pass;
    }
    if (pull) { pass = false; }     // dotkniecie naglowka nie przewija listy
    if (curtainDone) { if (pass) pass = false; else curtainDone = down; }
  }
  static uint32_t prAt = 0;
  bool moved = false;
  if (now - prAt >= 250) {                          // ktore drukarki pokazac
    prAt = now;
    int n = 0;
    for (int i = 0; i < printerCount() && n < MAX_PRINTERS; i++) if (printerVisible(i)) { moved |= n >= prN || prIdx[n] != i; prIdx[n++] = i; }
    moved |= n != prN;
    prN = n;
  }
  if (moved || list.count != cfg.chCount + prN) {
    if (moved) list.block();                        // pozycje sie przesuwaja: palec na liscie niczym nie steruje
    list.count = cfg.chCount + prN;
    list.layoutChanged();
    dirtyList = true;
  }
  bool act = false;
  static bool wasDown = false, blocked = false;     // blocked: palec, ktory otworzyl ekran, musi sie najpierw oderwac
  if (view == V_LIST) {
    int fired = list.update(pass, y, now);
    int hit = fired >= 0 ? fired : list.tapped;
    SuplaUsed u;
    if (hit >= 0 && hit < prN) { prPage = 0; openView(V_PRINTER, prIdx[hit]); blocked = down; }
    else if (hit >= 0 && suplaUsedGet(hit - prN, u)) {
      if (u.known && u.screen) { openView(viewFor(u), hit - prN); blocked = down; }
      else if (fired >= 0 && holdable(u)) { out = {fired - prN, OP_HOLD, 0}; act = true; }
    }
  } else {
    bool d = pass && !blocked, edge = d && !wasDown;
    static int startY = 0, lastY = 0, startX = 0, lastX = 0;
    static bool swiped = false;
    if (!down) blocked = false;
    if (pass) viewTouchAt = now;
    if (edge) { startY = y; startX = lastX = x; swiped = false; }
    if (d && !edge && abs(y - lastY) > 100) { startY = y; swiped = false; }      // skok wspolrzednych to nie ruch palca
    if (d) { lastY = y; lastX = x; }
    if (d && startY >= 200 && startY - y >= 60) swiped = true;      // gest powrotu: od dolu ekranu do gory
    bool leave = !d && wasDown && swiped, wasD = wasDown;
    wasDown = d;
    if (view == V_CHART) {
      if (!d && wasD && !swiped && abs(lastY - startY) < 14) {      // dotkniecie wykresu: nastepny okres
        chDays = chDays == 1 ? 7 : chDays == 7 ? 30 : 1;
        historyRequest(chartId, chDays);
        chRev = historyRev() - 1;
      }
      if (chRev != historyRev()) { loadChart(); dirtyList = true; }
    } else if (view == V_PRINTER) {                                  // przesuniecie w bok: sasiednia strona, dotkniecie: nastepna
      PrinterData p;
      int n = printerGet(viewCh, p) ? printerPages(p) : 1, to = prPage < n ? prPage : 0;
      if (!d && wasD && !swiped && n > 1 && abs(lastY - startY) < 40) {
        int dx = lastX - startX;
        if (abs(dx) < 14 && abs(lastY - startY) < 14) to = (to + 1) % n;
        else if (dx <= -40 && to < n - 1) to++;
        else if (dx >= 40 && to > 0) to--;
      }
      if (to != prPage) { prPage = to; dirtyHead = dirtyList = true; }
    } else act = controlTouch(d, edge, swiped, x, y, now, out);
    SuplaUsed u;
    bool onTemp = headTap || (!d && wasD && !swiped && abs(lastY - startY) < 24 && startY < TP_Y - 4);       // caly pas nad przyciskami - i +
    if (view == V_HVAC && onTemp && suplaUsedGet(viewCh, u) && u.tempId) {
      if (!act && tSet != INT16_MIN && !tSent) { out = {viewCh, OP_TEMP, tSet}; act = true; }   // nie zgub swiezo ustawionej temperatury
      openView(V_CHART, viewCh);
    } else if (leave && view == V_CHART && chartBack) {
      openView(V_HVAC, viewCh);
      leave = false;
    }
    if (leave || (int32_t)(now - viewTouchAt) > (int32_t)VIEW_IDLE_MS) {
      if (!act && tSet != INT16_MIN && !tSent) { out = {viewCh, OP_TEMP, tSet}; act = true; }   // nie zgub swiezo ustawionej temperatury
      openView(V_LIST, 0);
      wasDown = false;
    }
  }

  static bool hadToast = false;
  bool t = toastOn();
  if (t != hadToast) { hadToast = t; dirtyHead = true; }
  int pr = view == V_LIST && list.pressed() >= 0 ? list.progress(now) : 0;
  if (view == V_LIST && !pr && list.heldMs(now) > 80) pr = 1;     // podswietlenie dotknietego kanalu
  if (list.scroll() != shownScroll || pr != shownProgress || list.pressed() != shownPressed) dirtyList = true;
  if (dirtyHead) { paint(0, HEAD_H, drawHead); dirtyHead = false; }
  if (dirtyList && now - lastFrame >= 25) {
    lastFrame = now;
    shownScroll = list.scroll();
    shownPressed = list.pressed();
    shownProgress = pr;
    dirtyList = false;
    paint(HEAD_H, H - HEAD_H, drawBody);
  }
  return act;
}

int viewIndex() { return view == V_LIST ? -1 : viewCh; }   // do testow
int curtainShown() { return curtain; }     // dla testow
