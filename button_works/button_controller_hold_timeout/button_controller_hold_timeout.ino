#include "async_time_toggle.h"
#include "button_controller.h"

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

ButtonController button_ctrl(BUTTON_PIN, DEBOUNCE_TIME, LONGPRESS_TIME, HOLDPRESS_TIME);
AsyncTimeToggle short_mode_toggle;
AsyncTimeToggle long_mode_toggle;

enum Mode {
  MODE_SHORT,
  MODE_LONG
};

Mode mode = MODE_SHORT;

void visual_reset() {
  digitalWrite(BUTTON_LED, HIGH);
  delay(LED_STARTUP_TIME);
  digitalWrite(BUTTON_LED, LOW);

  for (int i = 0; i < NUM_LEDS; i++) {
    digitalWrite(FIRST_LED + i, HIGH);
    delay(LED_STARTUP_TIME);
    digitalWrite(FIRST_LED + i, LOW);
  }
}

void setup() {
  pinMode(BUTTON_LED, OUTPUT);
  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(FIRST_LED + i, OUTPUT);
  }

  visual_reset();
  button_ctrl.begin();
}

void short_mode_command() {
  if (short_mode_toggle.running()) {
    short_mode_toggle.reset();
  } else {
    short_mode_toggle.begin(TOGGLE_ON_TIME, TOGGLE_OFF_TIME);
  }
}

void short_mode_update() {
  digitalWrite(RED_LED, short_mode_toggle.update() ? HIGH : LOW);
}

void short_mode_reset() {
  short_mode_toggle.reset();
  digitalWrite(RED_LED, LOW);
}

void long_mode_command() {
  if (long_mode_toggle.running()) {
    long_mode_toggle.reset();
  } else {
    long_mode_toggle.begin(TOGGLE_ON_TIME, TOGGLE_OFF_TIME);
  }
}

void long_mode_update() {
  digitalWrite(GREEN_LED, long_mode_toggle.update() ? HIGH : LOW);
}

void long_mode_reset() {
  long_mode_toggle.reset();
  digitalWrite(GREEN_LED, LOW);
}

void enter_long_press_mode(bool enter) {
  mode = enter ? MODE_LONG : MODE_SHORT;
}

void dispatch_short_press() {
  if (mode == MODE_LONG) {
    long_mode_command();
  } else {
    short_mode_command();
  }
}

void dispatch_update() {
  long_mode_update();
  short_mode_update();

  if (!button_ctrl.pressed()) {
    digitalWrite(BUTTON_LED, (short_mode_toggle.phase() && long_mode_toggle.phase()) ? HIGH : LOW);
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

  digitalWrite(BUTTON_LED, button_ctrl.press_cue() ? HIGH : LOW);

  if (button_ctrl.long_latched()) {
    digitalWrite(BLUE_LED, HIGH);
    enter_long_press_mode(true);
  } else {
    digitalWrite(BLUE_LED, LOW);
    enter_long_press_mode(false);
  }

  if (button_ctrl.short_pressed()) {
    dispatch_short_press();
  }

  if (button_ctrl.hold_pressed()) {
    reset_all();
  }

  dispatch_update();
  delay(1);
}

// void loop() {
//   button_ctrl.update();

//   if (button_ctrl.in_holdpress_window) {
//     digitalWrite(BUTTON_LED, LOW);
//   } else {
//     digitalWrite(BUTTON_LED, button_ctrl.pressed() ? HIGH : LOW);
//   }

//   if (button_ctrl.long_latched()) {
//     digitalWrite(BLUE_LED, HIGH);
//     enter_long_press_mode(true);
//   } else {
//     digitalWrite(BLUE_LED, LOW);
//     enter_long_press_mode(false);
//   }

//   if (button_ctrl.short_pressed()) {
//     dispatch_short_press();
//   }

//   if (button_ctrl.hold_pressed()) {
//     reset_all();
//   }

//   dispatch_update();
//   delay(1);
// }
