#include <unity.h>

#include "AlarmClock.h"
#include "Preferences.h"
#include "TestClock.h"

void setUp() { Preferences::resetAll(); }
void tearDown() {}

namespace {
constexpr uint8_t kWeekdays = 0b0111110;  // Mon-Fri
constexpr uint8_t kEveryday = 0b1111111;

// 2026-08-25 is a Tuesday.
DateTime tuesdayAt(uint8_t hour, uint8_t minute, uint8_t second = 0) {
  return DateTime(2026, 8, 25, hour, minute, second);
}
// 2026-08-30 is a Sunday.
DateTime sundayAt(uint8_t hour, uint8_t minute, uint8_t second = 0) {
  return DateTime(2026, 8, 30, hour, minute, second);
}
}  // namespace

void test_starts_idle_with_no_alarms_enabled() {
  AlarmClock clock;
  clock.begin();

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  clock.update(tuesdayAt(7, 30));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_triggers_on_matching_time_and_day() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kWeekdays;
  clock.setAlarm(0, a);

  clock.update(tuesdayAt(7, 30));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(0, clock.ringingAlarmIndex());
}

void test_does_not_trigger_on_a_day_outside_its_mask() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kWeekdays;  // Sunday not included
  clock.setAlarm(0, a);

  clock.update(sundayAt(7, 30));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_does_not_trigger_when_disabled() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = false;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  clock.update(tuesdayAt(7, 30));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_does_not_retrigger_within_the_same_minute() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  clock.update(tuesdayAt(7, 30, 0));
  clock.dismiss();
  // Still within the same minute (7:30:45) -- must not fire again.
  clock.update(tuesdayAt(7, 30, 45));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_snooze_holds_then_re_rings_after_snooze_duration() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  clock.snooze(ringTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));

  // Not yet due: one second short of the 9 minutes.
  DateTime almost = ringTime + TimeSpan(0, 0, 8, 59);
  runClock(clock, ringTime, almost);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));

  // Due: 9 minutes later.
  runClock(clock, almost, ringTime + TimeSpan(0, 0, 9, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
}

void test_disabling_a_snoozed_alarm_prevents_the_re_ring() {
  // Regression: the snooze-expiry branch used to re-ring unconditionally,
  // without rechecking whether the alarm was still enabled -- disabling it
  // (from the dashboard or the on-device menu) during the snooze window
  // used to have no effect, and it rang again anyway once the snooze timer
  // elapsed.
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  clock.snooze(ringTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));

  a.enabled = false;  // disabled while snoozed
  clock.setAlarm(0, a);

  runClock(clock, ringTime, ringTime + TimeSpan(0, 0, 9, 0));  // snooze elapses

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(-1, clock.ringingAlarmIndex());
}

void test_unanswered_ring_auto_dismisses_after_the_timeout() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  DateTime almost = ringTime + TimeSpan(0, 0, AlarmConfig::AutoDismissMinutes, -1);
  runClock(clock, ringTime, almost);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_FALSE(clock.lastRingAutoDismissed());

  runClock(clock, almost, ringTime + TimeSpan(0, 0, AlarmConfig::AutoDismissMinutes, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(-1, clock.ringingAlarmIndex());
  // WakeController reads this to keep a radio alarm nobody answered quiet.
  TEST_ASSERT_TRUE(clock.lastRingAutoDismissed());
}

void test_snooze_re_ring_gets_a_fresh_auto_dismiss_window() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  clock.snooze(ringTime);
  DateTime reRing = ringTime + TimeSpan(0, 0, 9, 0);
  runClock(clock, ringTime, reRing);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  // Measured from the re-ring, not the original ring.
  DateTime almost = reRing + TimeSpan(0, 0, AlarmConfig::AutoDismissMinutes, -1);
  runClock(clock, reRing, almost);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  runClock(clock, almost, reRing + TimeSpan(0, 0, AlarmConfig::AutoDismissMinutes, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_dismiss_clears_ringing_state() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  clock.update(tuesdayAt(7, 30));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  clock.dismiss();
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(-1, clock.ringingAlarmIndex());
}

void test_earliest_matching_alarm_wins_when_two_share_a_time() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);
  clock.setAlarm(1, a);

  clock.update(tuesdayAt(7, 30));

  TEST_ASSERT_EQUAL(0, clock.ringingAlarmIndex());
}

void test_set_alarm_clamps_out_of_range_hour_and_minute() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 99;
  a.minute = 200;
  clock.setAlarm(0, a);

  TEST_ASSERT_EQUAL(23, clock.alarm(0).hour);
  TEST_ASSERT_EQUAL(59, clock.alarm(0).minute);
}

void test_set_snooze_minutes_clamps_to_a_sane_range() {
  AlarmClock clock;
  clock.begin();

  clock.setSnoozeMinutes(0);
  TEST_ASSERT_EQUAL(AlarmConfig::MinSnoozeMinutes, clock.snoozeMinutes());

  clock.setSnoozeMinutes(255);
  TEST_ASSERT_EQUAL(AlarmConfig::MaxSnoozeMinutes, clock.snoozeMinutes());

  clock.setSnoozeMinutes(15);
  TEST_ASSERT_EQUAL(15, clock.snoozeMinutes());
}

void test_settings_persist_across_instances_via_preferences() {
  {
    AlarmClock clock;
    clock.begin();

    Alarm a;
    a.hour = 6;
    a.minute = 15;
    a.enabled = true;
    a.daysMask = kWeekdays;
    clock.setAlarm(1, a);
    clock.setSnoozeMinutes(5);
  }

  // A fresh instance should load what the previous one saved -- Preferences
  // is NOT reset here, unlike setUp(), to simulate a reboot.
  AlarmClock reloaded;
  reloaded.begin();

  TEST_ASSERT_EQUAL(6, reloaded.alarm(1).hour);
  TEST_ASSERT_EQUAL(15, reloaded.alarm(1).minute);
  TEST_ASSERT_TRUE(reloaded.alarm(1).enabled);
  TEST_ASSERT_EQUAL(5, reloaded.snoozeMinutes());
}

// ---- Overlapping alarms ----

void test_a_second_alarm_coming_due_takes_over_from_one_still_ringing() {
  // Regression: the schedule was only looked at while Idle, so a backup
  // alarm set for 15 minutes after the first was skipped outright whenever
  // the first was still ringing (or snoozed) -- exactly the mornings a
  // backup is for.
  AlarmClock clock;
  clock.begin();

  Alarm first;
  first.hour = 7;
  first.minute = 30;
  first.enabled = true;
  first.daysMask = kEveryday;
  clock.setAlarm(0, first);
  Alarm backup = first;
  backup.minute = 45;
  clock.setAlarm(1, backup);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  TEST_ASSERT_EQUAL(0, clock.ringingAlarmIndex());
  uint16_t firstSerial = clock.ringSerial();

  runClock(clock, ringTime, tuesdayAt(7, 45));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(1, clock.ringingAlarmIndex());
  // state() never left Ringing -- the serial is how WakeController tells.
  TEST_ASSERT_TRUE(clock.ringSerial() != firstSerial);
}

void test_a_second_alarm_coming_due_rings_through_a_snooze() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(30);

  Alarm first;
  first.hour = 7;
  first.minute = 30;
  first.enabled = true;
  first.daysMask = kEveryday;
  clock.setAlarm(0, first);
  Alarm backup = first;
  backup.minute = 45;
  clock.setAlarm(1, backup);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  clock.snooze(ringTime);  // would hold until 8:00

  runClock(clock, ringTime, tuesdayAt(7, 45));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(1, clock.ringingAlarmIndex());
}

void test_the_ringing_alarm_does_not_restart_itself_every_minute() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  uint16_t serial = clock.ringSerial();

  runClock(clock, ringTime, tuesdayAt(7, 40));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(serial, clock.ringSerial());
}

void test_an_alarm_saved_for_the_minute_already_in_progress_waits_for_tomorrow() {
  // Regression: enabling an alarm whose time happened to match the minute
  // already showing fired it there and then, mid-edit. A minute is
  // evaluated once, when the clock reaches it.
  AlarmClock clock;
  clock.begin();
  clock.update(tuesdayAt(7, 30, 5));  // the 7:30 minute has now been looked at

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  runClock(clock, tuesdayAt(7, 30, 5), tuesdayAt(7, 31, 30));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

// ---- The clock being stepped (DST, NTP, Set Time) ----

void test_a_backwards_clock_step_does_not_dismiss_a_ringing_alarm() {
  // Regression: elapsed ring time was computed from two unsigned unixtimes,
  // so the clock going back (the end of DST, an NTP correction) wrapped to
  // ~4 billion seconds and auto-dismissed the alarm on the spot.
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 1;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = sundayAt(1, 30);
  clock.update(ringTime);
  runClock(clock, ringTime, sundayAt(2, 0));  // rung for 30 minutes

  clock.update(sundayAt(1, 0, 1));  // 02:00 -> 01:00
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  // It keeps the 30 minutes it had left: still ringing after 29 more...
  runClock(clock, sundayAt(1, 0, 1), sundayAt(1, 29, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  // ...and it is not restarted by passing 1:30 a second time...
  uint16_t serial = clock.ringSerial();
  runClock(clock, sundayAt(1, 29, 0), sundayAt(1, 30, 1));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(serial, clock.ringSerial());
}

void test_a_backwards_clock_step_does_not_ring_the_same_alarm_twice() {
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 1;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = sundayAt(1, 30);
  clock.update(ringTime);
  clock.dismiss();
  runClock(clock, ringTime, sundayAt(2, 0));

  clock.update(sundayAt(1, 0, 1));  // 02:00 -> 01:00
  runClock(clock, sundayAt(1, 0, 1), sundayAt(2, 5));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_an_alarm_in_an_hour_skipped_by_a_forward_step_still_rings() {
  // The start of DST: 01:59:59 is followed by 03:00:00, and an alarm set
  // for 02:30 has no minute of its own that day. It rings at the step
  // instead of being silently dropped.
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 2;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  clock.update(sundayAt(1, 59, 58));
  clock.update(sundayAt(1, 59, 59));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));

  clock.update(sundayAt(3, 0, 0));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
  TEST_ASSERT_EQUAL(0, clock.ringingAlarmIndex());
}

void test_setting_the_clock_far_ahead_does_not_ring_alarms_it_jumped_over() {
  // Past AlarmConfig::CatchUpMinutes it is the clock being set, not a DST
  // step -- nothing in between should fire.
  AlarmClock clock;
  clock.begin();

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  clock.update(tuesdayAt(6, 0));
  clock.update(tuesdayAt(12, 0));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
}

void test_a_clock_step_during_a_snooze_keeps_the_time_remaining() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  clock.snooze(ringTime);
  runClock(clock, ringTime, tuesdayAt(7, 34));  // 4 minutes in, 5 to go

  clock.update(tuesdayAt(10, 0));  // someone sets the clock
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));

  runClock(clock, tuesdayAt(10, 0), tuesdayAt(10, 4, 59));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));
  runClock(clock, tuesdayAt(10, 4, 59), tuesdayAt(10, 5, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
}

// ---- Ring state across a reboot ----

void test_a_snooze_survives_a_reboot() {
  // Regression: which alarm was snoozed, and until when, lived only in RAM
  // -- a brown-out or watchdog reset during a snooze lost the alarm for
  // good.
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  DateTime ringTime = tuesdayAt(7, 30);
  {
    AlarmClock clock;
    clock.begin();
    clock.setSnoozeMinutes(9);
    clock.setAlarm(0, a);
    clock.update(ringTime);
    clock.snooze(ringTime);
  }

  AlarmClock rebooted;
  rebooted.begin();
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(rebooted.state()));

  rebooted.update(tuesdayAt(7, 32));  // back up two minutes later
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(rebooted.state()));
  runClock(rebooted, tuesdayAt(7, 32), tuesdayAt(7, 39));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(rebooted.state()));
  TEST_ASSERT_EQUAL(0, rebooted.ringingAlarmIndex());
}

void test_a_ring_in_progress_survives_a_reboot() {
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  {
    AlarmClock clock;
    clock.begin();
    clock.setAlarm(0, a);
    clock.update(tuesdayAt(7, 30));
  }

  AlarmClock rebooted;
  rebooted.begin();
  rebooted.update(tuesdayAt(7, 31, 10));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(rebooted.state()));
  TEST_ASSERT_EQUAL(0, rebooted.ringingAlarmIndex());
}

void test_a_stale_ring_is_dropped_after_a_long_power_off() {
  // Unplugged mid-ring and plugged back in the next day: it must not start
  // ringing the moment it boots.
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  {
    AlarmClock clock;
    clock.begin();
    clock.setAlarm(0, a);
    clock.update(tuesdayAt(7, 30));
  }

  AlarmClock rebooted;
  rebooted.begin();
  rebooted.update(DateTime(2026, 8, 26, 15, 0, 0));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(rebooted.state()));
}

void test_a_dismissed_alarm_stays_dismissed_after_a_reboot() {
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  {
    AlarmClock clock;
    clock.begin();
    clock.setAlarm(0, a);
    clock.update(tuesdayAt(7, 30));
    clock.dismiss();
  }

  AlarmClock rebooted;
  rebooted.begin();
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(rebooted.state()));
  // Still inside 7:30 when it comes back up: that minute was already
  // handled before the reset, so it must not ring a second time.
  rebooted.update(tuesdayAt(7, 30, 40));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(rebooted.state()));
}

void test_a_reboot_in_the_alarms_own_minute_does_not_cancel_the_snooze() {
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  {
    AlarmClock clock;
    clock.begin();
    clock.setSnoozeMinutes(9);
    clock.setAlarm(0, a);
    clock.update(tuesdayAt(7, 30));
    clock.snooze(tuesdayAt(7, 30, 10));
  }

  AlarmClock rebooted;
  rebooted.begin();
  rebooted.update(tuesdayAt(7, 30, 40));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(rebooted.state()));
}

void test_booting_into_an_alarms_minute_rings_it() {
  // The other side of the two tests above: with no earlier ring on record
  // for this minute, a clock that powers up at 7:30:20 still rings.
  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  {
    AlarmClock clock;
    clock.begin();
    clock.setAlarm(0, a);
    clock.update(DateTime(2026, 8, 24, 7, 30, 0));  // rang, and was dismissed, yesterday
    clock.dismiss();
  }

  AlarmClock rebooted;
  rebooted.begin();
  rebooted.update(tuesdayAt(7, 30, 20));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(rebooted.state()));
}

// ---- Edges ----

void test_a_snooze_carries_across_midnight() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 23;
  a.minute = 55;
  a.enabled = true;
  a.daysMask = 1 << 2;  // Tuesday only -- the re-ring lands on Wednesday
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(23, 55);
  clock.update(ringTime);
  clock.snooze(ringTime);
  runClock(clock, ringTime, DateTime(2026, 8, 26, 0, 3, 59));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Snoozed), static_cast<int>(clock.state()));

  runClock(clock, DateTime(2026, 8, 26, 0, 3, 59), DateTime(2026, 8, 26, 0, 4, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
}

void test_snoozing_again_while_snoozed_does_not_push_the_time_back() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);

  Alarm a;
  a.hour = 7;
  a.minute = 30;
  a.enabled = true;
  a.daysMask = kEveryday;
  clock.setAlarm(0, a);

  DateTime ringTime = tuesdayAt(7, 30);
  clock.update(ringTime);
  clock.snooze(ringTime);
  uint32_t until = clock.snoozeUntil().unixtime();

  runClock(clock, ringTime, tuesdayAt(7, 35));
  clock.snooze(tuesdayAt(7, 35));  // a second press, five minutes in

  TEST_ASSERT_EQUAL(until, clock.snoozeUntil().unixtime());
}

void test_days_and_wake_source_persist_across_instances() {
  {
    AlarmClock clock;
    clock.begin();
    Alarm a;
    a.hour = 6;
    a.minute = 15;
    a.enabled = true;
    a.daysMask = 0b1000001;  // Sunday and Saturday: the two end bits
    a.wakeSource = WakeSource::Chime;
    clock.setAlarm(2, a);
  }

  AlarmClock reloaded;
  reloaded.begin();

  TEST_ASSERT_EQUAL(0b1000001, reloaded.alarm(2).daysMask);
  TEST_ASSERT_EQUAL(static_cast<int>(WakeSource::Chime),
                     static_cast<int>(reloaded.alarm(2).wakeSource));
  TEST_ASSERT_TRUE(reloaded.alarm(2).activeOn(0));
  TEST_ASSERT_TRUE(reloaded.alarm(2).activeOn(6));
  TEST_ASSERT_FALSE(reloaded.alarm(2).activeOn(3));
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_starts_idle_with_no_alarms_enabled);
  RUN_TEST(test_triggers_on_matching_time_and_day);
  RUN_TEST(test_does_not_trigger_on_a_day_outside_its_mask);
  RUN_TEST(test_does_not_trigger_when_disabled);
  RUN_TEST(test_does_not_retrigger_within_the_same_minute);
  RUN_TEST(test_snooze_holds_then_re_rings_after_snooze_duration);
  RUN_TEST(test_disabling_a_snoozed_alarm_prevents_the_re_ring);
  RUN_TEST(test_unanswered_ring_auto_dismisses_after_the_timeout);
  RUN_TEST(test_snooze_re_ring_gets_a_fresh_auto_dismiss_window);
  RUN_TEST(test_dismiss_clears_ringing_state);
  RUN_TEST(test_earliest_matching_alarm_wins_when_two_share_a_time);
  RUN_TEST(test_set_alarm_clamps_out_of_range_hour_and_minute);
  RUN_TEST(test_set_snooze_minutes_clamps_to_a_sane_range);
  RUN_TEST(test_settings_persist_across_instances_via_preferences);
  RUN_TEST(test_a_second_alarm_coming_due_takes_over_from_one_still_ringing);
  RUN_TEST(test_a_second_alarm_coming_due_rings_through_a_snooze);
  RUN_TEST(test_the_ringing_alarm_does_not_restart_itself_every_minute);
  RUN_TEST(test_an_alarm_saved_for_the_minute_already_in_progress_waits_for_tomorrow);
  RUN_TEST(test_a_backwards_clock_step_does_not_dismiss_a_ringing_alarm);
  RUN_TEST(test_a_backwards_clock_step_does_not_ring_the_same_alarm_twice);
  RUN_TEST(test_an_alarm_in_an_hour_skipped_by_a_forward_step_still_rings);
  RUN_TEST(test_setting_the_clock_far_ahead_does_not_ring_alarms_it_jumped_over);
  RUN_TEST(test_a_clock_step_during_a_snooze_keeps_the_time_remaining);
  RUN_TEST(test_a_snooze_survives_a_reboot);
  RUN_TEST(test_a_ring_in_progress_survives_a_reboot);
  RUN_TEST(test_a_stale_ring_is_dropped_after_a_long_power_off);
  RUN_TEST(test_a_dismissed_alarm_stays_dismissed_after_a_reboot);
  RUN_TEST(test_a_reboot_in_the_alarms_own_minute_does_not_cancel_the_snooze);
  RUN_TEST(test_booting_into_an_alarms_minute_rings_it);
  RUN_TEST(test_a_snooze_carries_across_midnight);
  RUN_TEST(test_snoozing_again_while_snoozed_does_not_push_the_time_back);
  RUN_TEST(test_days_and_wake_source_persist_across_instances);
  return UNITY_END();
}
