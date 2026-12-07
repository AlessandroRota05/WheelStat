#include "UtcTime.h"

#include <stdio.h>

namespace core {

bool plausibleDate(int year, int month, int day) {
  return year >= 2024 && year <= 2099 && month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

// Days from 1970-01-01 and back, for the proleptic Gregorian calendar: the
// algorithms of Howard Hinnant ("chrono-compatible low-level date
// algorithms"), restricted to years after 1970.
uint32_t unixFromCivil(const CivilTime &time) {
  const int      year = time.year - (time.month <= 2 ? 1 : 0);
  const int      era  = year / 400;
  const unsigned yoe  = (unsigned)(year - era * 400);                                    // 0-399
  const unsigned doy  = (153u * (unsigned)(time.month + (time.month > 2 ? -3 : 9)) + 2) / 5 +
                        (unsigned)time.day - 1;                                          // 0-365
  const unsigned doe  = yoe * 365 + yoe / 4 - yoe / 100 + doy;                           // 0-146096
  const long     days = era * 146097L + (long)doe - 719468L;
  return (uint32_t)days * 86400u + (uint32_t)(time.hour * 3600 + time.minute * 60 + time.second);
}

CivilTime civilFromUnix(uint32_t unixSeconds) {
  CivilTime time;
  const uint32_t seconds = unixSeconds % 86400u;
  time.hour   = (int)(seconds / 3600);
  time.minute = (int)(seconds / 60 % 60);
  time.second = (int)(seconds % 60);

  const long     z   = (long)(unixSeconds / 86400u) + 719468L;
  const long     era = z / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp  = (5 * doy + 2) / 153;
  time.day   = (int)(doy - (153 * mp + 2) / 5 + 1);
  time.month = (int)(mp < 10 ? mp + 3 : mp - 9);
  time.year  = (int)(yoe + era * 400) + (time.month <= 2 ? 1 : 0);
  return time;
}

int formatIsoUtc(uint32_t unixSeconds, int milliseconds, char *out, size_t size) {
  const CivilTime t = civilFromUnix(unixSeconds);
  if (milliseconds < 0)
    return snprintf(out, size, "%04d-%02d-%02dT%02d:%02d:%02dZ", t.year, t.month, t.day,
                    t.hour, t.minute, t.second);
  return snprintf(out, size, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", t.year, t.month, t.day,
                  t.hour, t.minute, t.second, milliseconds % 1000);
}

}  // namespace core
