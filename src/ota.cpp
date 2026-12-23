#include "ota.h"
#include "config.h"
#include "eventlog.h"
#include "fw_check.h"
#include "ui.h"
#include "version.h"
#include <Update.h>
#include <esp_ota_ops.h>

const char FW_MARKER[] = "SUPLAWATCH-FW:" APP_VERSION;

static volatile bool active = false;
static bool started = false;
static bool remote = false;     // pobieranie w tle: ekran rysuje zadanie loop na podstawie updaterPercent()
static String error;
static FwStream fw;
static uint32_t total = 0, got = 0;

bool otaActive() { return active; }
String otaError() { return error; }
String otaVersion() { return fw.version; }

// Rdzen Arduino domyslnie zatwierdza nowa wersje od razu po starcie. Odkladamy to: jesli program zawiesi sie lub zrestartuje
// w ciagu pierwszych 30 s, bootloader sam wroci do poprzedniej wersji.
extern "C" bool verifyRollbackLater() { return true; }

void otaConfirmTick() {
  static bool done = false;
  if (done || millis() < 30000) return;
  done = true;
  esp_ota_img_states_t st;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
    esp_ota_mark_app_valid_cancel_rollback();
    logf("aktualizacja: wersja %s zatwierdzona", APP_VERSION);
  }
  configDropOldPass();
}

static bool sink(const uint8_t *d, int n, void *) {
  if (!started) {
    started = Update.begin(UPDATE_SIZE_UNKNOWN);
    if (!started) return false;
  }
  return Update.write(const_cast<uint8_t *>(d), n) == (size_t)n;
}

void otaAbort(const char *why) {
  if (started) Update.abort();
  started = false;
  if (!error.length()) error = why;
  if (active) logf("aktualizacja przerwana: %s", error.c_str());
  active = false;
  if (!remote) uiUpdate(-1);
}

void otaBegin(uint32_t size, bool fromTask) {
  if (fromTask && active) return;       // trwa wgrywanie pliku ze strony
  remote = fromTask;
  if (started) Update.abort();
  started = false;
  error = "";
  fw = FwStream();
  total = size;
  got = 0;
  active = true;
  logf("aktualizacja: odbieram plik, %u KB", (unsigned)(size / 1024));
  if (!remote) uiUpdate(0);
}

bool otaWrite(const uint8_t *d, int n) {
  if (!active) return false;
  FwStream::Err e = fw.feed(d, n, sink, nullptr);
  got += n;
  if (e != FwStream::OK) {
    otaAbort(e == FwStream::WRITE_FAILED ? (String(FwStream::text(e)) + " " + Update.errorString()).c_str() : FwStream::text(e));
    return false;
  }
  static int shown = -1;
  int pct = total ? (int)((uint64_t)got * 100 / total) : 0;
  if (pct > 100) pct = 100;
  if (pct != shown) { shown = pct; if (!remote) uiUpdate(pct); }
  return true;
}

bool otaEnd() {
  if (!active) return false;
  FwStream::Err e = total && got != total ? FwStream::INCOMPLETE : fw.finish();
  if (e != FwStream::OK) { otaAbort(FwStream::text(e)); return false; }
  if (!Update.end(true)) {       // sprawdza sume kontrolna calego programu
    started = false;
    otaAbort((String("Plik jest uszkodzony: ") + Update.errorString()).c_str());
    return false;
  }
  started = false;
  logf("aktualizacja: wersja %s gotowa, restart", fw.version);
  return true;                   // active zostaje do restartu
}
