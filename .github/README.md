# WardriveESP for the LilyGO T-Dongle C5

T-Dongle C5 support for [RocketGod's WardriveESP](https://rocketgod.dev/WardriveESP/), built on the 1.7.8 source (MIT).
It uses the dongle's screen, RGB LED and button. This is not an official release, and it's **still in testing**.

![Every screen the T-Dongle build draws](../docs/screens-160x80.png)

- **Screen:** the WardriveESP dashboard in landscape on the 0.96" 160x80 panel. Two more pages show the channels and
  the board info. Alerts, firmware updates and SD transfers each get their own screen.
- **LED:** WardriveESP's own LED effects (idle breath, link rainbow, the app's alert patterns and colors), the same
  ones the Biscuit Pro's pixel shows.
- **Button (BOOT):** tap for the next page or to dismiss an alert, double tap for LED brightness, hold for stealth.

Details, pins, design choices and open issues are in [TDONGLE_C5.md](../TDONGLE_C5.md).

**Also: a LilyGO T-Display C5 test build**, not yet run on hardware. See [TDISPLAY_C5.md](../TDISPLAY_C5.md) and the
`v1.7.8-tdisplay.1` release. RocketGod's own README for
WardriveESP is [README.md](../README.md).

## Status

It runs on six T-Dongle C5s and links and scans with Wardrive Go. Still being checked:

- **Memory over long drives.** Free heap is lower than stock, and one board dipped to 9 KB.
- **The TF card slot.** Untested with a card.

The dongle has no GPS: GPIO 4 is the LED clock, and the Qwiic port sits on UART0.

## Flash

Grab the images from [Releases](https://github.com/Aediliss/wardriveesp-tdongle-c5/releases).

- **A board already running WardriveESP:** update it over its USB session, with no button presses:
  `python3 tools/wdusb.py /dev/cu.usbmodemXXXX ota WardriveESP-1.7.8-tdongle_c5-app.bin` (needs pyserial).
- **A fresh board:**
  `esptool --chip esp32c5 -p PORT write_flash --erase-all 0x0 WardriveESP-1.7.8-tdongle_c5-merged.bin`.
  On ESP32-C5 rev 1.0 chips, hold BOOT while plugging in and add `--before no-reset`.

**Accepting a firmware update in Wardrive Go installs stock WardriveESP.** The board keeps working, but the screen and
LED go unused.

## Build

ESP-IDF 5.5.6:

```sh
idf.py -B build-tdongle -D SDKCONFIG=build-tdongle/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.tdongle_c5" set-target esp32c5 build
```

## History

The first commit is RocketGod's 1.7.8 source zip, untouched. Everything after it is the T-Dongle work, so comparing
`main` against that first commit gives the whole change.

## License

MIT, as upstream ([LICENSE](../LICENSE), [NOTICE.md](../NOTICE.md)). WardriveESP is © RocketGod.
