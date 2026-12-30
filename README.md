# ESP32 Radio Alarm Clock

*An FM radio alarm clock on an ESP32-S3: wakes you with a real radio and a gradual volume ramp, is set up from a phone through a local web dashboard, and updates over WiFi. No app, no cloud.*

[![CI](https://github.com/duceppemo/ESP32_radio_alarm_clock/actions/workflows/ci.yml/badge.svg)](https://github.com/duceppemo/ESP32_radio_alarm_clock/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/duceppemo/ESP32_radio_alarm_clock?label=release)](https://github.com/duceppemo/ESP32_radio_alarm_clock/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/built%20with-PlatformIO-f5822a?logo=platformio&logoColor=white)](https://platformio.org/)
[![Board: ESP32-S3 Reverse TFT Feather](https://img.shields.io/badge/board-ESP32--S3%20Reverse%20TFT%20Feather-e7352c?logo=espressif&logoColor=white)](https://www.adafruit.com/product/5691)
[![Framework: Arduino](https://img.shields.io/badge/framework-Arduino-00878f?logo=arduino&logoColor=white)](https://docs.espressif.com/projects/arduino-esp32/)
[![Status](https://img.shields.io/badge/status-hardware%20bring--up%20in%20progress-yellow)](docs/firmware.md#status--known-gaps)
[![Contributions welcome](https://img.shields.io/badge/contributions-welcome-brightgreen)](CONTRIBUTING.md)

<p align="center">
  <img src="docs/images/hero.png" alt="Illustration of the alarm clock in its enclosure, showing 07:15" width="760">
</p>
<p align="center"><sub><i>Illustration drawn from the enclosure model's dimensions. The real build is a bare board on a bench, not yet in an enclosure.</i></sub></p>

## Features

- **Radio wake-up** — FM tuner with a 30 s volume ramp; switches to a buzzer tone if the station is dead air.
- **Three alarms** — each with its own days of the week and wake source (radio, beep or chime).
- **Web dashboard** — alarms, snooze length, 6 presets, volume, region, timezone, WiFi, settings export/import and OTA firmware updates. Password-protected after first-time setup.
- **On-device menu** — the Feather's colour TFT and three buttons cover alarms, radio, date/time and timezone without a phone.
- **Timekeeping** — DS3231 RTC, corrected by NTP when on WiFi; selectable timezone with DST.
- **FM regions** — Americas, Europe/Rest of World, Japan.
- **Auto-dimming** — a light sensor dims both displays in a dark room.
- **Battery gauge** — the Feather's onboard MAX17048.

## Hardware

An Adafruit ESP32-S3 Reverse TFT Feather with a DS3231 clock, a VEML7700 light sensor, a 1.2" red 7-segment display, an SI4730 FM radio module, a small class-D amp and a 3 W speaker. About $91 of priced parts, plus the radio module.

The full bill of materials, with DigiKey links and prices, is in [docs/hardware.md](docs/hardware.md). It has a separate section for the [enclosure's parts](docs/hardware.md#enclosure).

## Wiring

![Wiring diagram](docs/wiring-diagram.svg)

| Feather pin | Connects to |
| --- | --- |
| STEMMA QT (I2C) | RTC, light sensor, 7-segment display and radio module, daisy-chained |
| A0 | Radio module reset |
| A1 | Snooze button, to GND |
| A2 / A3 | Volume up / down buttons, to GND |
| A4 | Mute transistor (high = muted) |
| A5 | Piezo buzzer |
| BAT | Battery positive, through the slide switch |

- The mute transistor's type and resistor values are not documented yet, and neither is the pin that powers the amp.
- Audio is analog: radio module → amp → speaker, with the speaker leads soldered to the amp. The buzzer is a separate sound source.
- Only the battery's positive lead goes through the switch; ground goes straight to the Feather. Check the battery connector's polarity against the Feather before plugging it in.
- The CR1220 sits in the RTC breakout's holder. Without it the clock loses the time whenever power is removed.
- Keep the antenna wire away from the speaker and the power wiring.

## Getting started

1. **Flash.** Either download `esp32-alarm-clock-vX.Y.Z-full-flash.bin` from [Releases](https://github.com/duceppemo/ESP32_radio_alarm_clock/releases) and write it at offset `0x0` (hold D0 and tap Reset first to enter the bootloader):

   ```powershell
   esptool.py --chip esp32s3 write_flash 0x0 esp32-alarm-clock-vX.Y.Z-full-flash.bin
   ```

   or install [PlatformIO Core](https://platformio.org/install/cli) and build from source with `pio run -t upload`. See [docs/firmware.md](docs/firmware.md).
2. **Join the setup network.** The clock starts an open WiFi access point, `AlarmClock-Setup`. The TFT's WiFi screen shows its address (normally `192.168.4.1`) and the dashboard login; write the password down.
3. **Enter your WiFi credentials** on the dashboard. The clock reboots onto your network and is then at `http://alarmclock.local`, where the login is required.
4. **Set the timezone and region.** They default to UTC and Americas.

## Controls

- **Snooze button** — snoozes a ringing alarm (9 min by default, 1–60 from the dashboard). When no alarm is active and the radio is on, it starts or cancels a 30 min sleep timer.
- **Volume buttons** — up and down; hold to repeat.
- **Menu buttons (D0/D1/D2 on the Feather)** — D0 selects, or goes back when held for 1 s; D1 and D2 move up and down. While an alarm rings, tapping D0 snoozes and holding it dismisses.
- **Slide switch** — disconnects the battery. USB power bypasses it.

The illustrated [user manual](docs/user-manual.md) ([PDF](docs/user-manual.pdf)) covers setup, alarms, the radio and the dashboard.

## Status

Everything on the wiring table is wired and working on real hardware. Open items are listed in [docs/firmware.md](docs/firmware.md#status--known-gaps).

## Enclosure

A 3D-printable OpenSCAD draft is in [enclosure/](enclosure/): speaker and tinted display window on the front, a wide snooze bar on top. It has not been printed yet. The [assembly manual](docs/assembly-manual.md) ([PDF](docs/assembly-manual.pdf)) covers wiring the electronics and fitting them into the case.

<p align="center">
  <img src="enclosure/preview.png" alt="Render of the enclosure model" width="640">
</p>

## Contributing

Issues and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) and the [code of conduct](CODE_OF_CONDUCT.md). Report security problems privately, as described in [SECURITY.md](SECURITY.md).

## License

[MIT](LICENSE) © Marc-Olivier Duceppe
