#pragma once

#include <Arduino.h>
#include <RTClib.h>

#include "Config.h"

// What plays when this alarm fires. Radio falls back to a tone itself if the
// tuned station turns out to be dead air -- see AlarmConfig::DeadAir*.
enum class WakeSource : uint8_t { Radio = 0, ClassicBeep = 1, Chime = 2 };

struct Alarm {
  uint8_t hour = 7;
  uint8_t minute = 0;
  // Bit i set = active on day i, where 0 = Sunday .. 6 = Saturday
  // (matches RTClib's DateTime::dayOfTheWeek()). Defaults to weekdays.
  uint8_t daysMask = 0b0111110;
  bool enabled = false;
  WakeSource wakeSource = WakeSource::Radio;

  bool activeOn(uint8_t dayOfWeek) const { return daysMask & (1 << dayOfWeek); }
};

enum class AlarmState { Idle, Ringing, Snoozed };

// Owns the alarm schedule and the ringing/snooze state machine. Persists
// both to NVS via Preferences -- the schedule, and (so a reboot mid-snooze
// or mid-ring doesn't silently lose the alarm) which alarm is ringing or
// snoozed and until when. Hardware-independent: only needs a current
// DateTime, which is what lets test/test_alarm_clock drive it natively.
class AlarmClock {
 public:
  void begin();

  const Alarm &alarm(uint8_t index) const { return alarms_[index]; }
  void setAlarm(uint8_t index, const Alarm &alarm);
  static constexpr uint8_t count() { return AlarmConfig::MaxAlarms; }

  uint8_t snoozeMinutes() const { return snoozeMinutes_; }
  void setSnoozeMinutes(uint8_t minutes);

  // Call about once a second with the current local time: evaluates the
  // schedule, expires snoozes, and auto-dismisses a ring nobody has answered
  // after AlarmConfig::AutoDismissMinutes.
  //
  // The schedule is evaluated once per minute, on the first call that lands
  // in it -- so an alarm fires when the clock *reaches* its minute, not when
  // an alarm is saved for the minute already in progress. An alarm coming
  // due while another is ringing or snoozed takes over from it.
  //
  // `now` not following on from the previous call (off by more than
  // AlarmConfig::MaxTickSeconds, or backwards) is treated as the clock
  // having been stepped -- a DST change, an NTP correction, Set Time -- and
  // not as that much time having passed: a ring or snooze in progress keeps
  // its remaining duration, minutes skipped by a short forward step are
  // still checked for alarms, and minutes repeated by a short backward step
  // are not checked twice (see AlarmConfig::CatchUpMinutes).
  void update(const DateTime &now);

  void snooze(const DateTime &now);
  void dismiss();

  AlarmState state() const { return state_; }
  int8_t ringingAlarmIndex() const { return ringingIndex_; }
  DateTime snoozeUntil() const { return DateTime((uint32_t)snoozeUntilS_); }

  // Goes up by one every time a ring starts: a scheduled alarm, a snooze
  // running out, or one alarm taking over from another that was still
  // ringing. The last case leaves state() at Ringing throughout, so this is
  // what lets WakeController notice it needs to start over.
  uint16_t ringSerial() const { return ringSerial_; }
  // True if the ring that most recently ended did so through the
  // AutoDismissMinutes timeout rather than someone answering it. Cleared by
  // the next ring starting or a real dismiss().
  bool lastRingAutoDismissed() const { return autoDismissed_; }

 private:
  void save();
  void load();
  void saveRingState();
  void loadRingState();
  // Drops a ring/snooze restored from NVS that the clock says is no longer
  // current -- needs the time, so it runs on the first update(), not in begin().
  void validateRestoredState(int64_t nowS);
  void startRing(uint8_t index, int64_t nowS);
  void goIdle(bool automatic);
  // Index of the first enabled alarm scheduled for the given minute
  // (unixtime / 60), or -1.
  int8_t alarmDueAt(int64_t minute) const;

  Alarm alarms_[AlarmConfig::MaxAlarms];
  uint8_t snoozeMinutes_ = AlarmConfig::DefaultSnoozeMinutes;

  AlarmState state_ = AlarmState::Idle;
  int8_t ringingIndex_ = -1;
  // Both in unixtime seconds, held as int64_t so differences can go
  // negative -- RTClib's unixtime() is uint32_t, and subtracting two of
  // those after the clock had stepped backwards used to wrap to ~4 billion
  // seconds, i.e. "rung for over an hour", dismissing the alarm on the spot.
  int64_t snoozeUntilS_ = 0;
  int64_t ringingSinceS_ = 0;  // for the auto-dismiss timeout; reset on each (re-)ring
  bool autoDismissed_ = false;
  uint16_t ringSerial_ = 0;
  bool restoredStateUnchecked_ = false;

  int64_t lastUpdateS_ = -1;       // previous update()'s time, -1 before the first
  // The newest minute (unixtime / 60) whose schedule has been evaluated, -1
  // before the first. Replaces a per-trigger guard: every minute is looked
  // at exactly once, whether or not anything fired in it.
  int64_t lastScannedMinute_ = -1;
  // The minute the last ring before a reboot started in (restored from NVS),
  // -1 otherwise. The first scan after begin() skips it: without this, a
  // reset a few seconds after dismissing or snoozing an alarm rang it again.
  int64_t handledMinute_ = -1;
};
