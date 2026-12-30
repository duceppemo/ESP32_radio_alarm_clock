#pragma once

#include <Arduino.h>

// Bump manually on every release-worthy change. Shown on the TFT boot screen
// (main.cpp) so a given unit's running build is identifiable at a glance
// without a serial connection. The release workflow refuses to publish a
// tag that doesn't match this.
constexpr const char *FirmwareVersion = "0.2.1";

// ---------------------------------------------------------------------------
// Pin assignments off the shared I2C bus (see the README's wiring table).
// All confirmed on real hardware: RadioReset, SnoozeButton, VolumeUp,
// VolumeDown, AmpMute and Buzzer are wired and working as assigned below.
//
// Two independent, non-overlapping audio paths:
//   - FM playback: SI4730 (analog audio out) -> amp -> speaker. Pure
//     analog, wired straight to each other -- the ESP32 is never in this
//     signal path, only on I2C to send tune/volume commands to the SI4730.
//   - Alarm tones (AlarmSound): ESP32 -> piezo buzzer on Pins::Buzzer via
//     Arduino's tone()/noTone(), unrelated to the amp/speaker entirely.
// ---------------------------------------------------------------------------
namespace Pins {
constexpr uint8_t RadioReset = A0;
constexpr uint8_t SnoozeButton = A1;
constexpr uint8_t VolumeUp = A2;
constexpr uint8_t VolumeDown = A3;
// Gate transistor shunting the SI4730->amp audio line to ground when high --
// the amp board has no shutdown pin of its own, and even the SI4730's real
// hardware mute (RX_HARD_MUTE, see RadioTuner::setMuted()) leaves an audible
// noise floor on the audio line that a sensitive amp picks up as static.
// Driven by RadioTuner whenever muted or at volume 0 -- see
// RadioTuner::updateAmpMutePin().
constexpr uint8_t AmpMute = A4;
constexpr uint8_t Buzzer = A5;  // piezo, driven by AlarmSound via tone()

// Onboard menu buttons (Adafruit ESP32-S3 Reverse TFT Feather pinout) --
// confirmed working on real hardware, including D1/D2's INPUT_PULLDOWN
// requirement (see MenuSystem::begin()).
constexpr uint8_t MenuSelect = 0;  // D0, shares the boot-strap pin
constexpr uint8_t MenuUp = 1;      // D1
constexpr uint8_t MenuDown = 2;    // D2
}  // namespace Pins

namespace AlarmConfig {
constexpr uint8_t MaxAlarms = 3;
constexpr uint8_t DefaultSnoozeMinutes = 9;
constexpr uint8_t MinSnoozeMinutes = 1;
constexpr uint8_t MaxSnoozeMinutes = 60;

// Gradual/"sunrise" wake: volume ramps from WakeRampStartVolume up to
// whatever volume was last set, over WakeRampSeconds. Was 90s -- live
// testing found that dragged on too long at the quiet starting volume
// before becoming clearly audible, so shortened to 15s; that turned out
// too abrupt in turn, so settled on 30s.
constexpr uint16_t WakeRampSeconds = 30;
constexpr uint8_t WakeRampStartVolume = 4;

// If waking via radio, how long to let it ramp before checking for a
// station. "A station" means the same thing it does to a seek -- RSSI and
// SNR both at or above RadioConfig's SeekRssiThreshold/SeekSnrThreshold
// (see RadioTuner::hasUsableSignal()) -- so a station a seek was willing to
// stop on is never then written off as dead air; it used to be judged on
// RSSI alone against a stricter number. It takes DeadAirSamples readings in
// a row, one second apart, all failing that test before AlarmSound takes
// over: a single reading can catch a momentary fade.
constexpr uint16_t DeadAirCheckDelaySeconds = 5;
constexpr uint8_t DeadAirSamples = 3;

// A ring nobody answers (not home, slept through it in another room) stops
// on its own after this long, rather than blaring until someone finds it --
// same as a commercial clock's auto-off. Measured per ring: a snooze that
// re-rings gets a fresh window.
constexpr uint16_t AutoDismissMinutes = 60;

// AlarmClock::update() is called once a second. Two calls further apart
// than this (or going backwards) mean the clock was stepped -- DST, an NTP
// correction, Set Time -- rather than that much time having passed.
constexpr uint8_t MaxTickSeconds = 10;
// How far a step can move the clock and still be treated as a continuation
// of the same day's schedule: minutes skipped by a forward step this size
// or smaller are still checked for alarms (an alarm at 02:30 on the night
// the clocks go forward rings at 03:00 instead of not at all), and minutes
// repeated by a backward step this size or smaller are not checked twice.
// 90 covers a DST hour with margin. A bigger step is someone setting the
// clock, and no alarms are fired or suppressed on its account.
constexpr uint8_t CatchUpMinutes = 90;
}  // namespace AlarmConfig

namespace RadioConfig {
// Default (Americas/Europe -- they share the same FM band) tuning range;
// Japan's is genuinely different (76.0-95.0MHz) and lives in RegionStore's
// own table instead, which RadioTuner reads from rather than these
// constants once a chip is present. Still the fallback used before a
// region is known, and the band RegionStore's Americas/Europe entries
// reference.
constexpr uint16_t FmBandStart = 8750;   // 87.50 MHz, in 10 kHz units
constexpr uint16_t FmBandEnd = 10800;    // 108.00 MHz
// Tuning grid step is per-region now (RegionEntry::fmStep, see
// RegionStore.h/.cpp) -- Americas' real channel spacing is 200kHz, landing
// only on odd tenths of a MHz, unlike the rest of the world's 100kHz grid.
constexpr uint16_t FmDefaultFreq = 9750; // 97.50 MHz -- an odd tenth, already
                                          // valid on Americas' grid

// Minimum RSSI (dBuV) / SNR (dB) RadioTuner's own software seek (see
// seekUp()/seekDown()) requires before stopping on a frequency. Measured on
// real hardware, with the Radio screen's live Sig/SNR readout, across a
// dozen stations subjectively "decent quality": Sig ranged 16-29, SNR
// ranged 3-10. RSSI=5 is already well below that Sig floor (not the
// bottleneck); SNR=3 matches the measured floor exactly. Still worth
// revisiting if reception changes (different antenna, different region's
// stations, weaker basement-type reception).
//
// This used to be the SI4735's own hardware SEEK_START command (with these
// same two values pushed to it via setSeekFmRssiThreshold()/
// setSeekFmSNRThreshold()), but that measures signal quality mid-sweep,
// while racing across candidate frequencies -- confirmed live to skip real,
// comfortably-clearing-threshold stations (23 RSSI / 12 SNR once settled)
// in marginal reception, where a fast in-sweep reading is less reliable
// than a settled one. RadioTuner now steps through the band itself,
// settling briefly at each candidate before reading -- slower (a few
// seconds per seek) but consistent with whatever the Radio screen's Sig/SNR
// line already shows for that frequency.
constexpr uint16_t SeekRssiThreshold = 5;
constexpr uint16_t SeekSnrThreshold = 3;
// How long to let RSSI/SNR settle after tuning to each candidate frequency
// during a software seek, before trusting the reading -- a guess (common
// in community SI4735 seek implementations), not measured against real
// AGC/AFC settle time on this specific board. The library's own
// setFrequency() also blocks for about 30ms, so each candidate really
// costs about twice this.
constexpr uint16_t SeekSettleMs = 30;

// Bounded stand-ins for the PU2CLR SI4735 library's own waitToSend()/
// getRdsStatus() retry timing (300us/poll, matching the library's
// MIN_DELAY_WAIT_SEND_LOOP) -- capped rather than unbounded, since an
// unbounded version of this exact call is what froze the whole device once
// already (see RadioTuner::readRdsStatus()). Guesses at reasonable
// ceilings, not measured against real broadcast timing.
constexpr uint16_t RdsCtsPollDelayUs = 300;
constexpr uint8_t RdsMaxCtsPolls = 50;  // ~15ms worst case
constexpr uint8_t RdsMaxErrRetries = 3;
// Groups drained from the RDS FIFO per pollRdsText() call (bounded, so a
// chip that kept reporting more pending forever couldn't loop this
// unboundedly) -- 25 matches the SI4735 family's own FIFO depth, so one
// poll can always fully catch up even if a whole second's worth (~11
// groups) arrived since the last one.
constexpr uint8_t RdsMaxGroupsPerPoll = 25;

constexpr uint8_t DefaultVolume = 30;    // SI4735 volume range is 0-63
constexpr uint8_t MaxPresets = 6;
constexpr uint16_t MaxSleepTimerMinutes = 120;

// Volume/mute changes are written to NVS this long after the *last* change
// rather than on every one -- the Vol+/Vol- buttons auto-repeat every
// 150ms and the dashboard's slider fires per pixel of drag, so persisting
// eagerly meant dozens of flash writes (each a few ms, under the shared
// state lock) per gesture. See RadioTuner::update().
constexpr uint32_t SettingsFlushDelayMs = 1000;

// The snooze button doubles as a sleep-timer toggle when pressed while no
// alarm is ringing and the radio is on -- see SnoozeController.
constexpr uint16_t DefaultSleepTimerMinutes = 30;

// RDS Clock Time fallback sync (see RadioTuner::updateRdsSync()) --
// currently disabled, so these are unused. As designed it only runs while
// the radio is muted/idle and NTP hasn't synced. Interval/window are
// unverified against real broadcast RDS timing: CT groups aren't
// guaranteed to repeat often, so the window errs generous since this only
// ever runs in the background.
constexpr uint32_t RdsFallbackIntervalMs = 30UL * 60 * 1000;  // 30 min between attempts
constexpr uint32_t RdsFallbackWindowMs = 60UL * 1000;         // listen up to 60s per attempt

// Plausibility bound on a decoded RDS CT year -- the library's own
// getRdsDateTime() already rejects bad hour/minute/day/month, but not an
// implausible year, which a noisy MJD decode could still produce.
constexpr uint16_t MinPlausibleRdsYear = 2024;
constexpr uint16_t MaxPlausibleRdsYear = 2099;  // matches the DS3231's ~2000-2099 range
}  // namespace RadioConfig

namespace NetConfig {
constexpr const char *ApSsid = "AlarmClock-Setup";
constexpr const char *MdnsHostname = "alarmclock";
constexpr uint32_t StaConnectTimeoutMs = 15000;

// NTP keeps the DS3231 accurate. Timezone (including DST rule, where
// applicable) is a user setting -- see TimezoneStore -- not hardcoded here.
//
// How it works (WebDashboard::update()): the ESP32's own system clock is
// kept on UTC by the SNTP client in the background (re-polled hourly by
// lwIP's default), and libc converts it to local time through the POSIX TZ
// rule, DST included. Every NtpCheckIntervalMs the RTC is compared against
// that local time and adjusted only if they differ by at least
// NtpAdjustThresholdSeconds -- so a DST transition is picked up within
// one interval of the moment it happens, with no blocking wait and no
// special-casing of the transition hour. The comparison is skipped unless
// SNTP has actually heard from a server within NtpFreshnessMs: once WiFi
// drops for long enough, the ESP's software clock drifts worse than the
// DS3231 does, and copying it over would make the RTC *less* accurate.
constexpr const char *NtpServer = "pool.ntp.org";
constexpr uint32_t NtpCheckIntervalMs = 10UL * 1000;
constexpr uint32_t NtpFreshnessMs = 2UL * 60 * 60 * 1000;
constexpr int32_t NtpAdjustThresholdSeconds = 2;

// How often update() retries WiFi.reconnect() (non-blocking -- just kicks
// off the association, doesn't wait for it) after the station link drops
// post-boot (e.g. router reboot). connectStation() only ever runs once, at
// begin(), so without this the device would otherwise stay disconnected
// (silently failing every NTP resync) until manually power-cycled.
constexpr uint32_t WifiReconnectIntervalMs = 30UL * 1000;

// How long a dashboard request waits for the shared state lock (see
// StateLock.h) before giving up with a 503. Request handlers run on
// AsyncTCP's task, which sits under the 5s task watchdog -- waiting
// forever there meant that anything holding the lock too long rebooted the
// device the moment a dashboard tab polled.
constexpr uint32_t RouteLockTimeoutMs = 2000;

// While stuck on the setup AP *with* stored credentials -- the boot-time
// join failed, typically because the router was still coming back up after
// the same power cut that rebooted the clock -- update() re-attempts the
// station join this often (non-blocking, alongside the AP) and drops the AP
// once it succeeds. Without this the device stayed in AP mode until
// manually power-cycled.
constexpr uint32_t StaRetryIntervalMs = 60UL * 1000;

// Delay between acknowledging a WiFi-credential change and restarting, so
// the HTTP response actually makes it out first.
constexpr uint32_t RestartDelayMs = 1500;

// Dashboard/OTA login. The username defaults to this constant, but the
// password is never a fixed value baked into every unit -- see
// WebDashboard::loadOrCreateAdminCredentials(), which generates a random
// per-device default on first boot and persists it, changeable later from
// the dashboard's Security section.
constexpr const char *DefaultAdminUsername = "admin";
}  // namespace NetConfig

namespace BatteryConfig {
constexpr uint8_t LowPercentThreshold = 15;
}  // namespace BatteryConfig

namespace DisplayConfig {
// Ambient-light thresholds (VEML7700 lux reading) the auto-dim curve is
// linear between -- at/below Dim, displays sit at their minimum; at/above
// Bright, full brightness. Not yet tuned against the room it'll live in
// (the boot log prints the live lux reading once a second to help with
// that).
constexpr float DimLuxThreshold = 5.0f;
constexpr float BrightLuxThreshold = 200.0f;

// TFT backlight is PWM-driven (0-255); never fully off so the clock stays
// readable in a dark room. 7-segment brightness is the HT16K33's native
// 0-15 range -- 0 is its dimmest setting (still lit, just at minimum duty
// cycle), used here as the floor since the 7-segment's own LEDs are bright
// enough at even the lowest setting to want going as dim as the chip allows
// in a dark room, unlike the TFT backlight above.
constexpr uint8_t MinTftBacklight = 20;
constexpr uint8_t MaxTftBacklight = 255;
constexpr uint8_t MinSevenSegmentBrightness = 0;
constexpr uint8_t MaxSevenSegmentBrightness = 15;
}  // namespace DisplayConfig
