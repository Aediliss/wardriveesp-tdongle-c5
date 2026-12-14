# WardriveESP 1.7.12: LilyGO T-Display C5 (test build)

**Not yet run on real hardware.** It's built from LilyGO's published pin map and factory example, and it compiles
cleanly. The screen layouts are checked in the preview renderer. Nobody has flashed it to a T-Display C5 yet, and
feedback from the first person who does is very welcome.

## What it should do

- **Screen** (1.9" ST7789, 170x320, portrait): WardriveESP's narrow-screen dashboard, the layout the Waveshare 1.47"
  boards use. It shows the link, APs in range, sent/seen, mode, channel, captures and channel bars. Alerts and
  firmware-update progress get their own screens. See `docs/screens-170x320.png`.
- **Battery** from the AXP2602 gauge, shown in the header and reported to the app.
- **Screen orientation:** portrait (170x320) or landscape (320x170), your choice, saved on the board. In landscape,
  the link runs across the top, the count sits on the left with mode, channel, captures and Bluetooth tiles on the
  right, and every channel's bar runs along the bottom. See `docs/screens-320x170.png`. The screen turns at once, with
  no reboot.
- **Buttons** (the user button on GPIO 0, or BOOT): a tap ends an alert, wakes from stealth, or switches between the
  dashboard and the channels page. A double tap turns the screen between portrait and landscape. Holding for 1 s turns
  stealth on or off (screen dark). Both settings are saved.
- **App alerts** show on the screen. The board has no LED, so it reports a one-pixel LED that drives nothing
  (`led=ring1`). That's what makes Wardrive Go send it alerts.

Not supported: the optional touch panel (CST816S). Sleep and wake. GPS (no port for one). No SD card slot, so no
offline runs.

## Screen orientation

- **On the board:** double tap either button to swap portrait and landscape.
- **From Wardrive Go's terminal:** `lcd rotate landscape` or `lcd rotate portrait` (`horizontal` and `vertical` work
  too). `lcd rotate` alone swaps, and `lcd rotate 2` or `3` turns either one upside down. `lcd` alone shows the
  setting.

The setting lives in NVS (`lcdrot`) and survives updates. A build made with `CONFIG_WARDRIVEESP_TDISPLAY_FLIP` adds its
half turn underneath, so `portrait` there is still its own upside-down portrait.

## Flash

Get the images from the newest `tdisplay` release.

```sh
esptool --chip esp32c5 -p PORT write_flash --erase-all 0x0 WardriveESP-1.7.12-tdisplay_c5-merged.bin
```

If esptool can't connect: hold BOOT, press and release RST, then release BOOT (LilyGO's procedure).

## What to report

1. **Does the screen light up and show the radar splash, then the dashboard?** Say if it's:
   - upside down (`CONFIG_WARDRIVEESP_TDISPLAY_FLIP` fixes that);
   - shifted, or with a strip of noise along one edge (offset);
   - in wrong colors, for example blue where it should be orange (color order).
2. **Does the battery % show in the header?** With a battery fitted, check that it's about right.
3. **Do the tap, the double tap and the hold work, on both buttons?**
4. **Landscape:** after a double tap (or `lcd rotate landscape`), is the whole screen filled, the right way round,
   with no strip of noise along an edge? Say which way the buttons end up (left or right of the screen), and whether
   `lcd rotate 3` suits you better.
5. **Does it link to Wardrive Go, and do the counts climb?**
6. **Does it run for a while without rebooting?** A reboot shows as the radar splash coming back.

The boot log also helps. Run `python3 tools/wdusb.py PORT log 20` while it starts up, or any serial monitor at 115200.
The lines to look for are `tdisplay: bus up`, `battery gauge AXP2602: ...` and `lcd: 170x320 ST7789 running`.

## How it's wired in

This follows the T-Dongle C5 build (see TDONGLE_C5.md):

- **The build fixes the board:** `CONFIG_WARDRIVEESP_BOARD_TDISPLAY_C5`. `board_init` skips the other boards' probes,
  and the board id `BOARD_TDISPLAY_C5` goes at the end of `board_t`. CAPS reports
  `board=generic model=tdisplay_c5`, `disp=170x320` and `led=ring1`.
- **Panel:** LilyGO's esp_lcd_st7789 sequence, written out: reset, sleep out, MADCTL `0x08` (BGR), 16-bit color,
  inversion on. Column offset 35. Landscape sets MADCTL `0x68` (MV + MX; `0xA8` the other way) and moves the 35 to the
  row offset. The screen task sends the new MADCTL between frames and redraws everything. 170 rows aren't a whole
  number of 8-row strips, so the last strip sends 2 rows. The strip buffer is sized for 320 pixels either way round. Backlight on GPIO 25, PWM, on when high. 40 MHz SPI, no MISO.
- **Gauge:** AXP2602 at 0x62 on SDA 2 / SCL 3. Chip ID 0x1C is checked, and the sleep bit is cleared at boot. Charge
  is read from 0x08 and voltage from 0x04-05 every 30 s, through the existing battery path.

| Function | GPIO |
|---|---|
| LCD SCK / MOSI / CS / DC / RST | 7 / 9 / 26 / 8 / 23 |
| LCD backlight | 25 |
| I2C SDA / SCL (gauge, touch) | 2 / 3 |
| User button / BOOT | 0 / 28 |
| AXP2602 IRQ | 10 |
| Touch IRQ / reset | 27 / 24 |
