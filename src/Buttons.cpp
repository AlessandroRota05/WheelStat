#include "Buttons.h"

#include "../Config.h"
#include "Tuning.h"

namespace buttons {

struct Key {
  uint8_t  pin;
  int      previous;   // previous level, for edge detection
  uint32_t pressedAt;  // millis() of the last press
  bool     heldSeen;   // the hold of this press has been reported
};

// Same order as the Button enum, minus None.
static Key keys[] = {
  { PIN_BTN_UP,   HIGH, 0, true },
  { PIN_BTN_DOWN, HIGH, 0, true },
  { PIN_BTN_OK,   HIGH, 0, true },
  { PIN_BTN_LOG,  HIGH, 0, true },
};
constexpr int KEY_COUNT = sizeof(keys) / sizeof(keys[0]);
constexpr int KEY_OK    = 2;
constexpr int KEY_LOG   = 3;

static uint32_t lastPress = 0;

// True only in the very cycle the button goes from HIGH to LOW: holding it
// generates nothing more. Every press is timed here, whoever asks: so a
// press seen by a blocking screen cannot leave an old time behind and turn
// into a "hold" later.
static bool pressedEdge(Key &key) {
  int level = digitalRead(key.pin);
  bool pressed = (level == LOW && key.previous == HIGH);
  key.previous = level;
  if (pressed) {
    key.pressedAt = millis();
    key.heldSeen  = false;
  }
  return pressed;
}

// Once per press, when the key has been down long enough.
static bool heldEdge(Key &key, uint32_t holdMs) {
  if (key.heldSeen || key.previous != LOW || millis() - key.pressedAt < holdMs) return false;
  key.heldSeen = true;
  return true;
}

void begin() {
  // Buttons to GND with the internal pull-up: they read HIGH at rest.
  for (int i = 0; i < KEY_COUNT; i++) pinMode(keys[i].pin, INPUT_PULLUP);
}

Button poll() {
  // ALL four edges are sampled on every call, so every previous level stays
  // up to date even while the dead time discards the presses.
  int pressed = -1;
  for (int i = KEY_COUNT - 1; i >= 0; i--)
    if (pressedEdge(keys[i])) pressed = i;

  if (pressed >= 0 && millis() - lastPress >= BUTTON_DEADTIME_MS) return (Button)(pressed + 1);

  // A hold has no edge to lose: if a press came first, it is seen next call.
  if (heldEdge(keys[KEY_LOG], LOG_HOLD_TO_STOP_MS)) return Button::LogHeld;
  return Button::None;
}

void holdOff() { lastPress = millis(); }

bool anyPressed() {
  bool any = false;
  for (int i = 0; i < KEY_COUNT; i++) any |= pressedEdge(keys[i]);
  return any;
}

bool okPressed() { return pressedEdge(keys[KEY_OK]); }

}  // namespace buttons
