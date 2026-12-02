#pragma once

#include <Arduino.h>

class ButtonController {
public:
  class Latch {
  public:
    Latch() : _state(false), _toggled(false) {}

    bool latch(bool state) {
      if (state != _state) {
        _toggled = true;
      }
      _state = state;
      return _state;
    }

    bool toggle() {
      return latch(!_state);
    }

    void clear() {
      _state = false;
      _toggled = false;
    }

    bool latched() const {
      return _state;
    }

    bool toggled() {
      bool ret_val = _toggled;
      _toggled = false;
      return ret_val;
    }

  private:
    bool _state;
    bool _toggled;
  };

  enum State {
    IDLE,
    MAYBE_PRESS,
    MAYBE_LONGPRESS,
    MAYBE_HOLDPRESS,
    REGISTER_PRESS,
    MAYBE_UNPRESS
  };

  ButtonController(uint8_t button_pin, uint16_t debounce_time, uint16_t longpress_time, uint16_t holdpress_time)
    : _button_pin(button_pin),
      _button_state(IDLE),
      _prior_state(IDLE),
      _debounce_time(debounce_time),
      _longpress_time(longpress_time),
      _hold_time(holdpress_time),
      _debounce_timer(0L),
      _press_start_timer(0L) {}

  void begin() {
    pinMode(_button_pin, INPUT_PULLUP);
  }

  bool pressed() const {
    return _pressed_latch.latched();
  }

  bool short_pressed() {
    return _shortpress_latch.toggled();
  }

  bool long_latched() const {
    return _longpress_latch.latched();
  }

  void reset_long_latch() {
    _longpress_latch.clear();
  }

  bool hold_pressed() {
    return _hold_latch.toggled();
  }

  // True when the long-press threshold has passed (or is debouncing release afterward)
  bool suppress_led() const {
    return (_button_state == MAYBE_HOLDPRESS) ||
           (_button_state == REGISTER_PRESS) ||
           (_button_state == MAYBE_UNPRESS &&
            (_prior_state == MAYBE_HOLDPRESS || _prior_state == REGISTER_PRESS));
  }

  void update() {
    switch (_button_state) {
      case IDLE:
        _pressed_latch.latch(false);

        if (digitalRead(_button_pin) == LOW) {
          _debounce_timer = millis();
          _button_state = MAYBE_PRESS;
        }
        break;

      case MAYBE_PRESS:
        if (digitalRead(_button_pin) == HIGH) {
          _button_state = IDLE;
        } else if (millis() - _debounce_timer >= _debounce_time) {
          _pressed_latch.latch(true);
          _press_start_timer = millis();
          _button_state = MAYBE_LONGPRESS;
        }
        break;

      case MAYBE_LONGPRESS:
        if (digitalRead(_button_pin) == HIGH) {
          enter_maybe_unpress();
        } else if (millis() - _press_start_timer >= _longpress_time) {
          _button_state = MAYBE_HOLDPRESS;
        }
        break;

      case MAYBE_HOLDPRESS:
        if (digitalRead(_button_pin) == HIGH) {
          enter_maybe_unpress();
        } else if (millis() - _press_start_timer >= _hold_time) {
          _hold_latch.toggle();
          _button_state = REGISTER_PRESS;
        }
        break;

      case REGISTER_PRESS:
        if (digitalRead(_button_pin) == HIGH) {
          enter_maybe_unpress();
        }
        break;

      case MAYBE_UNPRESS:
        if (digitalRead(_button_pin) == LOW) {
          _button_state = _prior_state;
        } else if (millis() - _debounce_timer >= _debounce_time) {
          _pressed_latch.latch(false);

          if (_prior_state == MAYBE_LONGPRESS) {
            _shortpress_latch.toggle();
          } else if (_prior_state == MAYBE_HOLDPRESS) {
            _longpress_latch.toggle();
          }

          _button_state = IDLE;
        }
        break;
    }
  }

private:
  void enter_maybe_unpress() {
    _prior_state = _button_state;
    _debounce_timer = millis();
    _button_state = MAYBE_UNPRESS;
  }

  uint8_t _button_pin;

  State _button_state;
  State _prior_state;

  uint16_t _debounce_time;
  uint16_t _longpress_time;
  uint16_t _hold_time;

  uint32_t _debounce_timer;
  uint32_t _press_start_timer;

  Latch _pressed_latch;
  Latch _shortpress_latch;
  Latch _longpress_latch;
  Latch _hold_latch;
};
