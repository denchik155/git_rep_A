#pragma once
#include <Arduino.h>

#define BTN_LEFT  1
#define BTN_UP    2
#define BTN_RIGHT 3
#define BTN_DOWN  4

enum { B_LEFT = 0, B_UP, B_RIGHT, B_DOWN, B_COUNT };
static const uint8_t BTN_PINS[B_COUNT] = {BTN_LEFT, BTN_UP, BTN_RIGHT, BTN_DOWN};

#define BTN_DEBOUNCE   25
#define BTN_LONG_MS   700
#define BTN_REP_DELAY 350
#define BTN_REP_RATE  130

class ButtonsClass {
public:
  void begin() {
    for (int i = 0; i < B_COUNT; i++) {
      pinMode(BTN_PINS[i], INPUT_PULLUP);
      _st[i] = _raw[i] = _ev[i] = _rel[i] = _lng[i] = _lngFired[i] = false;
      _tm[i] = _down[i] = _rep[i] = millis();
    }
  }
  void update() {
    uint32_t now = millis();
    for (int i = 0; i < B_COUNT; i++) {
      _ev[i] = _rel[i] = _lng[i] = false;
      bool r = !digitalRead(BTN_PINS[i]);
      if (r != _raw[i]) { _raw[i] = r; _tm[i] = now; }
      if (now - _tm[i] >= BTN_DEBOUNCE && r != _st[i]) {
        _st[i] = r;
        if (r) { _ev[i] = true; _down[i] = now; _rep[i] = now + BTN_REP_DELAY; _lngFired[i] = false; }
        else   { _rel[i] = true; }
      }
      if (_st[i] && !_lngFired[i] && now - _down[i] >= BTN_LONG_MS) { _lng[i] = true; _lngFired[i] = true; }
    }
  }
  bool pressed(int i)  { return _ev[i]; }
  bool released(int i) { return _rel[i]; }
  bool down(int i)     { return _st[i]; }
  bool longPress(int i){ return _lng[i]; }
  bool repeat(int i) {
    if (_ev[i]) return true;
    if (_st[i] && millis() >= _rep[i]) { _rep[i] = millis() + BTN_REP_RATE; return true; }
    return false;
  }
  uint32_t holdMs(int i) { return _st[i] ? millis() - _down[i] : 0; }
private:
  bool _st[B_COUNT], _raw[B_COUNT], _ev[B_COUNT], _rel[B_COUNT], _lng[B_COUNT], _lngFired[B_COUNT];
  uint32_t _tm[B_COUNT], _down[B_COUNT], _rep[B_COUNT];
};
static ButtonsClass btn;

static void btnWaitRelease() {
  uint32_t t0 = millis();
  while (millis() - t0 < 3000) {
    btn.update();
    bool any = false;
    for (int i = 0; i < B_COUNT; i++) if (btn.down(i)) any = true;
    if (!any) break;
    delay(5);
  }
  btn.update();
}