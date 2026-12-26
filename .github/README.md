# WardriveESP for the LilyGO T-Dongle C5

T-Dongle C5 support for [RocketGod's WardriveESP](https://rocketgod.dev/WardriveESP/), built on the 1.7.16 source (MIT).
It uses the dongle's screen, RGB LED and button. This is not an official release, and it's **still in testing**.

![Every screen the T-Dongle build draws](../docs/screens-160x80.png)

- **Screen:** the WardriveESP dashboard in landscape on the 0.96" 160x80 panel. The header says where the data goes
  (PHONE LINKED, USB LINKED, SAVING TO SD, NOT LINKED). The bottom line says what the radio is doing (WI-FI SCAN,
  CAPTURE, BLUETOOTH SCAN, WI-FI RADAR) and on which channel. A second page has the details. Alerts, firmware updates
  and SD transfers each get their own screen.
- **LED:** dark until an alert. Then it plays the app's alert pattern in the app's color, the same effects the Biscuit
  Pro's pixel shows.
- **Button (BOOT):** tap to switch pages or dismiss an alert, double tap for alert brightness, hold for stealth.

Details, pins, design choices and open issues are in [TDONGLE_C5.md](../TDONGLE_C5.md).

**Also: an ESP32-2432S028 "Cheap Yellow Display" build** (classic ESP32, 2.4 GHz), running on one CYD. See
[CYD_2432S028.md](../CYD_2432S028.md) and the `cyd` releases.

**Also: a LilyGO T-Display C5 test build**, not yet run on hardware. Stock WardriveESP supports the T-Display C5 itself
since 1.7.12 (touch, both buttons, battery), in portrait. This build adds a landscape screen (double tap, or
`lcd rotate landscape`), saved on the board. See [TDISPLAY_C5.md](../TDISPLAY_C5.md) and the
`tdisplay` releases.

RocketGod's own README for WardriveESP is [README.md](../README.md).

## Status

**The 1.7.16 build has been compiled but not yet run on a dongle.** The builds before it, up to 1.7.12, run on T-Dongle
C5s and link and scan with Wardrive Go. Still being checked:

- **Memory over long drives.** Since 1.7.12 the dongle's 8 MB of PSRAM takes the big buffers: about 75 KB of
  internal RAM free in a USB session (26-29 KB on 1.7.11). No reboots so far.
- **The TF card slot** isn't used: offline runs need GPS, which this board can't have.

The dongle has no GPS: GPIO 4 is the LED clock, and the Qwiic port sits on UART0.

## Flash

Grab the images from [Releases](https://github.com/Aediliss/wardriveesp-tdongle-c5/releases).

- **A board already running WardriveESP:** update it over its USB session, with no button presses:
  `python3 tools/wdusb.py /dev/cu.usbmodemXXXX ota WardriveESP-1.7.16-tdongle_c5-app.bin` (needs pyserial).
- **A fresh board:**
  `esptool --chip esp32c5 -p PORT write_flash --erase-all 0x0 WardriveESP-1.7.16-tdongle_c5-merged.bin`.
  On ESP32-C5 rev 1.0 chips, hold BOOT while plugging in, add `--before no-reset`, and leave out `--erase-all`: a
  full-chip erase drops their USB connection.

### Updates

**From 1.7.16-tdongle.1, this build doesn't take firmware updates over Bluetooth.** It tells Wardrive Go so, and refuses
one if it's sent anyway. Before that, updating in the app installed stock WardriveESP, which leaves the screen blank.

- **Coming from 1.7.12 or older:** decline the update in Wardrive Go, and install this build over USB or from the web
  flasher. The older builds still accept stock firmware over Bluetooth.
- **Screen already blank after an app update?** Install this build over USB the same way. It brings the screen back.
- **Later versions:** get them from [Releases](https://github.com/Aediliss/wardriveesp-tdongle-c5/releases) and install
  them over USB. USB takes any WardriveESP image, so use the `tdongle_c5` one: a stock image sent over USB, by an app
  or by hand, still replaces this build.

## Build

ESP-IDF 5.5.6:

```sh
idf.py -B build-tdongle -D SDKCONFIG=build-tdongle/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.tdongle_c5" set-target esp32c5 build
```

## History

The first commit is RocketGod's 1.7.11 source zip, untouched. His 1.7.16 zip comes in, also untouched, as the commit
`WardriveESP 1.7.16 (upstream, unmodified)`, merged into this work. Comparing `main` against that commit gives the
whole change.

## License

MIT, as upstream ([LICENSE](../LICENSE), [NOTICE.md](../NOTICE.md)). WardriveESP is © RocketGod.
