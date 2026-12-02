
#define BUTTON_PIN 2
#define BUTTON_LED 3

#define RED_LED 4 
#define GREEN_LED 5 
#define BLUE_LED 6 
#define FIRST_LED 4
#define NUM_LEDS 3
#define LED_STARTUP_TIME 100

#define DEBOUNCE_TIME 50L
#define LONGPRESS_TIME 1000L

// #define NOTICE_TIME 300L

#define TOGGLE_ON_TIME 200
#define TOGGLE_OFF_TIME 800

// class AsyncDelay{
// public:
//   AsyncDelay() : _delay_time(0L), _start_time(0L), _running(false) {}

//   void begin(uint32_t delay_time){
//     _delay_time = delay_time;
//     _start_time = millis();
//     _running = true;
//   }

//   void reset(){
//     _running = false;
//   }

//   bool expired(){
//     if(_running){
//       _running = millis() - _start_time < _delay_time; 
//     }
//     return !_running;
//   }

// private:
//   uint32_t _delay_time;
//   uint32_t _start_time;
//   bool _running;
// };

class AsyncTimeToggle{
public:
  AsyncTimeToggle() : _on_time(0), _off_time(0), _running(false), _phase(false), _start_time(0L) {};

  void begin(uint16_t on_time, uint16_t off_time){
    _on_time = on_time;
    _off_time = off_time;
    _running = true;
    _phase = true;
    _start_time = millis();
  }

  // void stop(){
  //   _running = false;
  // }

  void reset(){
    _running = false;
    _phase = false;
  }

  bool update(){
    if(!_running)
      return false;

    if(_phase == true){
      if(millis() - _start_time > _on_time){
        _phase = false;
        _start_time = millis();
      }
    } else {
      if(millis() - _start_time > _off_time){
        _phase = true;
        _start_time = millis();
      }
    }  
    return _phase;
  }

  bool running () const { return _running; }

  bool phase () const { return _phase; }

private:
  bool _running;
  bool _phase;
  uint32_t _start_time;
  uint16_t _on_time;
  uint16_t _off_time;
};

class ButtonController{
public:
  class Latch{
  public:
    Latch() : _state(false), _toggled(false) {};

    bool latch(bool state){
      if(state != _state){
        _toggled = true;
      }

      _state = state;
      return _state;
    }

    bool toggle(){
      return latch(!_state);
    }

    bool latched() {
      return _state;
    }

    bool toggled(){
      bool ret_val = _toggled;
      _toggled = false;
      return ret_val;
    }

  private:
    uint8_t _id;
    bool _state;
    bool _toggled;
  };

  enum State{
    IDLE,
    MAYBE_PRESS,
    MAYBE_LONGPRESS,
    REGISTER_PRESS,
    MAYBE_UNPRESS,
    REGISTER_UNPRESS
  };

  ButtonController(uint8_t button_pin, uint16_t shortpress_time, uint16_t longpress_time) : 
    _button_pin(button_pin), 
    _shortpress_time(shortpress_time), 
    _longpress_time(longpress_time), 
    _button_state(IDLE), 
    _press_timer(0L), 
    _longpress_timer(0L) 
    {}

  void begin(){
    pinMode(_button_pin, INPUT_PULLUP);
  }

  bool pressed(){
    return _pressed_latch.latched();
  }

  bool short_pressed(){
    return _shortpress_latch.toggled();
  }

  bool long_latched(){
    return _longpress_latch.latched();
  }

  // Latch & pressed_latch(){
  //   return _pressed_latch;
  // }

  // Latch & shortpress_latch(){
  //   return _shortpress_latch;
  // }

  // Latch & longpress_latch(){
  //   return _longpress_latch;
  // }

void update(){
  switch(_button_state){
    case IDLE:
      _pressed_latch.latch(false);

      if(digitalRead(_button_pin) == LOW){
        _press_timer = millis();
        _longpress_timer = millis();
        _button_state = MAYBE_PRESS;
      } 
      break;

    case MAYBE_PRESS:
      if(millis() - _press_timer > DEBOUNCE_TIME){
        _pressed_latch.latch(true);
        _button_state = MAYBE_LONGPRESS;
      }
      if(digitalRead(_button_pin) == HIGH){
        _button_state = IDLE;
      }
      break;

    case MAYBE_LONGPRESS:
      if(millis() - _longpress_timer > LONGPRESS_TIME){
        _longpress_latch.toggle();
        // _longpress_latch.latch(true);
        _button_state = REGISTER_PRESS;
      }
      if(digitalRead(_button_pin) == HIGH){
        _press_timer = millis();
        _button_state = MAYBE_UNPRESS;
      } 
      break;

    case REGISTER_PRESS:
      _pressed_latch.latch(true);
      if(digitalRead(_button_pin) == HIGH){
        _press_timer = millis();
        _button_state = MAYBE_UNPRESS;
      } 
      break;

    case MAYBE_UNPRESS:
      if(millis() - _press_timer > DEBOUNCE_TIME){
        _pressed_latch.latch(false);

        if(!_longpress_latch.toggled()){
          _shortpress_latch.toggle();
        }

        _button_state = REGISTER_UNPRESS;
      }
      if(digitalRead(_button_pin) == LOW){
        _button_state = REGISTER_PRESS;
      }
      break;

    case REGISTER_UNPRESS:
      _button_state = IDLE;
      break;
  }
}

private:
  uint8_t _button_pin;

  State _button_state;

  uint16_t _shortpress_time;
  uint16_t _longpress_time;

  uint32_t _press_timer;
  uint32_t _longpress_timer;

  Latch _pressed_latch;
  Latch _shortpress_latch;
  Latch _longpress_latch;
};

ButtonController button_ctrl(BUTTON_PIN, DEBOUNCE_TIME, LONGPRESS_TIME);

void setup() {
  // Serial.begin(115200);

  pinMode(BUTTON_LED, OUTPUT);
  digitalWrite(BUTTON_LED, HIGH);
  delay(LED_STARTUP_TIME);
  digitalWrite(BUTTON_LED, LOW);

  for(int i = 0; i < NUM_LEDS; i++){
    pinMode(FIRST_LED + i, OUTPUT);
    digitalWrite(FIRST_LED + i, HIGH);
    delay(LED_STARTUP_TIME);
    digitalWrite(FIRST_LED + i, LOW);
  }

  button_ctrl.begin();

}

AsyncTimeToggle short_mode_toggle;
AsyncTimeToggle long_mode_toggle;

enum Mode{
  MODE_SHORT,
  MODE_LONG
};

Mode mode = MODE_SHORT;

void short_mode_command(){
  if(short_mode_toggle.running()){
    short_mode_toggle.reset();
  } else {
   short_mode_toggle.begin(TOGGLE_ON_TIME, TOGGLE_OFF_TIME);
  }
}

void short_mode_update(){
  if(short_mode_toggle.update()){
    digitalWrite(RED_LED, HIGH);
  } else {
    digitalWrite(RED_LED, LOW);
  }
}

void short_mode_reset(){
  short_mode_toggle.reset();
  digitalWrite(RED_LED, LOW);
}

void long_mode_command(){
  if(long_mode_toggle.running()){
    long_mode_toggle.reset();
  } else {
    long_mode_toggle.begin(TOGGLE_ON_TIME, TOGGLE_OFF_TIME);
  }
}

void long_mode_update(){
  if(long_mode_toggle.update()){
    digitalWrite(GREEN_LED, HIGH);
  } else {
    digitalWrite(GREEN_LED, LOW);
  }
}

void long_mode_reset(){
  long_mode_toggle.reset();
  digitalWrite(GREEN_LED, LOW);
}

void enter_long_press_mode(bool enter){
  mode = enter ? MODE_LONG : MODE_SHORT;
}

void dispatch_short_press(){
  if(mode == MODE_LONG){
    long_mode_command();
  } else {
    short_mode_command();
  }
}

void dispatch_update(){
  long_mode_update();
  short_mode_update();

  if(!button_ctrl.pressed_latch().latched()){
    digitalWrite(BUTTON_LED, short_mode_toggle.phase() && long_mode_toggle.phase() ? HIGH : LOW);
  }
}

void loop() {
  button_ctrl.update();

  digitalWrite(BUTTON_LED, button_ctrl.pressed() ? HIGH : LOW);

  if(button_ctrl.long_latched()){
    // long pressed mode
    digitalWrite(BLUE_LED, HIGH);
    enter_long_press_mode(true);

  } else {
    // short pressed_mode
    digitalWrite(BLUE_LED, LOW);
    enter_long_press_mode(false);

  }

  if(button_ctrl.short_pressed()){
    dispatch_short_press();
  }

  dispatch_update();

  delay(1);
}
