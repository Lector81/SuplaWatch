#include "storage.h"
#include "eventlog.h"
#include <LittleFS.h>

static bool ok = false;

void storageBegin() {
  ok = LittleFS.begin(true, "/littlefs", 5, "spiffs");   // pierwsze uzycie formatuje partycje
  if (ok) logf("pamiec plikow: %u z %u KB zajete", (unsigned)(LittleFS.usedBytes() / 1024), (unsigned)(LittleFS.totalBytes() / 1024));
  else logf("pamiec plikow niedostepna");
}
bool storageReady() { return ok; }
void storageErase() { if (ok) { ok = false; LittleFS.format(); } }
