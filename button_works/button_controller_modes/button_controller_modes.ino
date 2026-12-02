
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

#define NOTICE_TIME 300L

class AsyncDelay{
public:
  AsyncDelay() : _delay_time(0L), _start_time(0L), _running(false) {}

  void begin(uint32_t delay_time){
    _delay_time = delay_time;
    _start_time = millis();
    _running = true;
  }

  void reset(){
    _running = false;
  }

  bool expired(){
    if(_running){
      _running = millis() - _start_time < _delay_time; 
    }
    return !_running;
  }

private:
  uint32_t _delay_time;
  uint32_t _start_time;
  bool _running;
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

  Latch & pressed_latch(){
    return _pressed_latch;
  }

  Latch & shortpress_latch(){
    return _shortpress_latch;
  }

  Latch & longpress_latch(){
    return _longpress_latch;
  }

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

AsyncDelay short_mode_notice;
AsyncDelay long_mode_notice;

enum Mode{
  MODE_SHORT,
  MODE_LONG
};

Mode mode = MODE_SHORT;

void enter_long_press_mode(bool enter){
  Mode new_mode = enter ? MODE_LONG : MODE_SHORT;
  if(new_mode != mode){
    if(mode == MODE_LONG){
      long_mode_reset();
    } else {
      short_mode_reset();
    }
    mode = new_mode;
  }
}

void short_mode_command(){
  short_mode_notice.begin(NOTICE_TIME);
  digitalWrite(RED_LED, HIGH);
}

void short_mode_update(){
  if(short_mode_notice.expired()){
    short_mode_reset();
  }
}

void short_mode_reset(){
  short_mode_notice.reset();
  digitalWrite(RED_LED, LOW);
}

void long_mode_command(){
  long_mode_notice.begin(NOTICE_TIME);
  digitalWrite(GREEN_LED, HIGH);
}

void long_mode_update(){
  if(long_mode_notice.expired()){
    long_mode_reset();
  }
}

void long_mode_reset(){
  long_mode_notice.reset();
  digitalWrite(GREEN_LED, LOW);
}

void dispatch_short_press(){
  if(mode == MODE_LONG){
    long_mode_command();
  } else {
    short_mode_command();
  }
}

void dispatch_update(){
  if(mode == MODE_LONG){
    long_mode_update();
  } else {
    short_mode_update();
  }
}

void loop() {
  button_ctrl.update();

  digitalWrite(BUTTON_LED, button_ctrl.pressed_latch().latched() ? HIGH : LOW);
  digitalWrite(BLUE_LED, button_ctrl.longpress_latch().latched() ? HIGH : LOW);

  if(button_ctrl.longpress_latch().latched()){
    // long pressed mode
    enter_long_press_mode(true);

  } else {
    // short pressed_mode
    enter_long_press_mode(false);

  }

  if(button_ctrl.shortpress_latch().latched()){
    button_ctrl.shortpress_latch().latch(false);
    dispatch_short_press();
  }

  dispatch_update();

  delay(1);
}
