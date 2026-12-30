# Assembly manual

How to build the clock. Part 1 wires and tests the electronics on a bench. Part 2 fits them into the 3D-printed enclosure. To use the finished clock, see the [user manual](user-manual.md).

> **Status.** The electronics in Part 1 have been built and work. The enclosure in Part 2 is a draft that has not been printed yet: its steps come from the CAD model and have not been tried with real parts. Print the two test pieces before the body.

- [Part 1: Electronics](#part-1-electronics)
- [Part 2: Enclosure](#part-2-enclosure)
- [Final check](#final-check)

## Part 1: Electronics

### What you need

- The parts in the [hardware table](../README.md#hardware).
- Soldering iron and solder, thin stranded hook-up wire, heat-shrink tubing, side cutters.
- A multimeter.
- A computer and a USB-C data cable.

Build it loose on the bench first, with wires about 15 cm long. Everything is easier to test before it goes in a case.

### The whole circuit

![Wiring diagram](wiring-diagram.svg)

| Feather pin | Connects to |
| --- | --- |
| STEMMA QT (I2C) | RTC, light sensor, 7-segment display and radio module, in a chain |
| A0 | Radio module reset |
| A1 | Snooze button, to GND |
| A2 / A3 | Volume up / down buttons, to GND |
| A4 | Mute transistor (high = muted) |
| A5 | Piezo buzzer |
| BAT | Battery positive, through the slide switch |

### Step 1: Flash the Feather

Flash the firmware before wiring anything, as described in [Getting started](../README.md#getting-started). The Feather then shows a start-up screen for about 8 seconds with one line per part: **RTC**, **Light**, **7-seg**, **Battery** and **Radio**, each marked `OK` in green or `FAIL` in red. With nothing connected, most lines say `FAIL`. That is expected.

Use this screen as your test. After each step below, unplug USB, add the part, plug USB back in and check that its line turns to `OK`.

### Step 2: The plug-in chain

These parts need no soldering. Each has two identical STEMMA QT sockets; either one will do.

1. Put the CR1220 coin cell in the RTC's holder, + side up.
2. Feather → RTC, with a STEMMA QT cable. Check: **RTC** is `OK`.
3. RTC → light sensor. Check: **Light** is `OK`.
4. Light sensor → 7-segment display. Check: **7-seg** is `OK`, and the display shows the time once the start-up screen clears.

The order of the parts along the chain does not matter.

### Step 3: The radio module

1. Plug the STEMMA QT-to-header cable into the free socket on the 7-segment display. Solder its four wires to the radio module: red to 3.3 V supply, black to GND, blue to SDA, yellow to SCL. Check the pad names printed on your module; they differ between versions.
2. Solder a wire from the Feather's **A0** to the radio module's reset pad.
3. Solder the antenna wire, about 75 cm, to the module's **ANT** pad.

Check: **Radio** is `OK`.

### Step 4: Audio

1. Solder the speaker's two leads to the amp's speaker output.
2. Connect the radio module's audio output and ground to the amp's audio input and ground.
3. Give the amp power and ground.
4. Fit the mute transistor between the audio line and ground, switched by the Feather's **A4**. When A4 is high the audio line is shorted to ground and the speaker is silent.

Check: open **Radio** on the Feather's screen, tap Select to unmute, and hold Up to seek a station. You should hear it. Tap Select again: it should go fully silent.

> **Not documented yet.** The original build's notes do not record the mute transistor's part number and resistor values, nor which Feather pin powers the amp. Until they are added here, work these out for your own parts.

### Step 5: Buttons and buzzer

Each button connects its pin to GND when pressed. No resistors are needed.

1. Snooze button between **A1** and GND.
2. Volume-up button between **A2** and GND, volume-down between **A3** and GND.
3. Piezo buzzer between **A5** and GND.

For the enclosure, use four 6 × 6 mm tactile switches instead of panel-mount buttons: two for snooze, wired side by side so either one works, and one for each volume direction. Leave them off until Part 2, where they are soldered onto their printed carriers.

Check: the volume buttons change `Vol` on the Radio screen. Set an alarm with **Wake** set to Beep for a minute from now; the buzzer should sound and the snooze button should silence it.

### Step 6: Battery and switch

1. **Check polarity first.** Confirm with the multimeter which battery lead is positive. Battery connectors are not all wired the same way, and a reversed battery can destroy the Feather.
2. Battery negative goes straight to the Feather's ground.
3. Battery positive goes to the middle pin of the slide switch. One outer pin of the switch goes on to the Feather's **BAT**.

You can do this either by cutting the switch into the red lead of the battery's plug-in cable, or by wiring to the **BAT** and **GND** pins.

Check: with USB unplugged, the clock runs with the switch on and stops with it off. With USB plugged in, **Battery** is `OK` on the start-up screen and the Home screen shows a charge percentage.

### Step 7: Set it up

Follow [First-time setup](user-manual.md#first-time-setup) in the user manual to put the clock on WiFi and set the timezone and radio region. Do this now: once the clock is in its case you will not want to open it again.

## Part 2: Enclosure

### What you need

| Item | Qty | Notes |
| --- | --- | --- |
| Printed `body`, `lid` and `small_parts` | 1 each | Files and print settings are in [enclosure/](../enclosure/) |
| Tinted acrylic or polycarbonate sheet, 2 mm | 1 | Two panes: 123 × 41.6 mm and 28.2 × 18.4 mm |
| Tactile switch, 6 × 6 mm, through-hole, about 5 mm tall | 4 | |
| M2 × 6 self-tapping screw | 16 | Display, Feather, light sensor, switch carriers |
| M2.5 × 5 self-tapping screw | 4 | Amp, RTC |
| M3 × 6 self-tapping screw | 4 | Speaker |
| M3 × 10 self-tapping screw | 4 | Lid |
| Stick-on rubber foot, 10 mm | 4 | |
| Double-sided foam tape, a dab of hot glue | | Buzzer, battery, slide switch |

Tools: a small Phillips screwdriver, and a **stubby or right-angle driver** for the screws inside. The case opens at the back and is only 54 mm high inside, so a normal screwdriver cannot stand upright in it.

### Before you start

1. **Print the test pieces.** `test_front` checks the display window; `test_top` checks the screen window, button holes and USB-C cutout. Offer the real parts up to them. If something does not fit, change the value in the [measure table](../enclosure/README.md#measure-before-printing-the-body) and print the test piece again.
2. **Print the rest.** Body front face down, lid outer face down, no supports.
3. **Cut the two panes.** Score-and-snap or saw the sheet, then smooth the edges. Leave the protective film on until the pane goes in.
4. **Unplug and unsolder.** Unplug the STEMMA QT cables. Unsolder the bench buttons; the tactile switches replace them.

### The parts

![The printed small parts](images/enclosure-small-parts.png)

*The small parts as they print: three menu-button caps (top left), the two volume keys, the snooze bar, and the two switch carriers.*

![Exploded view of the case](images/enclosure-exploded.png)

*How the outside goes together. The panes and the caps go in from the inside; the display and the speaker hold the front together.*

### Where everything goes

![Where each part sits inside the enclosure, on two levels](images/enclosure-layout.svg)

![The case with its top cut away](images/enclosure-inside.png)

*The model with the top wall removed, seen from the front. Red: 7-segment display. Dark blue: speaker. Black: Feather. Light grey bars with orange blocks: switch carriers and switches. Purple: light sensor. Green: amp. Mid grey: battery. Teal: radio module, on the lid.*

Parts on the upper level hide the screws of the parts below them. Work in the order given.

### Step 1: Display

1. Lay the body front face down.
2. Peel the film from the large pane and lay it against the inside of the front wall, between the two stops.
3. Lay the 7-segment display on the pane, LED face down, and fix it with four M2 screws. The display holds the pane in place.

### Step 2: Caps and screen pane

1. Turn the body upside down, top wall on the table.
2. Drop the three menu-button caps into the three small holes, narrow end first.
3. Drop the snooze bar and the two volume keys into their openings, lettering first. Seen from the front of the clock, the lettering must read the right way up, with **VOL +** in the front opening and **VOL −** behind it.
4. Peel the film from the small pane and seat it over the screen opening, between its locating nubs.

### Step 3: Feather

1. Solder the Feather's wires now, while it is out of the case: A0, A1, A2, A3, A4, A5, BAT and GND. Leave each about 15 cm long. Plug in its STEMMA QT cable.
2. Lower the Feather in, screen facing down onto the pane, USB-C socket into the cutout in the left wall.
3. Fix it with four M2 screws.
4. Press each menu cap from outside. Each should click its button and spring back.

### Step 4: Switch carriers

1. Push two tactile switches into the long carrier and two into the short one, legs through the holes.
2. On the leg side, solder the wires. On the long carrier, join the two switches side by side, so that the pair needs just two wires: one to **A1**, one to GND. On the short carrier, the front switch goes to **A2** (volume up), the rear one to **A3** (volume down), and both share a wire to GND.
3. Screw the long carrier over the snooze bar and the short one over the volume keys, switches facing the caps, with two M2 screws each.
4. Press each cap from outside. It should click and return. The snooze bar should click wherever you press it.

### Step 5: Light sensor

Fix the light sensor under its hole in the top wall with four M2 screws, the sensor chip facing the hole. Plug in its STEMMA QT cables.

### Step 6: Speaker

Turn the body front face down again. Lay the speaker behind the grille, cone towards the holes, and fix it with four M3 × 6 screws. Do not use longer screws: they would come through the front.

### Step 7: Floor

Stand the body on its floor, back opening towards you.

1. Fix the RTC with two M2.5 screws, coin cell already fitted.
2. Fix the amp with two M2.5 screws.
3. Lay the battery between the two rails. Add a strip of foam tape under it if it can slide.
4. Push the slide switch's lever through the slot in the left wall from inside and fix the switch with hot glue. Check that it still slides.

### Step 8: Lid

1. Slide the radio module into the guides on the inside of the lid.
2. Feed the antenna wire out through the hole in the lid. Tie a loose knot in it on the inside so that a pull on the wire does not reach the solder joint.
3. Stick the buzzer behind the small group of holes in the lid with foam tape.
4. Sleeve the mute transistor in heat-shrink and let it hang in the wiring.

### Step 9: Connect and close

1. Reconnect everything as in Part 1, shortening wires where they are in the way. If a STEMMA QT cable does not reach, change the order of the chain or use a longer cable.
2. Keep the antenna wire and the audio wires away from the battery leads and the speaker.
3. Plug in USB with the lid still off, and run the [final check](#final-check).
4. Close the lid with four M3 × 10 screws. Do not trap a wire under it.
5. Stick the four rubber feet into the recesses underneath.

## Final check

| Check | Expected |
| --- | --- |
| Start-up screen | RTC, Light, 7-seg, Battery and Radio all `OK` |
| Front display | Shows the time through the tinted pane; colon blinks |
| Screen | Upright when read from the front of the clock |
| Three menu caps | Up and Down move the highlight; Select opens a screen |
| Snooze bar | Clicks at both ends |
| Volume keys | The front key raises `Vol` on the Radio screen, the rear key lowers it |
| Radio | Plays through the speaker; goes silent when muted |
| Cover the light sensor with a finger | Both displays dim within a few seconds |
| Battery switch, USB unplugged | Clock runs with it on, stops with it off |
| Test alarm, one minute ahead | Rings, and the snooze bar silences it |
