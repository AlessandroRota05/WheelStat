#pragma once

/*
  WheelStat - src/core/UtcTime.h
  ===========================================================================
  Calendar time from the GPS, as Unix time (seconds since 1970-01-01 UTC).
  The device keeps everything in UTC: the time zone is known by the phone
  that shows the sessions, not by the device.
  ===========================================================================
*/

#include <stddef.h>
#include <stdint.h>

namespace core {

struct CivilTime {
  int year, month, day;      // month 1-12, day 1-31
  int hour, minute, second;
};

// A receiver that has not seen a satellite yet sends empty or default date
// fields (year 2000, 1980, day 0...): anything outside this is not a date.
bool plausibleDate(int year, int month, int day);

uint32_t unixFromCivil(const CivilTime &time);
CivilTime civilFromUnix(uint32_t unixSeconds);

// "2026-12-07T14:32:05Z", or "2026-12-07T14:32:05.333Z" with milliseconds
// >= 0. Returns the length, like snprintf; ISO_TIME_SIZE is always enough.
constexpr size_t ISO_TIME_SIZE = 32;
int formatIsoUtc(uint32_t unixSeconds, int milliseconds, char *out, size_t size);

}  // namespace core
