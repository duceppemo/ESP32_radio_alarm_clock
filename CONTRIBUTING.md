# Contributing

Bug reports, fixes and improvements are welcome. This is a hobby project built around one specific set of parts, so the most useful contributions are ones that can be checked without that hardware, or that say clearly what was tried on it.

## Reporting a bug or asking for a feature

Open an [issue](https://github.com/duceppemo/ESP32_radio_alarm_clock/issues/new/choose) and fill in the template. For a bug, the firmware version (shown on the boot screen) and the serial log around the problem save the most time.

Report security problems privately; see [SECURITY.md](SECURITY.md).

## Making a change

1. Fork the repository and create a branch from `master`.
2. Build and test. Setup, commands and the module map are in [docs/firmware.md](docs/firmware.md).

   ```powershell
   pio test -e native   # unit tests, on your computer; no board needed
   pio run              # build the firmware
   ```

3. Open a pull request against `master`. CI runs both commands above.

## What a pull request needs

- **A test for a logic change.** Anything in `AlarmClock`, `WakeController`, `RadioTuner`, `MenuSystem`, `DebouncedButton` and the stores runs natively against the fakes in `test/native_fakes/`. For a bug fix, add a test that fails without the fix.
- **A hardware note.** Say in the pull request whether the change ran on a real board, and what you observed. "Not tested on hardware" is an acceptable answer; a missing answer is not.
- **Comments that explain why.** The code comments record what went wrong on real hardware and why the code is shaped the way it is. Keep them accurate when you change the code they describe.
- **One topic per pull request.** Keep unrelated cleanups separate.

Library versions are pinned in `platformio.ini`. Change one only as its own pull request, and only after running the result on a board.

## Hardware changes

The wiring table in the [README](README.md#wiring) is the reference for the firmware's pin assignments in `src/Config.h`. A change to one needs the matching change to the other.

## Licence

By contributing you agree that your contribution is released under the project's [MIT licence](LICENSE).
