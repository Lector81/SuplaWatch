#include "config.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static SemaphoreHandle_t mux() {
  static SemaphoreHandle_t m = xSemaphoreCreateRecursiveMutex();   // pierwsze uzycie w setup(), przed startem innych zadan
  return m;
}
CfgLock::CfgLock() { xSemaphoreTakeRecursive(mux(), portMAX_DELAY); }
CfgLock::~CfgLock() { xSemaphoreGiveRecursive(mux()); }
