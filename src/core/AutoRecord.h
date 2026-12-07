#pragma once

/*
  WheelStat - src/core/AutoRecord.h
  ===========================================================================
  Starting and stopping the recording by itself, from the GPS speed, for a
  rider who would forget the LOG key. Off unless enabled in the settings.

    start  after AUTO_START_HOLD_MS above AUTO_START_SPEED_KMH with a fix;
    stop   after the minutes set standing still: below AUTO_STILL_SPEED_KMH,
           or with no fix (a garage, where the GPS cannot see the sky).

  Between the two speeds neither clock runs: rolling through a pit lane or
  a queue is neither riding off nor parking.

  After a start it fires, it waits for the bike to stand still before it
  can fire another: so a recording stopped by hand while riding is not
  restarted five seconds later, and a start that failed (storage full) is
  not retried on every loop.
  ===========================================================================
*/

#include <stdint.h>

namespace core {

class AutoRecord {
 public:
  enum class Action : uint8_t { None, Start, Stop };

  struct Input {
    bool     enabled;
    bool     recording;
    bool     hasFix;
    float    speedKmh;
    uint32_t stopAfterMs;  // standing still this long stops the recording
    uint32_t nowMs;
  };

  Action update(const Input &in);

  // The rider stopped the recording with the key: no automatic start
  // before the bike has stood still.
  void onManualStop() { armed_ = false; }

 private:
  bool     armed_ = true;
  bool     moving_ = false, still_ = false, recording_ = false;
  uint32_t movingSince_ = 0, stillSince_ = 0;
};

}  // namespace core
