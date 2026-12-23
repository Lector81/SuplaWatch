#include "audio.h"
#include "clips.h"
#include "config.h"
#include "eventlog.h"
#include "mp3_decode.h"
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
static const size_t MAX_FILE_BYTES = 160 * 1024;

static I2SClass i2s;
static es8311_handle_t es = nullptr;
static bool sdOk = false, codecOk = false;
static uint32_t lastMountTry = 0;
static String mountInfo = "jeszcze nie probowano";
static QueueHandle_t q = nullptr;
static SemaphoreHandle_t statMux = nullptr;
static String lastPlayed = "-";
static String lastError = "";

struct Req { char kind; char name[48]; char text[136]; };   // kind: 0 = plik / polecenie, 'S' = powiedz, 'P' = pobierz na zapas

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

static bool ensureOutput(int rate) {
  if (!initHardware()) return false;
  if (rate < 8000 || rate > 48000) {
    lastError = "nieobslugiwana czestotliwosc pliku: " + String(rate) + " Hz";
    return false;
  }
  rsStep = (uint32_t)(((uint64_t)rate << 16) / HW_RATE);
  rsAcc = 0;
  rsPrev = 0;
  es8311_voice_volume_set(es, cfg.volume, nullptr);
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

// Szuka pliku w katalogu glownym i kilku typowych folderach; toleruje literowke "zmknieta" w nazwie
static bool resolvePath(const char *base, String &path) {
  static const char *dirs[] = {"/", "/komunikaty/", "/mp3/", "/audio/"};
  String names[2] = {String(base), String(base)};
  int n = 1;
  int pos = names[1].indexOf("zamknieta");
  if (pos >= 0) {
    names[1] = names[1].substring(0, pos) + "zmknieta" + names[1].substring(pos + 9);
    n = 2;
  }
  for (const char *d : dirs)
    for (int i = 0; i < n; i++) {
      String p = String(d) + names[i] + ".mp3";
      if (SD.exists(p)) { path = p; return true; }
    }
  return false;
}

// Wczytuje plik z karty do pamieci (malloc). Zwraca nullptr, gdy karty/pliku nie ma.
static uint8_t *loadFromSd(const char *base, size_t &size, String &path) {
  if (!mountSd()) { lastError = "brak karty SD"; return nullptr; }
  if (!resolvePath(base, path)) { lastError = String("na karcie nie ma pliku ") + base + ".mp3"; return nullptr; }
  File f = SD.open(path);
  size = f ? f.size() : 0;
  if (!f || size == 0 || size > MAX_FILE_BYTES) {
    lastError = "plik pusty lub za duzy: " + path;
    if (f) f.close();
    return nullptr;
  }
  uint8_t *buf = (uint8_t *)malloc(size);
  if (!buf) { f.close(); lastError = "brak pamieci"; return nullptr; }
  size_t got = f.read(buf, size);   // caly plik do pamieci: karta nie jest potem uzywana podczas gry (wspolna magistrala z ekranem)
  f.close();
  if (got != size) { free(buf); lastError = "blad odczytu karty: " + path; return nullptr; }
  return buf;
}

static const uint8_t *findEmbedded(const char *base, size_t &size) {
  for (int i = 0; i < kClipCount; i++)
    if (strcmp(kClips[i].name, base) == 0) { size = kClips[i].size; return kClips[i].data; }
  return nullptr;
}

static long decodeAndPlay(const uint8_t *data, size_t size, bool &started) {
  PlayCtx ctx = {false};
  Mp3Sink sink = {onFormat, onPcm, &ctx};
  long samples = mp3DecodeBuffer(data, size, sink);
  started = ctx.started;
  return samples;
}

static void playClip(const char *base) {
  playing = true;                 // glos zwalnia wtedy pamiec polaczenia z Groq (decoder MP3 potrzebuje kilkudziesieciu KB)
  for (int i = 0; i < 125 && voiceHoldsMemory(); i++) delay(20);   // czekaj (maks. 2,5 s), az glos odda pamiec (takze gdy akurat laczy sie z Groq)
  size_t size = 0;
  String path;
  uint32_t t0 = millis();
  bool started = false;
  long samples = -1;
  uint8_t *buf = loadFromSd(base, size, path);
  String sdErr = lastError;
  if (buf) {
    samples = decodeAndPlay(buf, size, started);
    free(buf);
    if (samples <= 0 && !started) {
      logf("audio: %s z karty nie gra (%s, wolna pamiec %u) - uzywam komunikatu z firmware", path.c_str(), lastError.c_str(), (unsigned)ESP.getFreeHeap());
      buf = nullptr;
    }
  }
  if (samples <= 0 && !started) {
    size_t es_ = 0;
    const uint8_t *d = findEmbedded(base, es_);
    if (!d) { logf("audio: %s - brak na karcie i w firmware (%s)", base, sdErr.c_str()); playing = false; quietUntilMs = millis() + 300; return; }
    if (!buf) logf("audio: %s - uzywam komunikatu z firmware (%s)", base, sdErr.c_str());
    path = String("(firmware) ") + base;
    samples = decodeAndPlay(d, es_, started);
  }
  if (started) {
    writeSilence(150);
    digitalWrite(PA_CTRL, LOW);
  }
  playing = false;
  quietUntilMs = millis() + 900;
  xSemaphoreTake(statMux, portMAX_DELAY);
  if (samples > 0) { lastPlayed = path; lastError = ""; }
  else lastError = "nie udalo sie zdekodowac " + path + " (wolna pamiec " + String((unsigned)ESP.getFreeHeap()) + ")";
  xSemaphoreGive(statMux);
  logf("audio: %s -> %ld probek, %lu ms", path.c_str(), samples, (unsigned long)(millis() - t0));
}

bool audioSdReady() { return mountSd(); }

// Synteza potrzebuje pamieci, ktora zajmuje nasluch - czekamy, az ja odda (takze w trakcie rozpoznawania komendy)
static void waitVoiceMemory() { for (int i = 0; i < 400 && voiceHoldsMemory(); i++) delay(20); }

static uint32_t ttsRetryAt = 0;   // po bledzie uslugi nie probuj od nowa przy kazdym komunikacie
static bool ensureSpeech(const char *text) {
  static uint32_t gen = 0;
  if (gen != cfgGen) { gen = cfgGen; ttsRetryAt = 0; }   // po zmianie klucza sprobuj od razu
  if (!ttsReady()) return false;
  if (ttsCached(text)) return true;
  if (ttsRetryAt && (int32_t)(ttsRetryAt - millis()) > 0) return false;
  ttsRetryAt = 0;
  playing = true;
  waitVoiceMemory();
  String err;
  bool ok = ttsFetch(text, err);
  if (!ok) {
    logf("tts: %s", err.c_str());
    xSemaphoreTake(statMux, portMAX_DELAY);
    lastError = "synteza mowy: " + err;
    xSemaphoreGive(statMux);
    ttsRetryAt = (millis() + 60000) | 1;
  }
  return ok;
}

static void playSpeech(const Req &r) {
  size_t size = 0;
  ensureSpeech(r.text);
  playing = true;
  waitVoiceMemory();
  uint8_t *b = ttsReady() ? ttsLoad(r.text, size) : nullptr;   // moze byc na drugim nosniku, nawet gdy pobranie sie nie udalo
  if (!b) {
    playing = false;
    if (r.name[0]) playClip(r.name);
    else logf("audio: nie powiedziano: %s", r.text);
    return;
  }
  bool started = false;
  long samples = decodeAndPlay(b, size, started);
  free(b);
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

static void audioTask(void *) {
  Req r;
  for (;;) {
    if (xQueueReceive(q, &r, portMAX_DELAY) == pdTRUE) {
      if (otaActive()) continue;      // w trakcie aktualizacji nic nie pobieramy i nie odtwarzamy
      if (r.kind == 'S') playSpeech(r);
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
      } else if (r.kind == 'P') { ensureSpeech(r.text); playing = false; }
      else if (r.name[0] == '~') {  // sygnal dzwiekowy: "~1200" = ton 1200 Hz
        playBeep(atoi(r.name + 1));
      } else if (r.name[0] == '!') {  // polecenie: ponowne montowanie karty
        if (sdOk) { SD.end(); sdOk = false; }
        lastMountTry = 0;
        ttsSdReset();
        mountSd();
      } else {
        playClip(r.name);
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

void audioPlay(const char *clipName) {
  if (!q || !cfg.soundOn) return;
  Req r = {};
  snprintf(r.name, sizeof(r.name), "%s", clipName);
  if (xQueueSend(q, &r, 0) != pdTRUE) logf("audio: kolejka pelna, pomijam %s", clipName);
}

static void speech(char kind, const char *text, const char *clip) {
  if (!q || !cfg.soundOn || !text[0]) return;
  Req r = {};
  r.kind = kind;
  snprintf(r.text, sizeof(r.text), "%s", text);
  snprintf(r.name, sizeof(r.name), "%s", clip);
  if (xQueueSend(q, &r, 0) != pdTRUE) logf("audio: kolejka pelna, pomijam: %s", text);
}
void audioSay(const char *text, const char *clip) { speech('S', text, clip); }
void audioPrepare(const char *text) { speech('P', text, ""); }
bool audioHistory(uint32_t id, int days) {
  if (!q) return false;
  Req r = {};
  r.kind = 'H';
  snprintf(r.name, sizeof(r.name), "%lu", (unsigned long)id);
  snprintf(r.text, sizeof(r.text), "%d", days);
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
  String s = sdOk ? "karta SD: ok (" + mountInfo + ")" : "karta SD: nie zamontowana (" + mountInfo + "), uzywam komunikatow z firmware";
  if (!cfg.soundOn) s += ", dzwiek wylaczony";
  xSemaphoreTake(statMux, portMAX_DELAY);
  s += ", ostatni: " + lastPlayed;
  if (lastError.length()) s += ", blad: " + lastError;
  xSemaphoreGive(statMux);
  return s;
}
