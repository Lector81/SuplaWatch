#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "mp3_decode.h"
#include "signals.h"
#include "weather.h"
#include "printer.h"
#include "tts.h"
#include "ota.h"
#include "updater.h"
#include "history.h"
#include "voice.h"
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include "ESP_I2S.h"
#include "es8311/es8311.h"

// Piny wg dokumentacji Waveshare ESP32-C6-Touch-LCD-1.83 (przyklady 01_sd_test i 02_audio_out)
static const int SD_SCK = 1, SD_MISO = 16, SD_MOSI = 2, SD_CS = 17;   // SCK i MOSI wspolne z wyswietlaczem
static const int I2C_SDA = 7, I2C_SCL = 8;
static const int I2S_MCK = 19, I2S_BCK = 20, I2S_LRCK = 22, I2S_DOUT = 23, I2S_DIN = 21;
static const int PA_CTRL = 0;                                         // HIGH = wzmacniacz wlaczony

static I2SClass i2s;
static es8311_handle_t es = nullptr;
static bool sdOk = false, codecOk = false;
static uint32_t lastMountTry = 0;
static String mountInfo = "jeszcze nie probowano";
static QueueHandle_t q = nullptr;
static SemaphoreHandle_t statMux = nullptr;
static String lastPlayed = "-";
static String lastError = "";

struct Req { char kind; uint8_t vol; char name[48]; char text[256]; };   // kind: 0 = sygnal / polecenie, 'S' = powiedz, 'P' = pobierz na zapas, 'A' = sygnal ostrzezenia, 'W' = zdanie po nim

static bool mountSd();

void audioPreInit() {
  // Musi byc przed wyswietlaczem: SPIClass::begin() ignoruje kolejne wywolania, wiec pin MISO karty SD trzeba przypisac teraz.
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, -1);
  mountSd();
}

static bool mountSd() {
  if (sdOk) return true;
  if (lastMountTry && millis() - lastMountTry < 10000) return false;  // nie probuj czesciej niz co 10 s
  lastMountTry = millis();

  // Karta i ekran dziela SCK/MOSI: przy montowaniu ekran jest odlaczony (CS wysoko), predkosc od niskiej do wyzszej.
  pinMode(5, OUTPUT);       // CS wyswietlacza (LCD_CS)
  digitalWrite(5, HIGH);
  static const uint32_t speeds[] = {4000000, 1000000, 400000};
  for (uint32_t hz : speeds) {
    bool ok = SD.begin(SD_CS, SPI, hz);
    if (ok && SD.cardType() != CARD_NONE) {
      const char *t = SD.cardType() == CARD_MMC ? "MMC" : (SD.cardType() == CARD_SD ? "SDSC" : (SD.cardType() == CARD_SDHC ? "SDHC/SDXC" : "?"));
      mountInfo = String(t) + ", " + String((unsigned long)(SD.cardSize() / (1024ULL * 1024ULL))) + " MB, " + String((unsigned long)(hz / 1000)) + " kHz";
      sdOk = true;
      logf("SD: zamontowana (%s)", mountInfo.c_str());
      return true;
    }
    logf("SD: proba %lu kHz nieudana", (unsigned long)(hz / 1000));
    SD.end();
  }
  mountInfo = "brak karty lub nieobslugiwany format (potrzebny FAT32, partycja glowna)";
  logf("SD: nie udalo sie zamontowac karty");
  return false;
}

// ---- sprzet: I2S pracuje stale w trybie pelnego dupleksu 48 kHz stereo ----
// Odtwarzanie (ES8311) i mikrofon (ES7210) dziela jedna magistrale I2S i jeden zegar, wiec pliki o innej czestotliwosci
// probkowania sa powiekszane calkowita krotnoscia (np. 24 kHz x2). Mikrofon jest zmniejszany do 16 kHz dla rozpoznawania mowy.
static const int HW_RATE = 48000;
static const uint8_t ES7210_ADDR = 0x40;
static bool hwOk = false;
static uint32_t rsStep = 65536, rsAcc = 0;   // przeliczanie czestotliwosci (16.16)
static int rsPrev = 0;
static volatile bool playing = false;
static volatile uint32_t quietUntilMs = 0;

static bool es7210Write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ES7210_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Sekwencja ze sterownika Espressif (esp-bsp, components/es7210, Apache-2.0): 16 bitow, I2S, MCLK 12,288 MHz, 48 kHz, wzmocnienie 30 dB
static bool es7210Config() {
  bool ok = true;
  ok &= es7210Write(0x00, 0xFF); ok &= es7210Write(0x00, 0x32);
  ok &= es7210Write(0x09, 0x30); ok &= es7210Write(0x0A, 0x30);
  ok &= es7210Write(0x23, 0x2A); ok &= es7210Write(0x22, 0x0A);
  ok &= es7210Write(0x21, 0x2A); ok &= es7210Write(0x20, 0x0A);
  ok &= es7210Write(0x11, 0x60); ok &= es7210Write(0x12, 0x00);
  ok &= es7210Write(0x40, 0xC3);
  ok &= es7210Write(0x41, 0x70); ok &= es7210Write(0x42, 0x70);
  for (uint8_t r = 0x43; r <= 0x46; r++) ok &= es7210Write(r, 10 | 0x10);
  for (uint8_t r = 0x47; r <= 0x4A; r++) ok &= es7210Write(r, 0x08);
  ok &= es7210Write(0x07, 0x20);
  ok &= es7210Write(0x02, 0x01 | (0x01 << 6) | (0x01 << 7));
  ok &= es7210Write(0x04, 0x01); ok &= es7210Write(0x05, 0x00);
  ok &= es7210Write(0x06, 0x04);
  ok &= es7210Write(0x4B, 0x0F); ok &= es7210Write(0x4C, 0x0F);
  ok &= es7210Write(0x00, 0x71); ok &= es7210Write(0x00, 0x41);
  return ok;
}

static bool initHardware() {
  if (hwOk) return true;
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  pinMode(PA_CTRL, OUTPUT);
  digitalWrite(PA_CTRL, LOW);
  // I2S najpierw: oba uklady potrzebuja MCLK z procesora
  i2s.setPins(I2S_BCK, I2S_LRCK, I2S_DOUT, I2S_DIN, I2S_MCK);
  if (!i2s.begin(I2S_MODE_STD, HW_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    lastError = "nie udalo sie uruchomic I2S";
    logf("audio: %s", lastError.c_str());
    return false;
  }
  delay(50);
  logf("audio: mikrofon ES7210 %s", es7210Config() ? "OK" : "nie odpowiada na I2C");
  es = es8311_create(I2C_NUM_0, ES8311_ADDRESS_0);
  if (!es) { lastError = "kodek ES8311: blad tworzenia"; return false; }
  es8311_clock_config_t clk;
  clk.mclk_inverted = false;
  clk.sclk_inverted = false;
  clk.mclk_from_mclk_pin = true;
  clk.mclk_frequency = HW_RATE * 256;
  clk.sample_frequency = HW_RATE;
  if (es8311_init(es, &clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK) {
    lastError = "kodek ES8311: nie odpowiada na I2C";
    return false;
  }
  es8311_microphone_config(es, false);
  hwOk = true;
  codecOk = true;
  return true;
}

static uint8_t reqVol = 0;                   // glosnosc biezacego dzwieku, 0 = z ustawien
static bool ensureOutput(int rate) {
  if (!initHardware()) return false;
  if (rate < 8000 || rate > 48000) {
    lastError = "nieobslugiwana czestotliwosc pliku: " + String(rate) + " Hz";
    return false;
  }
  rsStep = (uint32_t)(((uint64_t)rate << 16) / HW_RATE);
  rsAcc = 0;
  rsPrev = 0;
  es8311_voice_volume_set(es, reqVol ? reqVol : cfg.volume, nullptr);
  return true;
}

static void writeSilence(int ms) {
  static int16_t zeros[256 * 2] = {0};
  int frames = HW_RATE * ms / 1000;
  while (frames > 0) {
    int n = frames > 256 ? 256 : frames;
    i2s.write((uint8_t *)zeros, n * 4);
    frames -= n;
  }
}

struct PlayCtx { bool started; };

static bool onFormat(int sampleRate, void *c) {
  PlayCtx *p = (PlayCtx *)c;
  if (!ensureOutput(sampleRate)) return false;
  digitalWrite(PA_CTRL, HIGH);   // wlacz wzmacniacz dopiero tuz przed dzwiekiem (mniej szumu)
  writeSilence(40);
  p->started = true;
  return true;
}

static bool onPcm(const int16_t *mono, int frames, void *) {
  static int16_t out[(128 * 6 + 8) * 2];   // 128 probek wejsciowych -> do ok. 770 probek 48 kHz x 2 kanaly
  int pos = 0;
  while (pos < frames) {
    int n = frames - pos > 128 ? 128 : frames - pos;
    int o = 0;
    for (int i = 0; i < n; i++) {
      int cur = mono[pos + i];
      while (rsAcc < 65536) {   // interpolacja liniowa do 48 kHz
        int16_t v = (int16_t)(rsPrev + (int)(((int64_t)(cur - rsPrev) * rsAcc) >> 16));
        out[o++] = v;
        out[o++] = v;
        rsAcc += rsStep;
      }
      rsAcc -= 65536;
      rsPrev = cur;
    }
    i2s.write((const uint8_t *)out, o * 2);
    pos += n;
  }
  return true;
}

// Mikrofon: 512 probek mono 16 kHz (kanal lewy, usrednianie co 3 probki z 48 kHz). Blokuje ok. 32 ms.
bool audioReadMic16k(int16_t *mono512) {
  if (!hwOk) return false;
  static int16_t st[512 * 3 * 2];
  if (i2s.readBytes((char *)st, sizeof(st)) != sizeof(st)) return false;
  for (int i = 0; i < 512; i++)
    mono512[i] = (int16_t)(((int)st[(i * 3) * 2] + (int)st[(i * 3 + 1) * 2] + (int)st[(i * 3 + 2) * 2]) / 3);
  return true;
}

// Prawda w trakcie odtwarzania komunikatu i krotko po nim (mikrofon slyszy wtedy glosnik)
bool audioBusy() { return playing || millis() < quietUntilMs; }

static int readFile(uint8_t *out, int max, void *f) { return ((File *)f)->read(out, max); }

// Male nagranie wczytujemy do pamieci, duze (albo gdy pamieci brakuje) czytamy porcjami w trakcie odtwarzania
static long decodeAndPlay(File &f, bool &started) {
  PlayCtx ctx = {false};
  Mp3Sink sink = {onFormat, onPcm, &ctx};
  size_t size = f.size();
  uint8_t *b = size <= 40 * 1024 ? (uint8_t *)malloc(size) : nullptr;
  long samples = -1;
  if (b && f.read(b, size) == size) samples = mp3DecodeBuffer(b, size, sink);
  else {
    f.seek(0);
    samples = mp3DecodeStream(readFile, &f, sink);
  }
  free(b);
  started = ctx.started;
  return samples;
}

bool audioSdReady() { return mountSd(); }

// Synteza potrzebuje pamieci, ktora zajmuje nasluch - czekamy, az ja odda (takze w trakcie rozpoznawania komendy)
static void waitVoiceMemory() { for (int i = 0; i < 400 && voiceHoldsMemory(); i++) delay(20); }

static uint32_t ttsRetryAt = 0;   // po bledzie uslugi nie probuj od nowa przy kazdym komunikacie
// now = zdanie, na ktore czeka uzytkownik (proba glosu, potwierdzenie budzika): bez przerwy po wczesniejszym bledzie
static bool ensureSpeech(const char *text, bool now) {
  static uint32_t gen = 0;
  if (gen != cfgGen) { gen = cfgGen; ttsRetryAt = 0; }   // po zmianie klucza sprobuj od razu
  if (!ttsReady()) return false;
  if (ttsCached(text)) return true;
  if (!now && ttsRetryAt && (int32_t)(ttsRetryAt - millis()) > 0) {
    logf("tts: przerwa po bledzie, jeszcze %ld s", (long)(int32_t)(ttsRetryAt - millis()) / 1000);
    return false;
  }
  ttsRetryAt = 0;
  playing = true;
  waitVoiceMemory();
  String err;
  uint32_t t0 = millis();
  bool ok = ttsFetch(text, err);
  bool refused = err.indexOf("(401)") >= 0 || err.indexOf("(429)") >= 0 || err.startsWith("odpowiedz 4");   // powtorka nic nie da
  if (!ok && !refused && millis() - t0 < 8000) {      // chwilowy blad sieci: jeszcze jedna proba
    logf("tts: %s - ponawiam", err.c_str());
    delay(700);
    err = "";
    ok = ttsFetch(text, err);
  }
  if (!ok) {
    logf("tts: %s", err.c_str());
    xSemaphoreTake(statMux, portMAX_DELAY);
    lastError = "synteza mowy: " + err;
    xSemaphoreGive(statMux);
    ttsRetryAt = (millis() + (refused ? 60000 : 15000)) | 1;
  }
  return ok;
}

static void playSpeech(const Req &r) {
  ensureSpeech(r.text, r.kind == 'S' && r.name[0] == 'n');
  playing = true;
  waitVoiceMemory();
  File f = ttsReady() ? ttsOpen(r.text) : File();              // moze byc na drugim nosniku, nawet gdy pobranie sie nie udalo
  if (!f) {
    playing = false;
    logf("audio: nie powiedziano: %s", r.text);
    return;
  }
  bool started = false;
  long samples = decodeAndPlay(f, started);
  f.close();
  if (r.kind == 'S' && r.name[1] == 'x') ttsForget(r.text);
  if (started) {
    writeSilence(250);
    digitalWrite(PA_CTRL, LOW);
  }
  playing = false;
  quietUntilMs = millis() + 900;
  xSemaphoreTake(statMux, portMAX_DELAY);
  if (samples > 0) { lastPlayed = r.text; lastError = ""; }
  else lastError = String("nie udalo sie odtworzyc: ") + r.text;
  xSemaphoreGive(statMux);
  logf("audio: \"%s\" -> %ld probek", r.text, samples);
}

// Krotki sygnal potwierdzenia (komenda glosowa zrozumiana / niezrozumiana)
static void playBeep(int hz) {
  if (!initHardware()) return;
  static int16_t b[256 * 2];
  es8311_voice_volume_set(es, cfg.volume, nullptr);
  playing = true;
  digitalWrite(PA_CTRL, HIGH);
  delay(30);
  const int total = HW_RATE * 150 / 1000;
  int done = 0;
  while (done < total) {
    int n = total - done > 256 ? 256 : total - done;
    for (int i = 0; i < n; i++) {
      int16_t v = (int16_t)(6000.0f * sinf(2.0f * 3.14159265f * hz * (done + i) / HW_RATE));
      b[i * 2] = b[i * 2 + 1] = v;
    }
    i2s.write((const uint8_t *)b, n * 4);
    done += n;
  }
  writeSilence(120);
  digitalWrite(PA_CTRL, LOW);
  playing = false;
  quietUntilMs = millis() + 600;
}

// Ostrzezenie o otwarciu. Zmiana warnSeq przerywa sygnal i uniewaznia to, co czeka w kolejce.
static volatile uint32_t warnSeq = 0;
static bool warnValid(const Req &r) { return strtoul(r.name, nullptr, 10) == warnSeq; }

static void playWarn(const Req &r) {
  static SignalGen gen;
  int16_t b[128];
  PlayCtx ctx = {false};
  playing = true;
  if (onFormat(SignalGen::RATE, &ctx)) {
    gen.begin(atoi(r.text));
    for (int n; warnValid(r) && !otaActive() && (n = gen.fill(b, 128)) > 0;) onPcm(b, n, nullptr);
    writeSilence(150);
    digitalWrite(PA_CTRL, LOW);
  }
  playing = false;
  quietUntilMs = millis() + 600;
}

static void audioTask(void *) {
  Req r;
  for (;;) {
    if (xQueueReceive(q, &r, portMAX_DELAY) == pdTRUE) {
      if (otaActive()) {              // w trakcie aktualizacji nic nie pobieramy i nie odtwarzamy
        if (r.kind == 'M') weatherSkipped();
        if (r.kind == 'R') printerSkipped();
        continue;
      }
      reqVol = r.vol;
      if (r.kind == 'S' || (r.kind == 'W' && warnValid(r))) playSpeech(r);
      else if (r.kind == 'W') continue;
      else if (r.kind == 'A') { if (warnValid(r)) playWarn(r); }
      else if (r.kind == 'M') weatherFetch();
      else if (r.kind == 'R') {
        playing = true;          // jak przy historii: nasluch oddaje pamiec na czas polaczenia
        waitVoiceMemory();
        if (voiceHoldsMemory()) printerSkipped();      // trwa rozpoznawanie komendy: drukarki poczekaja
        else {
          vTaskPrioritySet(nullptr, 1);                // szyfrowanie nie moze zacinac ekranu (petla glowna ma 1)
          printerFetch();
          vTaskPrioritySet(nullptr, 2);
        }
        playing = false;
      }
      else if (r.kind == 'H') {
        playing = true;          // nasluch oddaje pamiec na czas pobierania
        waitVoiceMemory();
        historyFetch(strtoul(r.name, nullptr, 10), atoi(r.text));
        playing = false;
      } else if (r.kind == 'U') {
        playing = true;
        waitVoiceMemory();
        updaterRun(r.text[0] == 'i');
        playing = false;
      } else if (r.kind == 'P') { ensureSpeech(r.text, false); playing = false; }
      else if (r.name[0] == '~') {  // sygnal dzwiekowy: "~1200" = ton 1200 Hz
        playBeep(atoi(r.name + 1));
      } else if (r.name[0] == '!') {  // polecenie: ponowne montowanie karty
        if (sdOk) { SD.end(); sdOk = false; }
        lastMountTry = 0;
        ttsSdReset();
        mountSd();
      }
    }
  }
}

void audioBegin() {
  statMux = xSemaphoreCreateMutex();
  q = xQueueCreate(8, sizeof(Req));
  initHardware();   // I2S + kodeki od razu: mikrofon dziala niezaleznie od komunikatow
  mountSd();
  xTaskCreate(audioTask, "audio", 12288, nullptr, 2, nullptr);
}

void audioBeep(int hz) {
  if (!q || !cfg.soundOn) return;
  Req r = {};
  snprintf(r.name, sizeof(r.name), "~%d", hz);
  xQueueSend(q, &r, 0);
}

void audioRemount() {
  if (!q) return;
  Req r = {};
  snprintf(r.name, sizeof(r.name), "!remount");
  xQueueSend(q, &r, 0);
}

static void speech(char kind, const char *text, bool now = false, bool once = false) {
  if (!q || !cfg.soundOn || !text[0]) return;
  Req r = {};
  r.kind = kind;
  if (now) r.name[0] = 'n';
  if (once) r.name[1] = 'x';
  snprintf(r.text, sizeof(r.text), "%s", text);
  if (xQueueSend(q, &r, 0) != pdTRUE) logf("audio: kolejka pelna, pomijam: %s", text);
}
void audioSay(const char *text) { speech('S', text); }
void audioSayNow(const char *text) { speech('S', text, true); }
void audioSayOnce(const char *text) { speech('S', text, true, true); }
static void warnReq(char kind, const char *text, int volume) {
  if (!q || (!cfg.soundOn && !volume)) return;
  Req r = {};
  r.vol = (uint8_t)volume;
  r.kind = kind;
  snprintf(r.name, sizeof(r.name), "%lu", (unsigned long)warnSeq);
  snprintf(r.text, sizeof(r.text), "%s", text);
  xQueueSend(q, &r, 0);
}
void audioWarn(int signal, int volume) { warnReq('A', String(signal).c_str(), volume); }
void audioWarnSay(const char *text, int volume) { warnReq('W', text, volume); }
void audioWarnStop() { warnSeq = warnSeq + 1; }
void audioPrepare(const char *text) { speech('P', text); }
bool audioHistory(uint32_t id, int days) {
  if (!q) return false;
  Req r = {};
  r.kind = 'H';
  snprintf(r.name, sizeof(r.name), "%lu", (unsigned long)id);
  snprintf(r.text, sizeof(r.text), "%d", days);
  return xQueueSend(q, &r, 0) == pdTRUE;
}
bool audioWeather() {
  if (!q) return false;
  Req r = {};
  r.kind = 'M';
  return xQueueSend(q, &r, 0) == pdTRUE;
}
bool audioPrinters() {
  if (!q) return false;
  Req r = {};
  r.kind = 'R';
  return xQueueSend(q, &r, 0) == pdTRUE;
}
bool audioUpdate(bool install) {
  if (!q) return false;
  Req r = {};
  r.kind = 'U';
  r.text[0] = install ? 'i' : 'c';
  return xQueueSend(q, &r, 0) == pdTRUE;
}
bool audioIdle() { return q && uxQueueMessagesWaiting(q) == 0 && !audioBusy(); }

String audioStatus() {
  String s = sdOk ? "karta SD: ok (" + mountInfo + ")" : "karta SD: nie zamontowana (" + mountInfo + ")";
  if (!cfg.soundOn) s += ", dzwiek wylaczony";
  xSemaphoreTake(statMux, portMAX_DELAY);
  s += ", ostatni: " + lastPlayed;
  if (lastError.length()) s += ", blad: " + lastError;
  xSemaphoreGive(statMux);
  return s;
}
