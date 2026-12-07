#include "AutoRecord.h"

#include "../Tuning.h"

namespace core {

AutoRecord::Action AutoRecord::update(const Input &in) {
  const bool moving = in.hasFix && in.speedKmh >= AUTO_START_SPEED_KMH;
  const bool still  = !in.hasFix || in.speedKmh < AUTO_STILL_SPEED_KMH;

  if (moving && !moving_) movingSince_ = in.nowMs;
  if (still && !still_) stillSince_ = in.nowMs;
  // Standing still counts from the start of the recording at the earliest:
  // one started by hand on a parked bike must not stop at once.
  if (in.recording && !recording_) stillSince_ = in.nowMs;
  moving_    = moving;
  still_     = still;
  recording_ = in.recording;
  if (still) armed_ = true;

  if (!in.enabled) return Action::None;

  if (!in.recording) {
    if (armed_ && moving && in.nowMs - movingSince_ >= AUTO_START_HOLD_MS) {
      armed_ = false;
      return Action::Start;
    }
    return Action::None;
  }

  if (still && in.nowMs - stillSince_ >= in.stopAfterMs) return Action::Stop;
  return Action::None;
}

}  // namespace core
