#define BUTTON 2
#define BUTTON_LED 3

#define RED_LED 4 
#define GREEN_LED 5 
#define BLUE_LED 6 
#define FIRST_LED 4
#define NUM_LEDS 3
#define LED_STARTUP_TIME 100

#define ON LOW
#define OFF HIGH

enum ButtonState{
  IDLE,
  MAYBE_PRESS,
  MAYBE_LONGPRESS,
  REGISTER_PRESS,
  MAYBE_UNPRESS,
  REGISTER_UNPRESS
};

#define DEBOUNCE_TIME 100L
#define LONGPRESS_TIME 1000L

#define GLITCH_NOTICE_TIME 500L

ButtonState button_state = IDLE;
uint32_t press_timer;
uint32_t longpress_timer;

class Latch{
public:
  Latch() : _state(false), _toggled(false) {};

  bool latch(bool state){
    if(state != _state){
      _state = state;
      _toggled = true;
    }
    return _state;
  }

  bool toggle(){
    return latch(!_state);
  }

  bool latched() const{
    return _state;
  }

  bool toggled(){
    bool ret_val = _toggled;
    _toggled = false;
    return ret_val;
  }

private:
  bool _state;
  bool _toggled;
};

class AsyncDelay{
public:
  AsyncDelay() : _delay_time(0L), _start_time(0L), _running(false) {}

  void begin(uint32_t delay_time){
    _delay_time = delay_time;
    _start_time = millis();
    _running = true;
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

Latch pressed_latch;
Latch short_press_latch;
Latch long_press_latch;

Latch glitch_latch;
AsyncDelay glitch_notice_delay;

void setup() {

  pinMode(BUTTON, INPUT_PULLUP);

  pinMode(BUTTON_LED, OUTPUT);
  digitalWrite(BUTTON_LED, HIGH);
  delay(LED_STARTUP_TIME);
  digitalWrite(BUTTON_LED, LOW);

  for(int i = 0; i < NUM_LEDS; i++){
    pinMode(FIRST_LED + i, OUTPUT);
    digitalWrite(FIRST_LED + i, ON);
    delay(LED_STARTUP_TIME);
    digitalWrite(FIRST_LED + i, OFF);
  }

  pressed_latch.latch(false);
  short_press_latch.latch(false);
  long_press_latch.latch(false);

  glitch_latch.latch(false);
}

void button_event(){

  switch(button_state){
    case IDLE:
      pressed_latch.latch(false);
      glitch_latch.latch(false);

      if(digitalRead(BUTTON) == ON){
        press_timer = millis();
        longpress_timer = millis();
        button_state = MAYBE_PRESS;
      } 
      break;

    case MAYBE_PRESS:
      if(millis() - press_timer > DEBOUNCE_TIME){
        pressed_latch.latch(true);

        // edge triggered, duplicates long press and short press
        // short_press_latch.toggle();

        button_state = MAYBE_LONGPRESS;
      }
      if(digitalRead(BUTTON) == OFF){
        glitch_latch.latch(true);
        button_state = IDLE;
      }
      break;

    case MAYBE_LONGPRESS:
      if(millis() - longpress_timer > LONGPRESS_TIME){
        long_press_latch.toggle();
        button_state = REGISTER_PRESS;
      }
      if(digitalRead(BUTTON) == OFF){
        press_timer = millis();
        button_state = MAYBE_UNPRESS;
      } 
      break;

    case REGISTER_PRESS:
      pressed_latch.latch(true);
      if(digitalRead(BUTTON) == OFF){
        press_timer = millis();
        button_state = MAYBE_UNPRESS;
      } 
      break;

    case MAYBE_UNPRESS:
      if(millis() - press_timer > DEBOUNCE_TIME){
        pressed_latch.latch(false);

        // implements separate tottle for short and long press
        if(!long_press_latch.toggled()){
          short_press_latch.toggle();
        }

        button_state = REGISTER_UNPRESS;
      }
      if(digitalRead(BUTTON) == ON){
        glitch_latch.latch(true);
        button_state = REGISTER_PRESS;
      }
      break;

    case REGISTER_UNPRESS:
      button_state = IDLE;
      break;
  }
}


void loop() {
  button_event();

  digitalWrite(BUTTON_LED, pressed_latch.latched() ? HIGH : LOW);

  if(glitch_latch.toggled()){
    glitch_notice_delay.begin(GLITCH_NOTICE_TIME);
    digitalWrite(RED_LED, ON);
  }

  if(glitch_notice_delay.expired()){
    digitalWrite(RED_LED, OFF);
  }

  digitalWrite(GREEN_LED, short_press_latch.latched() ? ON : OFF);
  digitalWrite(BLUE_LED, long_press_latch.latched() ? ON : OFF);

  delay(1);
}
