#define BUTTON 2
#define LED 3
#define ON LOW
#define OFF HIGH

bool button_press = false;

enum ButtonState{
  IDLE,
  MAYBE_PRESS,
  REGISTER_PRESS,
  MAYBE_UNPRESS,
  REGISTER_UNPRESS
};

#define DEBOUNCE_TIME 75L

ButtonState button_state = IDLE;
uint32_t button_timer;

class SimpleLatch{
public:
  SimpleLatch() : _state(false), _toggled(false) {};

  bool latch(bool state){
    if(state != _state){
      _toggled = true;
      _state = state;
    }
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


void setup() {

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

}

void button_event(){

  switch(button_state){
    case IDLE:
      button_press = false;
      if(digitalRead(BUTTON) == ON){
        button_timer = millis();
        button_state = MAYBE_PRESS;
      } 
      break;

    case MAYBE_PRESS:
      if(millis() > button_timer + DEBOUNCE_TIME){
        button_state = REGISTER_PRESS;
      }
      if(digitalRead(BUTTON) == OFF){
        button_state = IDLE;
      }
      break;

    case REGISTER_PRESS:
      button_press = true;
      if(digitalRead(BUTTON) == OFF){
        button_timer = millis();
        button_state = MAYBE_UNPRESS;
      } 
      break;

    case MAYBE_UNPRESS:
      if(millis() > button_timer + DEBOUNCE_TIME){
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

  digitalWrite(LED, button_press ? HIGH : LOW);
  delay(1);
}
