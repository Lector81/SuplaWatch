#pragma once
#include <Arduino.h>
enum { WL_CONNECTED = 3, WIFI_PS_NONE = 0, WIFI_PS_MIN_MODEM = 1 };
struct WiFiShim { int status() { return WL_CONNECTED; } int RSSI() { return -60; } void setSleep(int) {} };
static WiFiShim WiFi;
class WiFiClient {};
typedef int SemaphoreHandle_t;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return 1; }
inline void xSemaphoreTake(SemaphoreHandle_t, int) {}
inline void xSemaphoreGive(SemaphoreHandle_t) {}
#define portMAX_DELAY 0
inline void delay(int) {}
extern int restarts;
struct EspShim { void restart() { restarts++; } int getFreeHeap() { return 0; } };
static EspShim ESP;
