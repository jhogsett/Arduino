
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
#define HOLDPRESS_TIME 4000L

#define TOGGLE_ON_TIME 200
#define TOGGLE_OFF_TIME 800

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

  void reset(){
    _running = false;
    _phase = false;
  }

  bool update(){
    if(!_running)
      return false;

    if(_phase == true){
      if(millis() - _start_time >= _on_time){
        _phase = false;
        _start_time = millis();
      }
    } else {
      if(millis() - _start_time >= _off_time){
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

    void clear() {
      _state = false;
      _toggled = false;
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
    MAYBE_HOLDPRESS,
    REGISTER_PRESS,
    MAYBE_UNPRESS
    // ,
    // REGISTER_UNPRESS
  };

  ButtonController(uint8_t button_pin, uint16_t shortpress_time, uint16_t longpress_time, uint16_t holdpress_time) : 
    _button_pin(button_pin), 
    _debounce_time(shortpress_time), 
    _longpress_time(longpress_time), 
    _hold_time(holdpress_time),
    _button_state(IDLE), 
    _prior_state(IDLE),
    _debounce_timer(0L), 
    _press_start_timer(0L) 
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

  void reset_long_latch() {
    _longpress_latch.clear();
  }
  
  // keep the button dark when a long press has been registered, and when a hold press is pending or regsitered
  bool suppress_led() const {
    return (_button_state == MAYBE_HOLDPRESS) ||
          (_button_state == REGISTER_PRESS) ||
          (_button_state == MAYBE_UNPRESS && 
            (_prior_state == MAYBE_HOLDPRESS || _prior_state == REGISTER_PRESS));
  }

  bool hold_pressed(){
    return _hold_latch.toggled();
  }

  void update(){
    switch(_button_state){
      case IDLE:
        _pressed_latch.latch(false);

        if(digitalRead(_button_pin) == LOW){
          _debounce_timer = millis();
          _button_state = MAYBE_PRESS;
        } 
        break;

      case MAYBE_PRESS:
        if(digitalRead(_button_pin) == HIGH){
          _button_state = IDLE;
        } else if(millis() - _debounce_timer > _debounce_time){
          _pressed_latch.latch(true);
          _press_start_timer = millis();
          _button_state = MAYBE_LONGPRESS;
        }
        break;

      case MAYBE_LONGPRESS:
        if(digitalRead(_button_pin) == HIGH){
          enter_maybe_unpress();
        } else if(millis() - _press_start_timer > _longpress_time){
          _button_state = MAYBE_HOLDPRESS;
        }
        break;

        case MAYBE_HOLDPRESS:
          if (digitalRead(_button_pin) == HIGH) {
            enter_maybe_unpress();
          } else if (millis() - _press_start_timer > _hold_time) {
            _hold_latch.toggle();
            _button_state = REGISTER_PRESS;
          }
          break;

      case REGISTER_PRESS:
        if(digitalRead(_button_pin) == HIGH){
          enter_maybe_unpress();
        } 
        break;

      case MAYBE_UNPRESS:
        if(digitalRead(_button_pin) == LOW){
          // Bounce detected: restore the exact state we came from
          _button_state = _prior_state;
        } else if(millis() - _debounce_timer > _debounce_time){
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
  // Helper keeps state transitions DRY and prevents forgetting to save _prior_state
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

ButtonController button_ctrl(BUTTON_PIN, DEBOUNCE_TIME, LONGPRESS_TIME, HOLDPRESS_TIME);

void visual_reset(){
  digitalWrite(BUTTON_LED, HIGH);
  delay(LED_STARTUP_TIME);
  digitalWrite(BUTTON_LED, LOW);

  for(int i = 0; i < NUM_LEDS; i++){
    digitalWrite(FIRST_LED + i, HIGH);
    delay(LED_STARTUP_TIME);
    digitalWrite(FIRST_LED + i, LOW);
  }
}

void setup() {
  // Serial.begin(115200);

  pinMode(BUTTON_LED, OUTPUT);
  for(int i = 0; i < NUM_LEDS; i++){
    pinMode(FIRST_LED + i, OUTPUT);
    digitalWrite(FIRST_LED + i, HIGH);
    delay(LED_STARTUP_TIME);
    digitalWrite(FIRST_LED + i, LOW);
  }

  visual_reset();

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

  if(!button_ctrl.pressed()){
    digitalWrite(BUTTON_LED, short_mode_toggle.phase() && long_mode_toggle.phase() ? HIGH : LOW);
  }
}

void reset_all() {
  short_mode_reset();
  long_mode_reset();
  button_ctrl.reset_long_latch(); 

  visual_reset();
}

void loop() {
  button_ctrl.update();

  // // Visual feedback on BUTTON_LED while pressed
  if (button_ctrl.suppress_led()) {
    digitalWrite(BUTTON_LED, LOW);
  } else {
    digitalWrite(BUTTON_LED, button_ctrl.pressed() ? HIGH : LOW);
  }

  if(button_ctrl.long_latched()){
    digitalWrite(BLUE_LED, HIGH);
    enter_long_press_mode(true);

  } else {
    digitalWrite(BLUE_LED, LOW);
    enter_long_press_mode(false);
  }

  if(button_ctrl.short_pressed()){
    dispatch_short_press();
  }

  if (button_ctrl.hold_pressed()) {
    reset_all();
  }

  dispatch_update();

  delay(1);
}
