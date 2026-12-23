#pragma once
// Logika dotyku bez zaleznosci od sprzetu: przewijanie listy, przytrzymanie kanalu, przygaszanie ekranu.
// Sprawdzana testem na komputerze (tests/test_logic.cpp).
#include <stdint.h>

// Uklad dotyku na poczatku nowego dotkniecia potrafi podac wspolrzedne poprzedniego. Dotkniecie zaczyna sie dopiero, gdy dwa
// kolejne odczyty sa blisko siebie; inaczej skok ze starego miejsca wygladalby jak przesuniecie palca.
struct TouchStart {
  bool on = false, cand = false;
  int x = 0, y = 0;
  bool feed(bool finger, int nx, int ny) {
    if (!finger) { on = cand = false; return false; }
    int dx = nx - x, dy = ny - y;
    if (!on && cand && dx < 30 && dx > -30 && dy < 30 && dy > -30) on = true;
    cand = true;
    x = nx;
    y = ny;
    return on;
  }
};

class TouchList {
 public:
  static const int SLOP = 10;              // tyle pikseli ruchu zamienia dotyk w przewijanie
  static const uint32_t HOLD_SHOW = 200;   // od kiedy widac pasek przytrzymania
  static const uint32_t HOLD_FIRE = 1000;  // po tylu ms przytrzymania wykonuje sie akcja

  int tapped = -1;                         // po update(): kanal krotko dotkniety i puszczony
  int top = 0, height = 0, pitch = 1, gap = 0, count = 0;   // polozenie listy na ekranie

  int scroll() const { return (int)pos_; }
  int maxScroll() const { int m = count * pitch - gap - height; return m > 0 ? m : 0; }
  int pressed() const { return state_ == PRESS ? item_ : -1; }
  // 0..100: postep przytrzymania wcisnietego kanalu
  int progress(uint32_t now) const {
    if (state_ != PRESS || now - t0_ < HOLD_SHOW) return 0;
    uint32_t p = (now - t0_ - HOLD_SHOW) * 100 / (HOLD_FIRE - HOLD_SHOW);
    return p > 100 ? 100 : (int)p;
  }

  uint32_t heldMs(uint32_t now) const { return state_ == PRESS ? now - t0_ : 0; }

  void layoutChanged() { clamp(); }
  void block() { state_ = DONE; vel_ = 0; }   // ignoruj palec do oderwania
  void cancel() { state_ = IDLE; vel_ = 0; }

  // Wywolywac regularnie. Zwraca indeks kanalu, gdy przytrzymanie wlasnie sie zakonczylo, w przeciwnym razie -1.
  int update(bool down, int y, uint32_t now) {
    float dt = (float)(now - last_);
    last_ = now;
    int fired = -1;
    tapped = -1;
    if (down) {
      if (state_ == IDLE) {
        state_ = PRESS;
        t0_ = now;
        y0_ = lastY_ = y;
        start_ = pos_;
        if (vel_ > 0.05f || vel_ < -0.05f) state_ = DRAG;   // dotkniecie zatrzymuje rozpedzona liste, nie steruje
        vel_ = 0;
        item_ = hit(y);
      }
      if (state_ == PRESS) {
        if (y - y0_ > SLOP || y0_ - y > SLOP) {
          state_ = DRAG;
          y0_ = lastY_ = y;
        } else if (item_ >= 0 && now - t0_ >= HOLD_FIRE) {
          fired = item_;
          state_ = DONE;      // kolejna akcja dopiero po oderwaniu palca
        }
      }
      if (state_ == DRAG) {
        pos_ = start_ - (y - y0_);
        clamp();
        if (dt > 0) vel_ = vel_ * 0.6f + 0.4f * (float)(lastY_ - y) / dt;
        lastY_ = y;
      }
    } else {
      if (state_ == PRESS) tapped = item_;
      if (state_ != DRAG && state_ != IDLE) vel_ = 0;
      state_ = IDLE;
      if (vel_ != 0) {       // rozped po puszczeniu
        float before = pos_;
        pos_ += vel_ * dt;
        clamp();
        for (float t = dt; t > 0; t -= 16) vel_ *= 0.93f;
        if ((vel_ < 0.03f && vel_ > -0.03f) || pos_ == before) vel_ = 0;
      }
    }
    return fired;
  }

 private:
  enum State { IDLE, PRESS, DRAG, DONE };
  State state_ = IDLE;
  float pos_ = 0, start_ = 0, vel_ = 0;   // vel_ w pikselach na ms
  int y0_ = 0, lastY_ = 0, item_ = -1;
  uint32_t t0_ = 0, last_ = 0;

  void clamp() {
    if (pos_ > maxScroll()) pos_ = (float)maxScroll();
    if (pos_ < 0) pos_ = 0;
  }
  int hit(int y) const {
    if (y < top || y >= top + height) return -1;
    int v = y - top + (int)pos_;
    int i = v / pitch;
    return (i < count && v % pitch < pitch - gap) ? i : -1;
  }
};

// Przygaszanie: po czasie bezczynnosci ekran ciemnieje, pierwszy dotyk tylko go rozjasnia (do oderwania palca).
class Dimmer {
 public:
  uint32_t timeoutMs = 0;   // 0 = nie przygaszaj
  bool dimmed() const { return dimmed_; }
  void wake(uint32_t now) { last_ = now; dimmed_ = false; }
  // zwraca true, gdy dotyk wolno przekazac dalej (do listy)
  bool touch(bool down, uint32_t now) {
    if (down) {
      if (dimmed_) swallow_ = true;
      wake(now);
    } else {
      swallow_ = false;
      if (timeoutMs && now - last_ >= timeoutMs) dimmed_ = true;
    }
    return down && !swallow_;
  }
 private:
  uint32_t last_ = 0;
  bool dimmed_ = false, swallow_ = false;
};
