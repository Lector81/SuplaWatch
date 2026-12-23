#pragma once
#include <Arduino.h>
struct GFXglyph { uint16_t bitmapOffset; uint8_t width, height, xAdvance; int8_t xOffset, yOffset; };
struct GFXfont { uint8_t *bitmap; GFXglyph *glyph; uint16_t first, last; uint8_t yAdvance; };
extern uint16_t screen[284][240];
struct Arduino_DataBus {};
struct Arduino_HWSPI : Arduino_DataBus { Arduino_HWSPI(int, int, int, int) {} };
struct Arduino_GFX {
  bool begin() { return true; }
  void fillScreen(uint16_t c) { for (auto &r : screen) for (auto &p : r) p = c; }
  void draw16bitRGBBitmap(int x, int y, uint16_t *b, int w, int h) { for (int j = 0; j < h; j++) memcpy(&screen[y + j][x], b + j * w, w * 2); }
};
struct Arduino_ST7789 : Arduino_GFX { Arduino_ST7789(Arduino_DataBus *, int, int, bool, int, int) {} };
