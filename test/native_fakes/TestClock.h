#pragma once

// Test helper, not a fake: lets time pass for an AlarmClock the way the
// firmware does it -- one update() per second. AlarmClock treats a bigger
// jump between two update() calls as the clock having been *set* (DST, NTP,
// Set Time) rather than as that much time going by, so a test that wants
// nine minutes to elapse has to tick through them; a single update() at the
// far end is how a test asks for a clock step instead.

#include "AlarmClock.h"

// Ticks from just after `from` up to and including `to`.
inline void runClock(AlarmClock &clock, const DateTime &from, const DateTime &to) {
  for (int64_t t = (int64_t)from.unixtime() + 1; t <= (int64_t)to.unixtime(); t++) {
    clock.update(DateTime(t));
  }
}
