#include "AlarmClock.h"

#include <Preferences.h>

namespace {
constexpr const char *kNamespace = "alarms";
constexpr const char *kSnoozeKey = "snoozeMin";
constexpr const char *kRingKey = "ring";

constexpr int64_t kAutoDismissSeconds = (int64_t)AlarmConfig::AutoDismissMinutes * 60;

// What saveRingState() writes: the state, which alarm, when the snooze ends
// (Snoozed only), and when the most recent ring started (kept in every
// state, Idle included -- see handledMinute_). Fixed-width fields laid out
// by hand rather than a struct, so padding can't change its size.
constexpr size_t kRingRecordSize = 10;

void putU32(uint8_t *out, uint32_t value) {
  for (uint8_t i = 0; i < 4; i++) out[i] = (uint8_t)(value >> (8 * i));
}
uint32_t getU32(const uint8_t *in) {
  return (uint32_t)in[0] | ((uint32_t)in[1] << 8) | ((uint32_t)in[2] << 16) |
         ((uint32_t)in[3] << 24);
}
}  // namespace

void AlarmClock::begin() {
  load();
  loadRingState();
}

void AlarmClock::setAlarm(uint8_t index, const Alarm &alarm) {
  if (index >= count()) return;
  alarms_[index] = alarm;
  // The on-device menu only ever produces in-range values (it wraps with
  // %24/%60 as you scroll), and the dashboard's own routes validate before
  // calling this -- clamp anyway, so no caller can store an hour/minute
  // that can never match the schedule check, i.e. an alarm that looks
  // configured but can never fire.
  alarms_[index].hour = min<uint8_t>(alarms_[index].hour, 23);
  alarms_[index].minute = min<uint8_t>(alarms_[index].minute, 59);
  save();
}

void AlarmClock::setSnoozeMinutes(uint8_t minutes) {
  snoozeMinutes_ =
      constrain(minutes, AlarmConfig::MinSnoozeMinutes, AlarmConfig::MaxSnoozeMinutes);
  save();
}

int8_t AlarmClock::alarmDueAt(int64_t minute) const {
  DateTime t((uint32_t)(minute * 60));
  for (uint8_t i = 0; i < count(); i++) {
    const Alarm &a = alarms_[i];
    if (a.enabled && a.hour == t.hour() && a.minute == t.minute() &&
        a.activeOn(t.dayOfTheWeek())) {
      return (int8_t)i;
    }
  }
  return -1;
}

void AlarmClock::update(const DateTime &now) {
  const int64_t nowS = (int64_t)now.unixtime();
  const int64_t minute = nowS / 60;

  if (restoredStateUnchecked_) {
    restoredStateUnchecked_ = false;
    validateRestoredState(nowS);
  }

  // The clock was stepped rather than ticked: carry a ring/snooze in
  // progress along with it, so it keeps the duration it had left.
  if (lastUpdateS_ >= 0) {
    int64_t step = nowS - lastUpdateS_;
    if ((step < 0 || step > AlarmConfig::MaxTickSeconds) && state_ != AlarmState::Idle) {
      ringingSinceS_ += step;
      snoozeUntilS_ += step;
      saveRingState();
    }
  }
  lastUpdateS_ = nowS;

  // Which minutes still need their schedule looked at.
  int64_t from = minute;
  bool advance = true;
  if (lastScannedMinute_ >= 0) {
    int64_t gap = minute - lastScannedMinute_;
    if (gap == 0) {
      from = minute + 1;  // this minute is already done
    } else if (gap > 0 && gap <= AlarmConfig::CatchUpMinutes) {
      from = lastScannedMinute_ + 1;  // include any minutes that were skipped
    } else if (gap < 0 && -gap <= AlarmConfig::CatchUpMinutes) {
      // A short step back (the end of DST): these minutes were already
      // evaluated the first time through. Wait for the clock to pass where
      // it had got to before looking again.
      from = minute + 1;
      advance = false;
    }
    // Anything bigger, either way, is the clock being set rather than time
    // passing -- start afresh from the current minute.
  }
  int8_t due = -1;
  for (int64_t m = from; m <= minute; m++) {
    if (m == handledMinute_) continue;  // rang in this minute before the reboot
    int8_t i = alarmDueAt(m);
    if (i >= 0) due = i;  // more than one minute due: the most recent wins
  }
  if (advance) lastScannedMinute_ = minute;
  handledMinute_ = -1;  // only ever applies to the first scan after begin()

  // A newly due alarm rings whatever the current state -- it used to be
  // skipped outright while another alarm was ringing or snoozed, so a
  // backup alarm set 15 minutes after the first never fired on exactly the
  // mornings it was needed. The one exception is the alarm that is already
  // ringing.
  if (due >= 0 && !(state_ == AlarmState::Ringing && due == ringingIndex_)) {
    startRing((uint8_t)due, nowS);
    return;
  }

  if (state_ == AlarmState::Snoozed && nowS >= snoozeUntilS_) {
    // Re-check the snoozed alarm is still enabled before re-ringing it --
    // it may have been disabled (dashboard or on-device menu) during the
    // snooze, in which case there's nothing left to ring back to.
    if (ringingIndex_ >= 0 && ringingIndex_ < count() && alarms_[ringingIndex_].enabled) {
      startRing((uint8_t)ringingIndex_, nowS);
    } else {
      goIdle(/*automatic=*/false);
    }
    return;
  }

  if (state_ == AlarmState::Ringing && nowS - ringingSinceS_ >= kAutoDismissSeconds) {
    goIdle(/*automatic=*/true);
  }
}

void AlarmClock::startRing(uint8_t index, int64_t nowS) {
  state_ = AlarmState::Ringing;
  ringingIndex_ = (int8_t)index;
  ringingSinceS_ = nowS;
  autoDismissed_ = false;
  ringSerial_++;
  saveRingState();
}

void AlarmClock::goIdle(bool automatic) {
  state_ = AlarmState::Idle;
  ringingIndex_ = -1;
  autoDismissed_ = automatic;
  saveRingState();
}

void AlarmClock::snooze(const DateTime &now) {
  if (state_ != AlarmState::Ringing) return;
  state_ = AlarmState::Snoozed;
  snoozeUntilS_ = (int64_t)now.unixtime() + (int64_t)snoozeMinutes_ * 60;
  saveRingState();
}

void AlarmClock::dismiss() {
  if (state_ == AlarmState::Idle) return;  // nothing to dismiss -- and no NVS write
  goIdle(/*automatic=*/false);
}

void AlarmClock::save() {
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putUChar(kSnoozeKey, snoozeMinutes_);
  for (uint8_t i = 0; i < count(); i++) {
    char key[8];
    snprintf(key, sizeof(key), "a%u", i);
    prefs.putBytes(key, &alarms_[i], sizeof(Alarm));
  }
  prefs.end();
}

void AlarmClock::load() {
  Preferences prefs;
  prefs.begin(kNamespace, true);
  snoozeMinutes_ = prefs.getUChar(kSnoozeKey, AlarmConfig::DefaultSnoozeMinutes);
  for (uint8_t i = 0; i < count(); i++) {
    char key[8];
    snprintf(key, sizeof(key), "a%u", i);
    Alarm loaded;
    if (prefs.getBytesLength(key) == sizeof(Alarm)) {
      prefs.getBytes(key, &loaded, sizeof(Alarm));
      alarms_[i] = loaded;
    }
  }
  prefs.end();
}

void AlarmClock::saveRingState() {
  // Written only on a state change (a handful of times per alarm), never
  // per tick.
  uint8_t record[kRingRecordSize] = {(uint8_t)state_, (uint8_t)ringingIndex_};
  putU32(record + 2, state_ == AlarmState::Snoozed ? (uint32_t)snoozeUntilS_ : 0);
  putU32(record + 6, (uint32_t)ringingSinceS_);
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putBytes(kRingKey, record, sizeof(record));
  prefs.end();
}

void AlarmClock::loadRingState() {
  uint8_t record[kRingRecordSize] = {};
  Preferences prefs;
  prefs.begin(kNamespace, true);
  bool present = prefs.getBytesLength(kRingKey) == sizeof(record);
  if (present) prefs.getBytes(kRingKey, record, sizeof(record));
  prefs.end();
  if (!present) return;

  int8_t index = (int8_t)record[1];
  int64_t snoozeUntil = (int64_t)getU32(record + 2);
  int64_t ringStarted = (int64_t)getU32(record + 6);
  // Whatever happened to that ring since (dismissed, snoozed, still going),
  // its minute has been dealt with: coming back up inside it must not ring
  // the same alarm a second time.
  ringingSinceS_ = ringStarted;
  handledMinute_ = ringStarted / 60;

  bool ringing = record[0] == (uint8_t)AlarmState::Ringing;
  bool snoozed = record[0] == (uint8_t)AlarmState::Snoozed;
  if (!ringing && !snoozed) return;
  if (index < 0 || index >= count() || !alarms_[index].enabled) return;

  ringingIndex_ = index;
  if (ringing) {
    state_ = AlarmState::Ringing;
    ringSerial_++;
  } else {
    state_ = AlarmState::Snoozed;
    snoozeUntilS_ = snoozeUntil;
  }
  restoredStateUnchecked_ = true;
}

void AlarmClock::validateRestoredState(int64_t nowS) {
  // A reboot a few minutes into a snooze should still ring when the snooze
  // runs out. A device that was switched off for a day should not start
  // ringing the moment it's plugged back in.
  bool stale = false;
  if (state_ == AlarmState::Ringing) {
    int64_t rungFor = nowS - ringingSinceS_;
    stale = rungFor < 0 || rungFor >= kAutoDismissSeconds;
  } else if (state_ == AlarmState::Snoozed) {
    int64_t overdue = nowS - snoozeUntilS_;
    stale = overdue >= kAutoDismissSeconds ||
            overdue < -(int64_t)AlarmConfig::MaxSnoozeMinutes * 60;
  }
  if (stale) goIdle(/*automatic=*/false);
}
