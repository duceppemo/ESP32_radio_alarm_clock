# User manual

How to use the finished clock. To build one, see the [assembly manual](assembly-manual.md).

- [The clock at a glance](#the-clock-at-a-glance)
- [First-time setup](#first-time-setup)
- [Reading the displays](#reading-the-displays)
- [Using the menu](#using-the-menu)
- [Alarms](#alarms)
- [Radio](#radio)
- [Date, time and timezone](#date-time-and-timezone)
- [The web dashboard](#the-web-dashboard)
- [Power and battery](#power-and-battery)
- [If something is wrong](#if-something-is-wrong)

## The clock at a glance

![The clock from the top and from the front, with its controls numbered](images/controls.svg)

The drawing shows the clock in its 3D-printed enclosure. On a bare-board build the same controls are the three buttons on the Feather (D0 = Select, D1 = Up, D2 = Down) and the separate snooze and volume buttons.

## First-time setup

1. **Power it.** Plug a USB-C cable into the left side, or slide the battery switch on.
2. **Open the WiFi screen.** Press Down twice to highlight **WiFi**, then tap Select. The screen shows a network name, an address, and a user name and password.
3. **Write the password down.** It is random and unique to your clock. You need it every time you open the dashboard later.
4. **Join the clock's network.** On a phone or computer, connect to the WiFi network `AlarmClock-Setup`. It has no password.
5. **Open the dashboard.** In a browser, go to the address on the screen, normally `http://192.168.4.1`.
6. **Enter your home WiFi.** Type your network's name and password in the **WiFi** section and press **Join network**. The clock restarts and joins your network.
7. **Reconnect and finish.** Put your phone back on your home WiFi and open `http://alarmclock.local`. Log in, then choose your **Time zone** and, under **Radio**, your **Region**. They start as UTC and Americas.

Once on WiFi, the clock sets its own time from the internet.

## Reading the displays

**The big red display** shows the time. The colon blinks once a second. The two small dots on its left (a and b in the drawing) mean:

| Dot | Lit when |
| --- | --- |
| Upper (a) | It is PM. Used in 12-hour mode only |
| Lower (b) | At least one alarm is switched on |

**The small screen** normally shows the Home screen: the date, the time, and three status icons at the top right.

| Icon | Meaning |
| --- | --- |
| Bell | At least one alarm is switched on. Orange while an alarm is snoozed |
| WiFi fan | Connected to your network. The letters `AP` instead mean the clock is in setup mode |
| Battery with a number | Charge in percent. Red below 15 %. An empty grey outline means no battery was found |

Both displays dim by themselves in a dark room. Keep the light sensor on top uncovered.

## Using the menu

Three small buttons sit to the left of the screen.

| Button | Tap | Hold for 1 second |
| --- | --- | --- |
| **Select** (rear) | Choose, or move to the next field | Go back, or cancel |
| **Up** (middle) | Previous item, or raise a value | Repeats; on the Radio screen, seeks |
| **Down** (front) | Next item, or lower a value | Repeats; on the Radio screen, seeks |

On the Home screen, Up and Down move the highlight along the five icons at the bottom: **Alarm**, **Radio**, **WiFi**, **Date** and **TZ**. Tap Select to open the highlighted one. The grey line at the bottom of each screen reminds you what tap and hold do there.

![The screens of the clock, drawn as illustrations](images/screens.svg)

*These are drawings of the screens, not photos. Times, stations and names are examples.*

## Alarms

The clock has three alarms. Each has its own time, days and wake sound.

### Set an alarm on the clock

1. From Home, highlight **Alarm** and tap Select.
2. Use Up or Down to pick one of the three alarms, then tap Select.
3. Change the field shown in large white text with Up and Down. Tap Select to move to the next field.

   | Field | Choices |
   | --- | --- |
   | Enabled | On or Off |
   | Hour, Minute | Hold Up or Down to move quickly |
   | Days | Weekdays, Weekends or Every day |
   | Wake | Radio, Beep or Chime |

4. On **Save**, tap Select. Holding Select at any point cancels your changes.

To pick individual days, such as Monday and Thursday only, use the dashboard. The clock then shows those days as "Custom".

### When an alarm rings

The screen shows **ALARM** in red.

| To | Do this |
| --- | --- |
| Snooze | Press the **SNOOZE** bar, or tap Select |
| Dismiss | Hold Select for 1 second |

- A snooze lasts 9 minutes. You can change it to anything from 1 to 60 minutes on the dashboard.
- While an alarm is snoozed the bell icon is orange and the menu works as usual. To cancel the snooze and end the alarm, hold Select on the Home screen.
- The dashboard has **Snooze** and **Dismiss** buttons too.
- An alarm nobody answers stops by itself after 60 minutes.

### Waking to the radio

With **Wake** set to Radio, the clock plays the station it was last tuned to. It starts quietly and rises to your usual volume over 30 seconds.

- If the station has no usable signal, the clock switches to the buzzer so you are still woken.
- During the rise, **VOL +** jumps straight to your usual volume. **VOL −** lowers what is playing without changing your usual volume.
- After you dismiss, the radio keeps playing. After you snooze, it goes quiet until the alarm returns.

Tune the station you want to wake to before going to bed.

## Radio

### Listen

1. From Home, highlight **Radio** and tap Select.
2. Tap Select to switch the sound on or off. The small icon near the top right is green when playing and red when muted.
3. Tap Up or Down to move one step along the dial. Hold either for 1 second to jump to the next station it can find; the screen shows "Seeking..." meanwhile.
4. Hold Select to go back. The radio keeps playing.

The Radio screen shows the frequency, the signal strength (`Sig` and `SNR`; higher is better) and the volume.

### Volume

Press **VOL +** or **VOL −** at any time; hold to keep changing. The range is 0 to 63, and 0 is silent.

### Sleep timer

While the radio is playing and no alarm is ringing or snoozed, press the **SNOOZE** bar to start a 30-minute sleep timer. The radio goes quiet when it runs out. Press the bar again to cancel. The Radio screen shows the minutes left, and the dashboard offers 15, 30, 45 or 60 minutes.

### Presets and region

Six station presets live on the dashboard, under **Radio**:

- Tune a station, then press an empty **Set** button to store it.
- Press a stored preset to tune it.
- Press the pencil beside a preset to replace it with the current station.

The **Region** setting (Americas, Europe / Rest of World, or Japan) is also on the dashboard only.

## Date, time and timezone

On WiFi, the clock keeps itself right. You only need to choose a timezone once.

**Timezone:** from Home, open **TZ**. Step through the list with Up and Down, then hold Select to save. The displayed time follows once the clock is on WiFi. You can also choose the timezone on the dashboard.

**Date & Time:** from Home, open **Date**. Tap Select to move down the fields.

| Field | What Up and Down do |
| --- | --- |
| Year, Month, Day, Hour, Minute | Change the value. The hour is always entered in 24-hour form |
| Format | Switch between 12-hour and 24-hour display, at once |
| Sync Now | Fetch the time from the internet and return to Home. Greyed out without WiFi |
| Save | Nothing. Tap Select here to save what you changed |

Holding Select cancels. A small backup cell inside keeps the clock running while it is unpowered.

## The web dashboard

Open `http://alarmclock.local` on a phone or computer that is on the same WiFi network, and log in. If that name does not work, use the number shown on the clock's WiFi screen.

| Section | What you can do |
| --- | --- |
| WiFi | Move the clock to another network |
| Security | Change the user name and password |
| Date & Time | Choose the timezone and 12-hour or 24-hour display |
| Radio | Region, seek, tune by frequency, volume, mute, six presets, sleep timer |
| Alarms | Edit all three alarms, including individual days; snooze length; snooze or dismiss a ringing alarm |
| Settings backup | Export your settings as text, or paste a previous export to restore it. WiFi details and the login are not included |

**Updating the firmware:** download the latest `esp32-alarm-clock-vX.Y.Z-ota-update.bin` from the project's [Releases](https://github.com/duceppemo/ESP32_radio_alarm_clock/releases) page, open `http://alarmclock.local/update`, and upload it. Your settings are kept.

## Power and battery

- **USB-C** powers the clock and charges the battery.
- **The battery switch** connects or disconnects the battery. On USB power the clock runs whichever way the switch is set, but the battery only charges with the switch on.
- Alarms, presets and settings are stored permanently. They survive a flat battery, a restart, and a firmware update.
- **Reset:** push a straightened paperclip gently into the pinhole beside the screen. The clock restarts. An alarm that was ringing or snoozed carries on afterwards.

## If something is wrong

| What you see | What to try |
| --- | --- |
| The time is wrong by whole hours | Choose the right timezone (**TZ**), then **Date** → **Sync Now** |
| The time is lost after unplugging | The backup coin cell (CR1220) is missing or flat |
| `AP` at the top of the screen, and the dashboard cannot be reached | The clock could not join your WiFi and is in setup mode. Join `AlarmClock-Setup` and open the address on the WiFi screen. It retries your network every minute |
| Forgotten dashboard password | The WiFi screen shows it whenever the clock is in setup mode, for example when started out of reach of your network |
| The radio alarm woke you with a buzzer | The station's signal was too weak. Pick a stronger station or straighten the antenna wire |
| Hiss or no stations | Stretch the antenna wire out, away from the power cable. Check the **Region** |
| "No radio module detected" | The radio board is not answering. Check its wiring |
| "RDS: unavailable" | Normal. Station names do not decode on this radio module |
| "(no RTC -- won't save)" on the Date screen | The clock chip is not answering. Check its cable |
| The displays are dim in a bright room | Something is covering the light sensor on top |
| The displays stay bright in the dark | The light sensor was not found at start-up. Check its cable, then press reset |
| Buttons do nothing, or the screen is frozen | Press reset through the pinhole |
