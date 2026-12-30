# Enclosure

A parametric OpenSCAD draft, 209 × 75 × 59 mm, shaped after the concept render: clock display and speaker on the front, a wide snooze bar on top. It has not been printed yet; treat it as a fit check.

![Enclosure preview](preview.png)

| Face | What is there |
| --- | --- |
| Front | 7-segment display behind a tinted pane, speaker grille |
| Top | Feather TFT behind a tinted pane, caps for D0/D1/D2, reset pinhole, snooze bar, light-sensor hole, volume keys |
| Left | USB-C, battery switch |
| Back (lid) | Radio module, antenna exit, buzzer port |
| Floor | Battery bay, amp, RTC, four foot recesses |

Step-by-step assembly is in the [assembly manual](../docs/assembly-manual.md).

## Printing

| Part | Orientation | Purpose |
| --- | --- | --- |
| `test_front` | Front face down | Checks the display window, its pane and screw holes |
| `test_top` | As exported | Checks the TFT window, button holes, USB-C cutout and Feather screw holes |
| `body` | Front face down | Main shell; no supports needed |
| `lid` | Outer face down | Back panel |
| `small_parts` | As exported | Snooze bar, two volume keys, three menu-button caps, two switch carriers |

Print the two test pieces first. The body needs a bed at least 210 mm wide. Ready-made files are in [stl/](stl/); to regenerate one:

```powershell
& "C:\Program Files\OpenSCAD\openscad.com" -o stl/body.stl --export-format binstl -D 'part=\"body\"' alarm_clock_enclosure.scad
```

## Parts to add

| Part | Qty | Notes |
| --- | --- | --- |
| Tinted acrylic or polycarbonate sheet, 2 mm | 1 | Cut two panes: 123 × 41.6 mm (front) and 28.2 × 18.4 mm (TFT) |
| Tactile switch, 6 × 6 mm, through-hole, about 5 mm tall | 4 | Two under the snooze bar, wired in parallel; one under each volume key. They replace the three panel-mount buttons |
| Stick-on rubber foot, 10 mm | 4 | |

The panes sit behind their openings and are held by the display they cover. No glue is needed.

## Fasteners

| Screw | Qty | Where |
| --- | --- | --- |
| M2 × 6 self-tapping | 16 | 7-segment display, Feather, light sensor, switch carriers |
| M2.5 × 5 self-tapping | 4 | Amp, RTC |
| M3 × 10 self-tapping | 4 | Lid |
| M3 × 6 self-tapping | 4 | Speaker; no more than 4.5 mm may enter the wall |

## Measure before printing the body

These are guesses, set at the top of `alarm_clock_enclosure.scad`. Everything else comes from Adafruit's board files or product pages.

| Parameter | Current value | What to measure |
| --- | --- | --- |
| `lens_t` | 2.0 | Thickness of the tinted sheet |
| `seg_block` | 121.0 × 40.8 | Width and height of the 7-segment LED block |
| `seg_block_t` | 9.5 | Height of the LED block above its PCB |
| `seg_open` | 118 × 38 | Front opening; must clear the lit digits |
| `tact_h` | 5.0 | Tactile switch, seat to plunger tip |
| `bat` | 62 × 37 × 8 | Battery |
| `radio` | 22 × 30 | Radio module board |
| `sw_slot` | 8 × 4 | Slide-switch lever opening |

## Open points

- The TFT is at the left end of the top, not the centre as in the render, so the Feather's USB-C reaches the left wall without an extension cable.
- Screws into the top wall and the floor are driven from the back opening, with 54 mm of headroom. Use a stubby or right-angle driver.
- The snooze opening prints as a 64 mm bridge.
- No mount yet for the buzzer or the mute transistor, and the slide switch has no screw holes.
- Cable lengths inside the case are unchecked.
- With USB-C on the left, the TFT text should read upright from the front. Confirm on the bench before printing.
