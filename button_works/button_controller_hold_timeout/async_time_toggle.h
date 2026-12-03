#pragma once

#include <Arduino.h>

class AsyncTimeToggle {
public:
  AsyncTimeToggle() 
    : _running(false), _phase(false), _start_time(0L), _on_time(0), _off_time(0) {}

  void begin(uint16_t on_time, uint16_t off_time) {
    _on_time = on_time;
    _off_time = off_time;
    _running = true;
    _phase = true;
    _start_time = millis();
  }

  void reset() {
    _running = false;
    _phase = false;
  }

  bool update() {
    if (!_running) {
      return false;
    }

    if (_phase) {
      if (millis() - _start_time >= _on_time) {
        _phase = false;
        _start_time = millis();
      }
    } else {
      if (millis() - _start_time >= _off_time) {
        _phase = true;
        _start_time = millis();
      }
    }
    return _phase;
  }

  bool running() const { return _running; }
  bool phase() const { return _phase; }

private:
  bool _running;
  bool _phase;
  uint32_t _start_time;
  uint16_t _on_time;
  uint16_t _off_time;
};
