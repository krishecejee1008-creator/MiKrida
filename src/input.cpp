#include "input.h"
#include "config.h"
#include <Arduino.h>

#define DEBOUNCE_MS 30

static const uint8_t _pins[BTN_COUNT] = {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_ACTION
};

struct BtnState {
    bool          raw;
    bool          stable;
    bool          prev;
    unsigned long lastChange;
    unsigned long pressStart;   // when button became stable-pressed
};

static BtnState _btns[BTN_COUNT];
static uint8_t  _mask      = 0;
static uint8_t  _freshMask = 0;

void input_init() {
    for (int i = 0; i < BTN_COUNT; i++) {
        pinMode(_pins[i], INPUT_PULLUP);
        _btns[i] = { false, false, false, 0, 0 };
    }
}

void input_update() {
    unsigned long now = millis();
    _freshMask = 0;

    for (int i = 0; i < BTN_COUNT; i++) {
        bool raw = (digitalRead(_pins[i]) == LOW);

        if (raw != _btns[i].raw) {
            _btns[i].raw        = raw;
            _btns[i].lastChange = now;
        }

        if ((now - _btns[i].lastChange) >= DEBOUNCE_MS) {
            _btns[i].prev   = _btns[i].stable;
            _btns[i].stable = _btns[i].raw;

            // Rising edge — fresh press
            if (!_btns[i].prev && _btns[i].stable) {
                _freshMask        |= (1 << i);
                _btns[i].pressStart = now;
            }

            if (_btns[i].stable)  _mask |=  (1 << i);
            else                  _mask &= ~(1 << i);
        }
    }
}

uint8_t   input_getMask()      { return _mask; }
uint8_t   input_getFreshMask() { return _freshMask; }

Direction input_getDirection() {
    if (_mask & (1 << BIT_UP))    return DIR_UP;
    if (_mask & (1 << BIT_DOWN))  return DIR_DOWN;
    if (_mask & (1 << BIT_LEFT))  return DIR_LEFT;
    if (_mask & (1 << BIT_RIGHT)) return DIR_RIGHT;
    return DIR_NONE;
}

// Returns true if the button at bit position has been held for >= ms
bool input_heldFor(uint8_t bit, uint32_t ms) {
    if (!(_mask & (1 << bit))) return false;
    return (millis() - _btns[bit].pressStart) >= ms;
}
