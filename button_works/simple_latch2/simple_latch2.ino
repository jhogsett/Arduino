#define BUTTON 2
#define LED 3
#define ON LOW
#define OFF HIGH

// bool button_press = false;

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

ButtonState button_state = IDLE;
uint32_t press_timer;
uint32_t longpress_timer;

class SimpleLatch{
public:
  SimpleLatch() : _state(false), _toggled(false) {};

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

// class SimpleToggler{
// public:
//   SimpleTogger(uint32_t on_time, uint32_t off_time) : _on_time(on_time), _off_time(off_time), _state(false) {}; 

//   void begin()

//   bool step(){
//     if(_state == false){

//     } else {

//     }
//   }

// private:
//   bool _state;
//   uint32_t _on_time;
//   uint32_t _off_time;

// };

SimpleLatch press_latch;
SimpleLatch longpress_latch;

void setup() {

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

  press_latch.latch(false);
  longpress_latch.latch(false);

}

void button_event(){

  switch(button_state){
    case IDLE:
      // button_press = false;
      // press_latch.latch(false);
      if(digitalRead(BUTTON) == ON){
        press_timer = millis();
        longpress_timer = millis();
        button_state = MAYBE_PRESS;
      } 
      break;

    case MAYBE_PRESS:
      if(millis() > press_timer + DEBOUNCE_TIME){
        press_latch.toggle();
        button_state = MAYBE_LONGPRESS;
        // button_state = REGISTER_PRESS;
      }
      if(digitalRead(BUTTON) == OFF){
        button_state = IDLE;
      }
      break;

    case MAYBE_LONGPRESS:
      if(millis() > longpress_timer + LONGPRESS_TIME){
        longpress_latch.toggle();
        // longpress_latch.latch(true);
        button_state = REGISTER_PRESS;
      }
      if(digitalRead(BUTTON) == OFF){
        press_timer = millis();
        button_state = MAYBE_UNPRESS;
      } 
      break;

    case REGISTER_PRESS:
      // button_press = true;
      // press_latch.latch(true);
      // press_latch.toggle();
      if(digitalRead(BUTTON) == OFF){
        press_timer = millis();
        button_state = MAYBE_UNPRESS;
      } 
      break;

    case MAYBE_UNPRESS:
      if(millis() > press_timer + DEBOUNCE_TIME){
        // longpress_latch.latch(false);
        button_state = REGISTER_UNPRESS;
      }
      if(digitalRead(BUTTON) == ON){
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

  if(press_latch.toggled()){
    analogWrite(LED, press_latch.latched() ? 25 : 0);
  }

  if(longpress_latch.toggled()){
    digitalWrite(LED, longpress_latch.latched() ? HIGH : LOW);
  }
  delay(1);
}
