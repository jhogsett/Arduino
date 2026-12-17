#pragma once

class AsyncDelay{
public:
  AsyncDelay() : _delay_time(0L), _start_time(0L), _running(false) {}

  void start(uint32_t delay_time){
    _delay_time = delay_time;
    restart();
  }

  void restart(){
    _start_time = millis();
    _running = true;
  }

  void reset(){
    _running = false;
  }

  bool update(){
    return _running = millis() - _start_time < _delay_time; 
  }

  // bool running () const { return _running; }

  bool expired() const { return !_running; }

private:
  uint32_t _delay_time;
  uint32_t _start_time;
  bool _running;
};
