#define BUTTON 2
#define LED 3

void setup() {

  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);

}

void loop() {
  digitalWrite(LED, digitalRead(BUTTON) ? LOW : HIGH);
  delay(1);
}
