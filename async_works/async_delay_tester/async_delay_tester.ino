#include <async_delay.h>

#define BUTTON_PIN 2
#define BUTTON_LED 3

#define DEL_TIME 1000

AsyncDelay adelay;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUTTON_LED, OUTPUT);
  digitalWrite(BUTTON_LED, LOW);
}

enum State{
  IDLE,
  START,
  GOING,
  STOPPING,
  STOP
};

State state = IDLE;

bool button_pressed(){
  return digitalRead(BUTTON_PIN) == LOW;
}

void loop() {

  switch(state){
    case IDLE:
      if(button_pressed())
        state = START;
      break;

    case START:
      digitalWrite(BUTTON_LED, HIGH);
      adelay.start(DEL_TIME);
      state = GOING;
      break;

    case GOING:
      if(!adelay.update())
        state = STOPPING;
      break;

    case STOPPING:
      digitalWrite(BUTTON_LED, LOW);
      state = STOP;
      break;

    case STOP:    
      if(!button_pressed()){
        state = IDLE;
      }
  }
}
