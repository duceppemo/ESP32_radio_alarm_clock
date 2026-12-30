#include <unity.h>

#include "AlarmClock.h"
#include "AlarmSound.h"
#include "Preferences.h"
#include "RadioTuner.h"
#include "RegionStore.h"
#include "SI4735.h"
#include "TestClock.h"
#include "WakeController.h"

void setUp() {
  Preferences::resetAll();
  SI4735::resetSimulatedRssi();
  SI4735::resetSimulatedSnr();
  SI4735::resetSimulatedPresent();
  native_fake_millis_value() = 0;
}
void tearDown() {}

namespace {
// Fires alarm 0 (given the caller has already set it via clock.setAlarm)
// by driving the clock's own scheduling logic for real, rather than poking
// private state.
void ring(AlarmClock &clock, const Alarm &alarm) {
  clock.setAlarm(0, alarm);
  clock.update(DateTime(2026, 8, 25, alarm.hour, alarm.minute, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));
}

// Runs the once-a-second tick through the dead-air check: the first reading
// is taken DeadAirCheckDelaySeconds into the ring, and it takes
// DeadAirSamples of them (one per tick) to give up on the station.
void tickThroughDeadAirCheck(WakeController &wake) {
  native_fake_millis_value() += AlarmConfig::DeadAirCheckDelaySeconds * 1000UL;
  for (uint8_t i = 0; i < AlarmConfig::DeadAirSamples; i++) {
    wake.tickSlow(DateTime(2026, 8, 25, 7, 0, AlarmConfig::DeadAirCheckDelaySeconds + i));
    native_fake_millis_value() += 1000;
  }
}
}  // namespace

void test_radio_wake_ramps_from_start_volume_to_target() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);  // this is the ramp target

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  native_fake_millis_value() = 1000;
  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  TEST_ASSERT_EQUAL(AlarmConfig::WakeRampStartVolume, radio.volume());
  TEST_ASSERT_FALSE(radio.muted());

  uint32_t rampMs = (uint32_t)AlarmConfig::WakeRampSeconds * 1000UL;
  native_fake_millis_value() = 1000 + rampMs / 2;  // halfway through the ramp
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  TEST_ASSERT_EQUAL(4 + (30 - 4) / 2, radio.volume());

  native_fake_millis_value() = 1000 + rampMs;  // ramp complete
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  TEST_ASSERT_EQUAL(30, radio.volume());
}

void test_manual_volume_change_during_ramp_overrides_it() {
  // Regression: the ramp used to re-assert its own computed volume every
  // tickSlow(), so a Vol+/Vol- press (or the dashboard slider) during a
  // ring took effect for under a second before being silently overwritten
  // -- the controls felt dead while an alarm was ringing.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);  // ramp starts, volume -> WakeRampStartVolume

  radio.volumeUp();  // user presses Vol+ mid-ramp: jumps to the saved 30 (skip-ramp)
  TEST_ASSERT_EQUAL(30, radio.volume());

  native_fake_millis_value() = 1;  // next tick, still well inside the ramp
  wake.tickSlow(ringTime);

  // Without the fix, this tick's ramp math would overwrite the user's
  // press with a freshly-computed (lower) transient value. Note nothing
  // *persisted* changed here (30 -> 30), so the override has to be
  // detected off the live value.
  TEST_ASSERT_EQUAL(30, radio.volume());
  TEST_ASSERT_EQUAL(30, radio.persistedVolume());  // one press did NOT save a quiet step
}

void test_volume_down_during_ramp_also_overrides_it() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  uint32_t rampMs = (uint32_t)AlarmConfig::WakeRampSeconds * 1000UL;
  wake.tickSlow(ringTime);
  native_fake_millis_value() = rampMs / 2;
  wake.tickSlow(ringTime);
  uint8_t midRamp = radio.volume();

  radio.volumeDown();  // quieter, please
  TEST_ASSERT_EQUAL(midRamp - 1, radio.volume());

  native_fake_millis_value() += 1000;
  wake.tickSlow(ringTime);  // ramp would have pushed it back up
  TEST_ASSERT_EQUAL(midRamp - 1, radio.volume());
}

void test_radio_wake_with_no_tuner_module_falls_back_to_tone_immediately() {
  // Without a chip on the bus, the ramp is silent and the dead-air check
  // wouldn't fire for DeadAirCheckDelaySeconds -- five seconds of nothing
  // before the alarm actually makes a sound. Skip straight to the beep.
  SI4735::setSimulatedPresent(false);
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  TEST_ASSERT_FALSE(radio.begin());
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickFast();  // the very first tick, no delay at all

  TEST_ASSERT_TRUE(sound.active());
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmSound::Tone::ClassicBeep),
                     static_cast<int>(sound.currentTone()));

  clock.dismiss();
  wake.tickFast();
  TEST_ASSERT_FALSE(sound.active());
  TEST_ASSERT_TRUE(radio.muted());  // nothing to unmute back onto
  SI4735::resetSimulatedPresent();
}

void test_snoozing_a_radio_wake_does_not_degrade_the_next_rings_target() {
  // Regression: beginWake() used to compute the ramp target from
  // radio.volume() -- the *live* value, which right after a snooze is
  // whatever quiet transient step the ramp had reached, not the user's
  // real saved volume. Repeatedly snoozing a radio alarm used to ratchet
  // the target down toward silence; it should always ramp back toward the
  // real saved volume (persistedVolume()) instead.
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);  // beginWake() at millis()==0

  uint32_t rampMs = (uint32_t)AlarmConfig::WakeRampSeconds * 1000UL;
  native_fake_millis_value() = rampMs / 2;  // partway through the ramp
  wake.tickSlow(ringTime);
  uint8_t midRampVolume = radio.volume();
  TEST_ASSERT_TRUE(midRampVolume > AlarmConfig::WakeRampStartVolume);
  TEST_ASSERT_TRUE(midRampVolume < 30);

  clock.snooze(ringTime);
  wake.tickSlow(ringTime);  // endWake(Snoozed): muted, and the live volume put back
  TEST_ASSERT_TRUE(radio.muted());
  // Regression: the interrupted ramp step used to be left as the live
  // volume, so turning the radio on during the snooze played at that quiet
  // step -- and one Vol- press then saved it as the real volume.
  TEST_ASSERT_EQUAL(30, radio.volume());

  DateTime dueTime = ringTime + TimeSpan(0, 0, 9, 0);
  runClock(clock, ringTime, dueTime);
  native_fake_millis_value() = rampMs / 2 + 9UL * 60 * 1000;
  wake.tickSlow(dueTime);  // re-ring -> beginWake() recomputes the ramp target

  // Let the new ramp finish and confirm it lands back on the real saved
  // volume, not something degraded from the interrupted mid-ramp value.
  native_fake_millis_value() += rampMs;
  wake.tickSlow(dueTime);
  TEST_ASSERT_EQUAL(30, radio.volume());
}

void test_beginning_a_radio_wake_cancels_a_pending_sleep_timer() {
  // Regression: a sleep timer set before an alarm rings used to keep
  // running through the ring -- RadioTuner::update() doesn't know an alarm
  // is active, so if the timer's deadline landed mid-ring, it would
  // silently mute a wake in progress.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setMuted(false);
  radio.setSleepTimer(5);
  TEST_ASSERT_TRUE(radio.sleepTimerActive());

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));  // beginWake() should cancel the sleep timer

  TEST_ASSERT_FALSE(radio.sleepTimerActive());
}

void test_dismissing_after_dead_air_fallback_leaves_the_radio_muted() {
  // Regression: endWake(Idle) used to unconditionally restore volume and
  // unmute a radio-source wake, even when the dead-air fallback had
  // already muted it and switched to the beep tone -- dismissing then
  // unmuted the radio right back onto whatever silence/static triggered
  // the fallback in the first place.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  SI4735::setSimulatedRssi(2);  // below RadioConfig::SeekRssiThreshold

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  tickThroughDeadAirCheck(wake);
  TEST_ASSERT_TRUE(radio.muted());  // dead-air fallback triggered

  clock.dismiss();
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 9));

  TEST_ASSERT_TRUE(radio.muted());  // must stay muted, not unmute back onto static
}

void test_radio_wake_falls_back_to_tone_on_dead_air() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  SI4735::setSimulatedRssi(2);  // below RadioConfig::SeekRssiThreshold

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  tickThroughDeadAirCheck(wake);

  TEST_ASSERT_TRUE(radio.muted());
  TEST_ASSERT_TRUE(sound.active());
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmSound::Tone::ClassicBeep),
                     static_cast<int>(sound.currentTone()));
}

void test_radio_wake_falls_back_on_static_that_reads_as_a_strong_signal() {
  // Regression: the check used to look at RSSI alone, against a threshold
  // (5) far below what an empty FM channel reads on this board -- static
  // never tripped it. It now uses the same RSSI *and* SNR test as seek.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  SI4735::setSimulatedRssi(30);  // plenty of RF energy...
  SI4735::setSimulatedSnr(0);    // ...none of it a station

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  tickThroughDeadAirCheck(wake);

  TEST_ASSERT_TRUE(radio.muted());
  TEST_ASSERT_TRUE(sound.active());
}

void test_one_bad_signal_reading_does_not_abandon_the_station() {
  // A single reading can catch a fade or a quiet passage. It takes
  // DeadAirSamples in a row; any good one settles it.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  SI4735::setSimulatedRssi(2);
  native_fake_millis_value() += AlarmConfig::DeadAirCheckDelaySeconds * 1000UL;
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 5));  // first reading: bad
  TEST_ASSERT_FALSE(sound.active());

  SI4735::resetSimulatedRssi();
  native_fake_millis_value() += 1000;
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 6));  // second: fine -- settled

  SI4735::setSimulatedRssi(2);  // a later fade is not this check's business
  for (uint8_t i = 0; i < 5; i++) {
    native_fake_millis_value() += 1000;
    wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 7 + i));
  }

  TEST_ASSERT_FALSE(radio.muted());
  TEST_ASSERT_FALSE(sound.active());
}

void test_radio_wake_does_not_fall_back_with_good_signal() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  // The default simulated signal is well above both thresholds.

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  tickThroughDeadAirCheck(wake);

  TEST_ASSERT_FALSE(radio.muted());
  TEST_ASSERT_FALSE(sound.active());
}

void test_beep_wake_mutes_radio_and_starts_tone_immediately() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::ClassicBeep;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  TEST_ASSERT_TRUE(radio.muted());
  TEST_ASSERT_TRUE(sound.active());
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmSound::Tone::ClassicBeep),
                     static_cast<int>(sound.currentTone()));
}

void test_chime_wake_selects_the_chime_tone() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Chime;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  TEST_ASSERT_EQUAL(static_cast<int>(AlarmSound::Tone::Chime),
                     static_cast<int>(sound.currentTone()));
}

void test_dismissing_a_radio_wake_restores_volume_and_unmutes() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));  // ramp starts, volume drops to 4

  clock.dismiss();
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 1));  // detects ring ended -> endWake()

  TEST_ASSERT_EQUAL(30, radio.volume());
  TEST_ASSERT_FALSE(radio.muted());
}

void test_dismissing_a_tone_wake_stops_the_tone_but_leaves_radio_muted() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::ClassicBeep;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  TEST_ASSERT_TRUE(sound.active());

  clock.dismiss();
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 1));

  TEST_ASSERT_FALSE(sound.active());
  TEST_ASSERT_TRUE(radio.muted());  // deliberately left as-is, not this controller's job
}

void test_dismissing_a_tone_wake_stops_immediately_via_tick_fast() {
  // Regression: beginWake()/endWake() detection used to live only in
  // tickSlow(), which main.cpp only calls once a second -- a beep/chime
  // dismissed via a fast-path action (the menu's Home shortcut, the
  // dashboard's /api/alarm/dismiss) would keep sounding for up to that long
  // after AlarmClock's state had already gone back to Idle. tickFast()
  // (called every loop iteration, unthrottled) must notice and silence it
  // immediately, without waiting for the next tickSlow().
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::ClassicBeep;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));
  TEST_ASSERT_TRUE(sound.active());

  clock.dismiss();
  wake.tickFast();  // no tickSlow() call at all -- must still stop the tone

  TEST_ASSERT_FALSE(sound.active());
}

void test_snoozing_ends_wake_and_re_ring_restarts_the_ramp() {
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);
  TEST_ASSERT_EQUAL(AlarmConfig::WakeRampStartVolume, radio.volume());

  clock.snooze(ringTime);
  wake.tickSlow(ringTime);  // detects ring ended -> endWake() mutes rather than blaring at full volume
  TEST_ASSERT_TRUE(radio.muted());

  DateTime dueTime = ringTime + TimeSpan(0, 0, 9, 0);
  runClock(clock, ringTime, dueTime);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Ringing), static_cast<int>(clock.state()));

  wake.tickSlow(dueTime);  // new ring -> beginWake() again, ramp restarts
  TEST_ASSERT_EQUAL(AlarmConfig::WakeRampStartVolume, radio.volume());
  TEST_ASSERT_FALSE(radio.muted());
}

void test_snooze_press_mutes_the_radio_immediately_via_tick_fast() {
  // Regression: pressing snooze must silence the radio right away rather
  // than waiting up to a second for the next tickSlow() -- same reasoning
  // as the tone-wake equivalent above.
  AlarmClock clock;
  clock.begin();
  clock.setSnoozeMinutes(9);
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);
  TEST_ASSERT_FALSE(radio.muted());

  clock.snooze(ringTime);
  wake.tickFast();  // no tickSlow() call at all -- must still mute immediately

  TEST_ASSERT_TRUE(radio.muted());
}

void test_an_unanswered_radio_alarm_goes_quiet_at_the_timeout() {
  // Regression: the AutoDismissMinutes timeout ended a radio wake exactly
  // like a real dismiss -- restore the volume, unmute -- so an alarm going
  // off in an empty house "timed out" into the radio playing at full
  // volume indefinitely.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);
  TEST_ASSERT_FALSE(radio.muted());

  DateTime timeout = ringTime + TimeSpan(0, 0, AlarmConfig::AutoDismissMinutes, 0);
  runClock(clock, ringTime, timeout);
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmState::Idle), static_cast<int>(clock.state()));
  wake.tickSlow(timeout);

  TEST_ASSERT_TRUE(radio.muted());
  TEST_ASSERT_EQUAL(30, radio.volume());  // ready at the real volume for whoever turns it on next
}

void test_dismissing_mid_ramp_uses_the_volume_as_it_is_now() {
  // Regression: endWake() restored the target captured when the ring began,
  // undoing a volume change made from the dashboard during the ring.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm a;
  a.hour = 7;
  a.minute = 0;
  a.enabled = true;
  a.daysMask = 0b1111111;
  a.wakeSource = WakeSource::Radio;

  ring(clock, a);
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 0));

  radio.setVolume(20);  // the dashboard slider, mid-ring
  clock.dismiss();
  wake.tickSlow(DateTime(2026, 8, 25, 7, 0, 2));

  TEST_ASSERT_EQUAL(20, radio.volume());
  TEST_ASSERT_FALSE(radio.muted());
}

void test_a_tone_alarm_takes_over_from_a_radio_alarm_still_ringing() {
  // AlarmClock lets a second alarm pre-empt the first without ever leaving
  // Ringing, so there is no Idle in between for this controller to see --
  // it has to notice the new ring by its serial and start over.
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm first;
  first.hour = 7;
  first.minute = 0;
  first.enabled = true;
  first.daysMask = 0b1111111;
  first.wakeSource = WakeSource::Radio;
  Alarm backup = first;
  backup.minute = 1;
  backup.wakeSource = WakeSource::Chime;
  clock.setAlarm(1, backup);

  ring(clock, first);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);
  TEST_ASSERT_EQUAL(AlarmConfig::WakeRampStartVolume, radio.volume());

  DateTime backupTime(2026, 8, 25, 7, 1, 0);
  runClock(clock, ringTime, backupTime);
  TEST_ASSERT_EQUAL(1, clock.ringingAlarmIndex());
  native_fake_millis_value() = 60000;
  wake.tickFast();

  TEST_ASSERT_TRUE(sound.active());
  TEST_ASSERT_EQUAL(static_cast<int>(AlarmSound::Tone::Chime),
                     static_cast<int>(sound.currentTone()));
  TEST_ASSERT_TRUE(radio.muted());
  TEST_ASSERT_EQUAL(30, radio.volume());  // the abandoned ramp's quiet step is not left behind

  clock.dismiss();
  wake.tickFast();
  TEST_ASSERT_FALSE(sound.active());
}

void test_a_radio_alarm_takes_over_from_a_tone_alarm_still_ringing() {
  AlarmClock clock;
  clock.begin();
  RegionStore region;
  region.begin();
  RadioTuner radio(region);
  radio.begin();
  AlarmSound sound;
  sound.begin();
  WakeController wake(clock, radio, sound);

  radio.setVolume(30);

  Alarm first;
  first.hour = 7;
  first.minute = 0;
  first.enabled = true;
  first.daysMask = 0b1111111;
  first.wakeSource = WakeSource::ClassicBeep;
  Alarm backup = first;
  backup.minute = 1;
  backup.wakeSource = WakeSource::Radio;
  clock.setAlarm(1, backup);

  ring(clock, first);
  DateTime ringTime(2026, 8, 25, 7, 0, 0);
  wake.tickSlow(ringTime);
  TEST_ASSERT_TRUE(sound.active());

  DateTime backupTime(2026, 8, 25, 7, 1, 0);
  runClock(clock, ringTime, backupTime);
  native_fake_millis_value() = 60000;
  wake.tickSlow(backupTime);

  TEST_ASSERT_FALSE(sound.active());  // the beep stops...
  TEST_ASSERT_FALSE(radio.muted());   // ...and the radio ramp starts
  TEST_ASSERT_EQUAL(AlarmConfig::WakeRampStartVolume, radio.volume());
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_radio_wake_ramps_from_start_volume_to_target);
  RUN_TEST(test_manual_volume_change_during_ramp_overrides_it);
  RUN_TEST(test_volume_down_during_ramp_also_overrides_it);
  RUN_TEST(test_radio_wake_with_no_tuner_module_falls_back_to_tone_immediately);
  RUN_TEST(test_snoozing_a_radio_wake_does_not_degrade_the_next_rings_target);
  RUN_TEST(test_beginning_a_radio_wake_cancels_a_pending_sleep_timer);
  RUN_TEST(test_dismissing_after_dead_air_fallback_leaves_the_radio_muted);
  RUN_TEST(test_radio_wake_falls_back_to_tone_on_dead_air);
  RUN_TEST(test_radio_wake_falls_back_on_static_that_reads_as_a_strong_signal);
  RUN_TEST(test_one_bad_signal_reading_does_not_abandon_the_station);
  RUN_TEST(test_radio_wake_does_not_fall_back_with_good_signal);
  RUN_TEST(test_beep_wake_mutes_radio_and_starts_tone_immediately);
  RUN_TEST(test_chime_wake_selects_the_chime_tone);
  RUN_TEST(test_dismissing_a_radio_wake_restores_volume_and_unmutes);
  RUN_TEST(test_dismissing_a_tone_wake_stops_the_tone_but_leaves_radio_muted);
  RUN_TEST(test_dismissing_a_tone_wake_stops_immediately_via_tick_fast);
  RUN_TEST(test_snoozing_ends_wake_and_re_ring_restarts_the_ramp);
  RUN_TEST(test_snooze_press_mutes_the_radio_immediately_via_tick_fast);
  RUN_TEST(test_an_unanswered_radio_alarm_goes_quiet_at_the_timeout);
  RUN_TEST(test_dismissing_mid_ramp_uses_the_volume_as_it_is_now);
  RUN_TEST(test_a_tone_alarm_takes_over_from_a_radio_alarm_still_ringing);
  RUN_TEST(test_a_radio_alarm_takes_over_from_a_tone_alarm_still_ringing);
  return UNITY_END();
}
