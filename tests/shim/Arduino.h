#pragma once
// Minimalna atrapa Arduino do testow i podgladu ekranu na komputerze
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <algorithm>
using std::min; using std::max;
#define IRAM_ATTR
class String {
  std::string s;
 public:
  String(const char *c = "") : s(c ? c : "") {}
  String(const std::string &c) : s(c) {}
  explicit String(int v) : s(std::to_string(v)) {}
  size_t length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
  char operator[](size_t i) const { return i < s.size() ? s[i] : 0; }
  String substring(int a, int b = -1) const { return b < 0 ? s.substr(a) : s.substr(a, b - a); }
  int indexOf(char c, int from = 0) const { size_t p = s.find(c, from); return p == std::string::npos ? -1 : (int)p; }
  bool startsWith(const char *p) const { return s.rfind(p, 0) == 0; }
  String &operator+=(const String &o) { s += o.s; return *this; }
  String &operator+=(char c) { s += c; return *this; }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  friend String operator+(const String &a, const String &b) { return String(a.s + b.s); }
};
extern uint32_t fakeMs;
extern int fakeStep;      // 1 = czas plynie takze w trakcie obslugi dotyku, jak na plytce
inline uint32_t millis() { return fakeMs += fakeStep; }
struct SerialShim { void println(const char *) {} };
static SerialShim Serial;
inline void ledcAttach(int, int, int) {}
extern int fakeBacklight;
inline void ledcWrite(int, int v) { fakeBacklight = v; }
