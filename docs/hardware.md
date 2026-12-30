# Hardware

The bill of materials: first the [electronics](#electronics), then the extra parts for the [enclosure](#enclosure). For how they connect, see the [wiring diagram](../README.md#wiring) and the [assembly manual](assembly-manual.md).

**About the prices.** Unit prices are in US dollars for a single piece, as found on 30 December 2026. DigiKey's site could not be read directly, so they come from search results quoting DigiKey; prices marked \* are Adafruit's own list price, which DigiKey normally matches. Follow the link for the current price and stock.

## Electronics

| Qty | Part | Mfr P/N | DigiKey | Unit price | Purpose |
| --- | --- | --- | --- | --- | --- |
| 1 | Adafruit ESP32-S3 Reverse TFT Feather | 5691 | [1528-5691-ND](https://www.digikey.com/en/products/result?keywords=1528-5691-ND) | $24.95 | MCU, TFT, menu buttons, charger, battery gauge |
| 1 | Adafruit STEMMA QT DS3231 Precision RTC | 5188 | [1528-5188-ND](https://www.digikey.com/en/products/result?keywords=1528-5188-ND) | $13.95 | Timekeeping |
| 1 | CR1220 coin cell | Panasonic CR1220 † | [P033-ND](https://www.digikey.com/en/products/result?keywords=P033-ND) | $1.03 | RTC backup |
| 1 | Adafruit STEMMA QT VEML7700 | 4162 | [1528-2891-ND](https://www.digikey.com/en/products/result?keywords=1528-2891-ND) | $4.95 | Ambient light sensor |
| 1 | Adafruit 1.2" 4-digit 7-segment, I2C backpack, red | 1270 | [1528-1876-ND](https://www.digikey.com/en/products/result?keywords=1528-1876-ND) | $17.50 \* | Clock display |
| 1 | SI4730-D60 AM/FM receiver module (PL102BA-S V2.1) | SI4730-D60-GMR | — | — | Tuner (the firmware uses FM only) |
| 1 | FM wire antenna, about 75 cm | Any hook-up wire | — | — | To the radio module's ANT pad |
| 1 | Adafruit STEMMA Audio Amp, mono | 5647 | [1528-5647-ND](https://www.digikey.com/en/products/result?keywords=1528-5647-ND) | $4.95 \* | Speaker amplifier |
| 1 | Speaker, 4 Ω 3 W, enclosed, 70 × 30 × 17 mm | 3351 | [3351-ND](https://www.digikey.com/en/products/result?keywords=3351-ND) | $3.95 | Radio audio |
| 1 | Mute transistor | TBD | TBD | — | Shunts the radio-to-amp audio line to ground |
| 1 | Passive piezo buzzer, 12 mm | TDK PS1240P02BT † | [445-2525-1-ND](https://www.digikey.com/en/products/result?keywords=445-2525-1-ND) | $0.57 | Alarm tones |
| 3 | Momentary push button, normally open | Any | — | — | Snooze, volume up, volume down. Bench builds only; the enclosure uses the tactile switches below |
| 1 | Single-cell 3.7 V LiPo battery, 2000 mAh, 60 × 36 × 7 mm | Adafruit 2011 † | [1528-1857-ND](https://www.digikey.com/en/products/result?keywords=1528-1857-ND) | $12.50 | Power |
| 1 | SPDT slide switch, 0.5 A | Same Sky SLW-121586-5A-D † | [2223-SLW-121586-5A-D-ND](https://www.digikey.com/en/products/result?keywords=2223-SLW-121586-5A-D-ND) | $0.47 | Battery on/off |
| 3 | JST SH 4-pin cable (STEMMA QT), 100 mm | 4210 | [1528-4210-ND](https://www.digikey.com/en/products/result?keywords=1528-4210-ND) | $0.95 | I2C links |
| 1 | JST SH 4-pin to male header cable, 150 mm | 4209 | [1528-4209-ND](https://www.digikey.com/en/products/result?keywords=1528-4209-ND) | $0.95 | I2C to the radio module |
| 2 | JST PH 3-pin to male header cable, 200 mm | 3893 | [1528-2696-ND](https://www.digikey.com/en/products/result?keywords=1528-2696-ND) | $1.25 \* | Fits the amp's 3-pin input socket. Not yet assigned in the build |

The priced parts come to about **$91**. The radio module, antenna wire, mute transistor and bench buttons are extra.

† A suggested part. The original build's part was not recorded, so check it against your needs:

- **Battery:** fits the enclosure's 62 × 37 × 8 mm bay. Check its plug's polarity against the Feather before connecting it.
- **Slide switch:** its lever width is unconfirmed. Measure it and set `sw_slot` in the enclosure model to suit.

Two things to check when ordering:

- **7-segment display:** only the newer revision of the backpack has STEMMA QT sockets. The older one has header pins only and needs 5 V.
- **Radio module:** no DigiKey number is known for it. Search other sellers for the board marking, PL102BA-S.

## Enclosure

These are needed on top of the electronics, for the [3D-printed enclosure](../enclosure/).

| Qty | Part | Mfr P/N | DigiKey | Unit price | Purpose |
| --- | --- | --- | --- | --- | --- |
| 1 | Printed `body`, `lid` and `small_parts` | — | — | — | The case. Files are in [enclosure/stl/](../enclosure/stl/) |
| 4 | Tactile switch, 6 × 6 mm, through-hole, 5 mm tall | Omron B3F-1020 † | [SW402-ND](https://www.digikey.com/en/products/result?keywords=SW402-ND) | $0.27 | Two under the snooze bar, one under each volume key. They replace the three bench buttons |
| 1 | Tinted (smoked) acrylic or polycarbonate sheet, 2 mm | — | — | — | Cut two panes: 123 × 41.6 mm (front) and 28.2 × 18.4 mm (TFT) |
| 16 | M2 × 6 self-tapping screw, pan head | — | — | — | 7-segment display, Feather, light sensor, switch carriers |
| 4 | M2.5 × 5 self-tapping screw, pan head | — | — | — | Amp, RTC |
| 4 | M3 × 6 self-tapping screw, pan head | — | — | — | Speaker. No more than 4.5 mm may enter the wall |
| 4 | M3 × 10 self-tapping screw, pan head | — | — | — | Lid |
| 4 | Stick-on rubber foot, 10 mm | — | — | — | Fit the recesses under the case |

- **Sheet and screws:** DigiKey does not carry a suitable smoked sheet or thread-forming screws for plastic. Buy the sheet from a plastics supplier and the screws from a fastener supplier.
- **Feet:** any hardware shop has them. DigiKey's nearest, 3M Bumpon SJ-5003, is 11.2 mm wide and sold in packs of 56; it needs `foot_d` in the enclosure model raised to 11.6.
