# Firmware

A [PlatformIO](https://platformio.org/) project for the Adafruit ESP32-S3 Reverse TFT Feather (`adafruit_feather_esp32s3_reversetft`), using the Arduino framework on the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform fork.

## Build, flash, test

```powershell
pio run                              # build
pio run -t upload                    # flash
pio run -t upload --upload-port COM5 # flash a specific port
pio run -t upload -t monitor         # flash, then open the serial monitor
pio test -e native                   # unit tests, on the host
```

- On Windows, run `pio` from PowerShell. Git Bash cannot resolve the ESP32 toolchain.
- The unit tests need a host C++ compiler (`winget install BrechtSanders.WinLibs.POSIX.UCRT`, or any gcc/clang).
- `test/native_fakes/` holds minimal stand-ins for the hardware libraries. `Preferences` is one shared in-memory store, so call `Preferences::resetAll()` in `setUp()`.
- To let time pass in a test, tick it with `runClock()` (`test/native_fakes/TestClock.h`). `AlarmClock` reads a jump of more than 10 s between two `update()` calls as the clock being set.
- A button needs two `update()` calls 30 ms apart before a press counts; see `setButton()` in `test_menu_system.cpp`.
- `WebDashboard` and `main.cpp` are not unit-tested; they need the WiFi and web-server stack.

**Libraries** are pinned to exact versions in `platformio.ini`. Bump one deliberately and try the build on the board.

**Releasing:** bump `FirmwareVersion` in `src/Config.h`, then push a matching `vX.Y.Z` tag. The release workflow fails if the two differ or the unit tests fail; otherwise it publishes a full-flash image (write at `0x0`) and an OTA image (upload at `/update`).

## Modules

| File | Responsibility |
| --- | --- |
| `Config.h` | Pin assignments, tunables, `FirmwareVersion` (shown on the boot screen) |
| `main.cpp` | Owns every module, runs the loop, drives the 7-segment display and dimming |
| `AlarmClock` | Three schedules and the idle / ringing / snoozed state machine. An alarm coming due takes over from one still ringing or snoozed; an unanswered ring stops after 60 min; a ring or snooze in progress survives a reboot |
| `WakeController` | Runs a wake: radio volume ramp, dead-air fallback, or a tone |
| `AlarmSound` | Beep and chime patterns on the piezo buzzer |
| `SnoozeController` | The snooze button's two roles (snooze, or radio sleep timer) |
| `RadioTuner` | SI4730 control through the [PU2CLR SI4735](https://github.com/pu2clr/SI4735) driver: tune, software seek, volume, mute, presets, sleep timer, RDS text |
| `RegionStore` | FM band, step and de-emphasis per region; set from the dashboard |
| `TimezoneStore` | Timezone list as POSIX TZ strings |
| `TimeFormatStore` | 12 h / 24 h preference |
| `BatteryMonitor` | MAX17048 voltage and percent; a raw reading above 103 % means no battery is attached |
| `DisplayDimmer` | Maps lux to TFT backlight and 7-segment brightness |
| `MenuSystem`, `DebouncedButton` | TFT screens and the three menu buttons. D0 is active-low, D1 and D2 active-high, all on internal pulls. A level must hold for 30 ms to count |
| `WebDashboard`, `DashboardPage.h` | WiFi, NTP, the JSON API and the dashboard page |
| `StateLock.h` | The one mutex shared by `loop()` and the web handlers, which run on a separate task |

Settings persist in NVS through `Preferences`.

## Web dashboard

On boot the clock joins the stored WiFi network. If there is none, or it does not connect within 15 s, the clock starts the open access point `AlarmClock-Setup` and retries the stored network every 60 s. Once on a network it answers at `alarmclock.local`, runs SNTP in the background and corrects the RTC whenever it is 2 s or more off.

| Endpoint | Method | Purpose |
| --- | --- | --- |
| `/` | GET | The dashboard page |
| `/update` | GET | Firmware upload page (ElegantOTA) |
| `/api/status` | GET | Everything the page polls: mode, IP, time, alarms, snooze length, radio, timezone, battery; during first-time setup also the dashboard login |
| `/api/alarms` | GET / POST | List the alarms; update one with `{index, enabled, hour, minute, wakeSource, days}` (hour is 0–23) |
| `/api/alarms/snooze-minutes` | POST | `{minutes}`, 1–60 |
| `/api/alarm/snooze`, `/api/alarm/dismiss` | POST | Act on a ringing alarm |
| `/api/radio` | GET / POST | Read status; `{action, value}` with `tune`, `seekUp`, `seekDown`, `volume`, `toggleMute`, `recallPreset`, `storePreset`, `sleepTimer`, `setRegion` |
| `/api/timeformat` | POST | `{is24Hour}` |
| `/api/timezone` | GET / POST | List the options; select one with `{index}` |
| `/api/wifi` | POST | `{ssid, password}`, then reboots |
| `/api/security` | GET / POST | Read the username; change `{username, password}` |
| `/api/settings` | GET / POST | Export or import alarms, snooze length, timezone, clock format, region, volume, mute and presets. WiFi credentials and the login are excluded |

**Login:** every route requires the dashboard login. The one exception is first-time setup (on the access point, with no WiFi network stored yet), where only `/update` does. Once a network is stored, the access point that comes back after a failed join asks for the login too. The password is random, generated on first boot and shown on the TFT's WiFi screen and, during first-time setup, on the setup page. Change it in the dashboard's Security section.

**Refusals:** a state-changing request whose `Origin` header names another site gets `403`. A request that cannot get the state lock within 2 s gets `503`; retry it. Out-of-range values get `400`.

## Audio and wake behaviour

- **Radio:** the SI4730's analog output feeds the amp and speaker directly. The ESP32 controls the tuner over I2C, resets it on A0, and drives a transistor on A4 that shunts the audio line to ground while muted or at volume 0.
- **Alarm tones:** a piezo buzzer on A5, independent of the speaker.
- **Radio wake:** volume ramps from 4 up to the saved volume over 30 s. From 5 s in, the signal is checked once a second against the seek thresholds (`RadioConfig::SeekRssiThreshold` and `SeekSnrThreshold`). Three failures in a row mute the radio and start the buzzer instead; one pass ends the check.
- **Ending a wake:** dismissing leaves the radio playing. Snoozing, the dead-air fallback and the 60-minute timeout leave it muted. In every case the volume returns to the saved setting.
- **Volume buttons during the ramp:** Vol+ jumps to the saved volume; Vol- lowers what is playing without saving it.

## Time

- **Clock changes:** a DST step, an NTP correction or Set Time does not shorten or extend a ring or snooze in progress. An alarm inside an hour skipped by a forward step of up to 90 min rings at the step; an alarm does not ring twice when the clock steps back.
- **Timezone:** a zone picked on the TFT is stored and applied when you leave the Timezone screen.
- **RTC faults:** if the DS3231 stops answering or returns an invalid date for 3 reads in a row, the clock falls back to NTP time until it recovers.
- **Watchdog:** `loop()` runs under the task watchdog. A hang resets the chip, and the reset reason is logged at boot.

## Status & known gaps

All hardware in the README's wiring table is wired and working. Still open:

- **Changed in 0.2.1 and not yet run on the board:** the loop watchdog, the RTC fault fallback, the ring/snooze restore after a reboot, the RDS FIFO flush, the dashboard's cross-site check and its login in fallback access-point mode. The unit tests and the firmware build pass.
- **Untuned values:** the seek and dead-air signal thresholds, the buzzer tone patterns and the auto-dim lux thresholds are first guesses.
- **RDS clock-time sync is disabled.** The driver's `getRdsStatus()` retries forever when the chip reports an error, which froze the whole device on real hardware. Do not re-enable `RadioTuner::updateRdsSync()` without a bounded read.
- **RDS station name and RadioText do not decode on this unit.** The read is bounded and safe, but this SI4730-D60 always answers with an error. The driver's author notes RDS is not guaranteed on SI4730-D60 modules; an SI4735 may work unchanged.
- **FM only.** The module can receive AM; the firmware does not use it.
- **Region** can only be changed from the dashboard, not the TFT menu.
- **Wiring diagram** does not show the reset (A0) and mute (A4) lines, and the mute transistor circuit is undocumented.
