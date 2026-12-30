# Enclosure

A parametric OpenSCAD draft, 130 × 75 × 59 mm. It has not been printed yet; treat it as a fit check.

![Enclosure preview](preview.png)

| Face | What is there |
| --- | --- |
| Front | 7-segment display window |
| Top | Feather TFT window, caps for D0/D1/D2, reset pinhole, snooze and volume buttons, light-sensor hole |
| Left | USB-C |
| Back (lid) | Speaker grille, radio module, slide switch, antenna exit, buzzer port |
| Floor | Battery bay, amp, RTC |

## Printing

| Part | Orientation | Purpose |
| --- | --- | --- |
| `test_front` | Front face down | Checks the 7-segment window and screw holes |
| `test_feather` | As exported | Checks the TFT window, button holes, USB-C cutout and Feather screw holes |
| `body` | Front face down | Main shell; no supports needed |
| `lid` | Outer face down | Back panel |
| `buttons` | Flanges down | Strip of three caps between the Feather's buttons and the top wall |

Print the two test pieces first. Ready-made files are in [stl/](stl/); to regenerate one:

```powershell
& "C:\Program Files\OpenSCAD\openscad.com" -o stl/body.stl --export-format binstl -D 'part=\"body\"' alarm_clock_enclosure.scad
```

## Fasteners

| Screw | Qty | Where |
| --- | --- | --- |
| M2 × 6 self-tapping | 12 | 7-segment display, Feather, light sensor |
| M2.5 × 5 self-tapping | 4 | Amp, RTC |
| M3 × 10 self-tapping | 4 | Lid |
| M3 with nut | 4 | Speaker, through the lid; length to suit |

## Measure before printing the body

These are guesses, set at the top of `alarm_clock_enclosure.scad`. Everything else comes from Adafruit's board files or product pages.

| Parameter | Current value | What to measure |
| --- | --- | --- |
| `seg_block` | 121.0 × 40.8 | Width and height of the 7-segment LED block |
| `seg_block_t` | 9.5 | Height of the LED block above its PCB |
| `bat` | 62 × 37 × 8 | Battery |
| `radio` | 22 × 30 | Radio module board |
| `snooze_d` | 12.2 | Snooze button mounting hole |
| `vol_d` | 7.2 | Volume button mounting holes |
| `sw_slot` | 8 × 4 | Slide-switch lever opening |

## Open points

- The snooze button is on top; the front has no room beside the display at this size.
- No mount yet for the buzzer or the mute transistor, and the slide switch has no screw holes.
- With USB-C on the left, the TFT text should read upright from the front. Confirm on the bench before printing.
