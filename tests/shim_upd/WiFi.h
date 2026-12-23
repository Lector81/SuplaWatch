#pragma once
#include <Arduino.h>
enum { WL_CONNECTED = 3 };
struct WiFiShim { int status() { return WL_CONNECTED; } };
static WiFiShim WiFi;
class WiFiClient {};
typedef int SemaphoreHandle_t;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return 1; }
inline void xSemaphoreTake(SemaphoreHandle_t, int) {}
inline void xSemaphoreGive(SemaphoreHandle_t) {}
#define portMAX_DELAY 0
inline void delay(int) {}
extern int restarts;
struct EspShim { void restart() { restarts++; } };
static EspShim ESP;
