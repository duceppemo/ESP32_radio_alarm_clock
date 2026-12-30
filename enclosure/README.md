# Enclosure

A parametric OpenSCAD draft, 173 × 75 × 77 mm, loosely after the concept render: speaker and clock display on the front, a wide snooze bar on top. The speaker stands on end, which keeps the case narrow. It has not been printed yet; treat it as a fit check.

![Enclosure preview](preview.png)

| Face | What is there |
| --- | --- |
| Front | Speaker grille, 7-segment display behind a tinted pane |
| Top | Feather TFT behind a tinted pane, caps for D0/D1/D2, reset pinhole, snooze bar, volume keys, light-sensor hole |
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

Print the two test pieces first. The body needs a bed at least 175 mm wide. Ready-made files are in [stl/](stl/); to regenerate one:

```powershell
& "C:\Program Files\OpenSCAD\openscad.com" -o stl/body.stl --export-format binstl -D 'part=\"body\"' alarm_clock_enclosure.scad
```

## Parts to add

Two tinted panes, four tactile switches, screws and feet. Quantities, sizes and DigiKey links are in the [enclosure section of the bill of materials](../docs/hardware.md#enclosure).

The panes sit behind their openings and are held by the display they cover. No glue is needed.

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
- The speaker is on the left of the front, the mirror image of the render. It reaches the top wall, and the Feather is the only top-wall part that fits behind it.
- Screws into the top wall and the floor are driven from the back opening, with 72 mm of headroom. Use a stubby or right-angle driver.
- The snooze opening prints as a 64 mm bridge.
- No mount yet for the buzzer or the mute transistor, and the slide switch has no screw holes.
- Cable lengths inside the case are unchecked.
- With USB-C on the left, the TFT text should read upright from the front. Confirm on the bench before printing.
