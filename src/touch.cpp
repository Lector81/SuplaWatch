#include "touch.h"
#include "eventlog.h"
#include "touchlist.h"
#include <Arduino.h>
#include <Wire.h>

// Piny wg przykladu Waveshare 07_LVGL_Arduino: SDA 7, SCL 8 (ustawia je audio.cpp), INT 11, bez linii RESET
static const int TP_INT = 11;
static const uint8_t ADDR = 0x15;

static volatile bool irq = false;
static bool ready = false, down = false;
static int fails = 0, lx = 0, ly = 0;
static uint32_t lastPoll = 0;
static TouchStart start;

static void IRAM_ATTR onInt() { irq = true; }

static bool wr(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Uklad sam zasypia i wtedy nie odpowiada na I2C - budzi go dopiero dotyk. Po pierwszym kontakcie wylaczamy usypianie.
static void setup816() {
  if (wr(0xFE, 0x01) && wr(0xFA, 0x60)) {   // DisAutoSleep; IrqCtl: przerwanie przy dotyku i zmianie
    ready = true;
    logf("dotyk: CST816D OK");
  }
}

void touchBegin() {
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), onInt, FALLING);
  setup816();
  if (!ready) logf("dotyk: uklad uspiony, zglosi sie przy pierwszym dotyku");
}

bool touchSeen() { return ready; }

bool touchRead(int &x, int &y) {
  if (millis() - lastPoll >= 12) {
    // dopoki uklad moze spac, pytamy go tylko po przerwaniu
    if (ready || irq || down || start.cand) {
      lastPoll = millis();
      irq = false;
      if (!ready) setup816();
      uint8_t b[5];
      Wire.beginTransmission(ADDR);
      Wire.write(0x02);   // liczba palcow, X (2 bajty), Y (2 bajty)
      bool ok = Wire.endTransmission() == 0 && Wire.requestFrom(ADDR, (uint8_t)5) == 5;
      if (ok) {
        for (uint8_t &v : b) v = Wire.read();
        fails = 0;
        int nx = ((b[1] & 0x0F) << 8) | b[2], ny = ((b[3] & 0x0F) << 8) | b[4];
        down = start.feed((b[0] & 0x0F) > 0 && nx < 240 && ny < 284, nx, ny);
        if (down) { lx = nx; ly = ny; }
      } else if (++fails >= 3) {
        down = start.feed(false, 0, 0);
        ready = false;    // wroc do czekania na przerwanie
        fails = 0;
      }
    }
  }
  x = lx;
  y = ly;
  return down;
}
