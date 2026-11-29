#define BUTTON 2
#define LED 3
#define ON LOW
#define OFF HIGH

bool button_state = false;
bool led_state = false;

void setup() {

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

}

void loop() {
  if(digitalRead(BUTTON) == ON){
    if(button_state == false){
      led_state = !led_state;
      button_state = true;
    }
    while(digitalRead(BUTTON) == ON);
  }else{
    button_state = false;
  }

  digitalWrite(LED, led_state ? HIGH : LOW);
  delay(1);
}
