#include "eventlog.h"
#include <stdarg.h>

static const int LOG_LINES = 40;
static const int LOG_LEN = 110;
static char lines[LOG_LINES][LOG_LEN];
static int head = 0, count = 0;
static SemaphoreHandle_t mux = nullptr;

void logInit() {
  if (!mux) mux = xSemaphoreCreateMutex();
}

void logf(const char *fmt, ...) {
  if (!mux) logInit();
  char body[LOG_LEN - 12];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(body, sizeof(body), fmt, ap);
  va_end(ap);
  xSemaphoreTake(mux, portMAX_DELAY);
  snprintf(lines[head], LOG_LEN, "[%lus] %s", (unsigned long)(millis() / 1000), body);
  Serial.println(lines[head]);
  head = (head + 1) % LOG_LINES;
  if (count < LOG_LINES) count++;
  xSemaphoreGive(mux);
}

String logDump() {
  String out;
  if (!mux) return out;
  xSemaphoreTake(mux, portMAX_DELAY);
  int start = (head - count + LOG_LINES) % LOG_LINES;
  for (int i = 0; i < count; i++) {
    out += lines[(start + i) % LOG_LINES];
    out += '\n';
  }
  xSemaphoreGive(mux);
  return out;
}
