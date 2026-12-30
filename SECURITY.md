# Security Policy

## Supported versions

Only the [latest release](https://github.com/duceppemo/ESP32_radio_alarm_clock/releases/latest) receives fixes. There are no backports.

## Reporting a vulnerability

Report it privately, not in a public issue.

1. On the repository's **Security** tab, choose **Report a vulnerability**.
2. If that option is not shown, open an issue that says only that you have a security report to make. Leave out the details; the maintainer will arrange a private channel.

Include the firmware version, what an attacker needs (same WiFi network, physical access, a logged-in browser) and the steps to reproduce. This is a one-person hobby project: expect a first reply within about two weeks.

## What the device does and does not protect

The clock is meant for a home network you trust. Before reporting, check whether the behaviour is one of these known limits:

- **The dashboard is plain HTTP.** The login and everything else cross the local network unencrypted. Do not expose the device to the internet.
- **The setup access point is open.** During first-time setup, before any WiFi network is stored, anyone in radio range can open the dashboard without a login and read the generated password. Firmware upload (`/update`) always requires the login.
- **Physical access is full access.** In access-point mode the TFT's WiFi screen shows the dashboard password, and the USB port can reflash the board at any time.
- **The WiFi password is stored unencrypted** in the ESP32's flash.

Reports that go beyond these limits are welcome. Examples: reaching a protected route without the login, changing settings from another website through a logged-in browser, or crashing the device from the network.
