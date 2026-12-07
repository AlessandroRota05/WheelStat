#pragma once

/*
  WheelStat - src/Buttons.h
  ===========================================================================
  The four push buttons: edge detection and the dead time after each press,
  plus LOG held down, which is how a recording is stopped.
  ===========================================================================
*/

#include <Arduino.h>

namespace buttons {

enum class Button : uint8_t { None, Up, Down, Ok, Log, LogHeld };

void begin();

// The button that was just pressed, at most one per call (Up wins over
// Down, then Ok, then Log). Presses during the dead time are discarded.
// The caller ends its handling with holdOff().
//
// LogHeld comes once per press, LOG_HOLD_TO_STOP_MS after the Log of the
// same press, if the key is still down - not subject to the dead time.
Button poll();

// Restarts the dead time. Besides debouncing, it prevents accidental combined
// presses - and after a blocking screen it stops the key that closed it from
// also driving the menu.
void holdOff();

// Raw edges, ignoring the dead time: for the blocking screens.
bool anyPressed();
bool okPressed();

}  // namespace buttons
