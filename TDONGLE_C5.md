# WardriveESP 1.7.16: LilyGO T-Dongle C5 support (screen, LED, button)

Changes to the 1.7.16 source zip from rocketgod.dev/WardriveESP. Take it whole, in part, or rewrite it however
suits the codebase. It's MIT like the rest.

**Status: still testing. This 1.7.16 build has been compiled but not yet run on a dongle.** The builds before it, up to
1.7.12, run on T-Dongle C5s with both chip revisions (ESP32-C5 rev 1.2 and rev 1.0): the screen, the LED and the button
all work, and the dongles link and scan with Wardrive Go. I'm still running longer drives and watching memory (see
"Memory" below).

## What it does

- **Screen** (0.96" ST7735S, 160x80, landscape): a new `tiny_*` layout set in `lcd_draw.c`, chosen when the panel is
  under 100 px tall. It covers every branch of `lcd_draw_strip`:
  - splash, dashboard, alerts, the toy alert, OTA progress, SD sending and SD sent;
  - the dashboard reads top to bottom. The header names the link (`PHONE LINKED`, `USB LINKED`, `SAVING TO SD`,
    `NO GPS FIX`, `NOT LINKED`), never the scan, so a Bluetooth link isn't mistaken for a Bluetooth scan. The middle
    has the big count (`IN RANGE` APs, `BT DEVICES` during a Bluetooth scan, `SAVED` while saving to the card) and
    `APS SENT` / `APS SEEN` with `N CAPTURED`. The bottom line names the mode in words (`WI-FI SCAN`, `CAPTURE`,
    `BLUETOOTH SCAN`, `WI-FI RADAR`) with `CH <n> <band>`, above a slim per-channel activity strip;
  - a `DETAILS` page (linked to, session APs, captured, uptime or SD runs), reached by `page` like the S3 3.5's
    swipe pages.
  - `tools/lcd_preview.c` renders 160x80 too. See `docs/screens-160x80.png`.
- **LED** (one APA102): the existing `led_task` effects engine. `led_show` gains an APA102 output that bit-bangs one
  frame, with the 5-bit global brightness carrying the coarse level, and only when the color changes. Reports
  `led=ring1`, so the app's `led alert ...` patterns and colors play on it the way they do on the Biscuit Pro.
  `s_led_alert_only` keeps it dark otherwise: no idle breath and no link swirl (the screen shows `LINKED`).
- **Button** (BOOT, GPIO 28), polled and debounced by the LED task each frame (no task of its own). It reuses
  `on_touch`:
  - tap: wake from stealth, else dismiss the alert, else the other page;
  - double tap: `led bright` (alert brightness) steps 10, 25, 50, 100 (saved);
  - hold 1 s: stealth on/off (saved).
- **TF slot: not used.** Offline runs need a GPS fix, and this board has no GPS pin (below), so `sdrun_init` isn't
  called. A card's writer task would only take memory. The slot's select (23) is still held idle on the shared bus.

## How it's wired in

- **Build-time board, not a fingerprint:** `CONFIG_WARDRIVEESP_BOARD_TDONGLE_C5` (in `sdkconfig.defaults.tdongle_c5`).
  - With it set, `board_init` skips the gauge probe and every C5 screen probe. On this board those would drive the
    backlight (0), the panel reset (1) and the bus pins: `PINS_C5` has MOSI and MISO the other way round from the
    T-Dongle, and CS 23 is the T-Dongle's TF select.
  - `board_detect` returns `BOARD_TDONGLE_C5`.
  - If you'd rather have a runtime fingerprint, the TF CS on 23 reads pulled up here (logged at boot). I haven't
    worked out a signature that safely tells it apart from the Koko/AWOK/Mini, so I didn't try.
- **Raw transmit (`tx`).** Upstream 1.7.16's `tx` command is kept: it sends any 802.11 frame the host hands it as hex,
  on a given channel, `n` times. The board builds nothing itself; the frame comes from the app. It needs the Wi-Fi
  library's raw-frame source check overridden (a global `ieee80211_raw_frame_sanity_check` that returns 0, plus
  `-Wl,--allow-multiple-definition` in `main/CMakeLists.txt`), so a spoofed-source frame actually leaves the radio.
  `WD:CAPS` carries `tx=1`.
- **Board id appended at the end of `board_t`**, after upstream's own boards (after `BOARD_LILYGO_TDISPLAY_C5`, 13, new in 1.7.12), so the
  advert's board byte for existing boards doesn't move: the T-Dongle is 14. If upstream adds another board, it takes 14
  as well, and the next merge moves this one up again. CAPS sends
  `board=generic model=tdongle_c5` (it's in the "newer" list), `led=ring1`, `disp=160x80`. Added to the `screen` flag
  in `ext_build` and to `board_pin_busy` (0-7, 10, 23, 28).
- **Start order:** in `board_init`, `lcd_start`, then `led_start` (APA102 path, no RMT channel; its 3.5 KB task also
  polls the button).
- **`FW_TAG` is `" tdongle"`** in this build. `FW_VERSION` stays upstream's (`1.7.16`).
- **No firmware updates over Bluetooth (since 1.7.16-tdongle.1).** The version number is upstream's, so when a newer
  WardriveESP came out, Wardrive Go offered it to T-Dongles too, and installing it left the screen blank. The
  Bluetooth `WD:CAPS` line now says `ota=0`, and `ota begin` over Bluetooth gets `WD:OTA error=usb_only`. USB is
  unchanged (`ota=1`), and doesn't check whose image it gets: a stock image sent over USB still replaces this build.
- **Picking a board by hand (1.7.10):** in a T-Dongle build there's nothing to pick. `board_init` skips both the
  hand-picked path and the probes, and `picked` stays `BOARD_NONE`.
- **Diff by file:** `Kconfig.projbuild`, `lcd.c/.h`, `lcd_draw.c`, `wardrive_bridge.c` (about 110 lines),
  `sdkconfig.defaults.tdongle_c5`, `tools/lcd_preview.c`.

## Pins

These are from LilyGO's own `examples/Factory/pin_config.h` in Xinyuan-LilyGO/T-Dongle-C5, and the hardware agrees.

| Function | GPIO |
|---|---|
| LCD MOSI / SCK / CS / DC / RST | 2 / 6 / 10 / 3 / 1 |
| LCD backlight | 0 (active low) |
| TF CS / MISO | 23 / 7 (shares MOSI and SCK) |
| APA102 CI / DI | 4 / 5 |
| BOOT button | 28 |
| Qwiic UART TX / RX | 11 / 12 |

Panel settings: ST7735 init with inversion on, MADCTL `0xA0` (landscape, RGB), x offset 1, y offset 26.
`CONFIG_WARDRIVEESP_TDONGLE_FLIP` uses `0x60` instead.

Some community firmware puts the LED on 2/7, shared with the SPI bus. That's wrong: it stays dark there.

## Known issues and open questions

- **Memory.** This build adds the screen task (4 KB stack, upstream's), its 2.5 KB strip buffer, and one 3.5 KB task
  for the LED and the button. Measured high-water marks: the LED effects use about 0.6 KB of stack, and the button's
  actions about 2 KB more. 1.4 KB is still free after every pattern and every button action. An earlier layout (a
  4 KB LED task, a separate 3 KB button task and the SD writer) dipped to a 5 KB heap low point on a rev 1.0 dongle
  linked to a phone. Folding the button into the LED task and dropping SD gave back about 3.5 KB. Since 1.7.12 the
  dongle's 8 MB of PSRAM (upstream's `sdkconfig.defaults.esp32c5`) takes the big buffers: a rev 1.0 dongle in a USB
  session holds about 75 KB of internal RAM free (low point 17 KB, at boot), against 26-29 KB on 1.7.11. No reboots
  seen so far; still being watched on long drives.
- **USB OTA sometimes aborts near the end.** About one update in five on this build ends `WD:OTA error=aborted` at
  about 99%. A retry goes through, and the running firmware is untouched either way. It might be memory: it happens
  most on the boards with the least free heap.
- **No GPS.** The only C5 GPS pin, `CONFIG_WARDRIVEESP_GPS_RX_GPIO` 4, is this board's LED clock, so the board is
  marked busy there and the GPS stays off. The Qwiic port is on UART0 (11/12). Using it would mean moving the console
  to USB-JTAG only and pointing the GPS at UART1 on 12/11. I didn't want to touch the UART link without knowing your
  plans for it.
- **The rev 1.0 (eco2) C5s** don't auto-reset into the ROM bootloader from esptool or the web flasher. You need to hold
  BOOT while plugging in, then use `--before no-reset`. On the one I have, a full-chip erase (`--erase-all`) also
  drops the USB connection partway through, so write the merged image without it. USB OTA works on it too, but less
  reliably than on rev 1.2: some days it took several tries, and some days I fell back to BOOT and esptool.

## Files

- The first commit imports the untouched 1.7.11 zip, and `WardriveESP 1.7.16 (upstream, unmodified)` brings in the
  untouched 1.7.16 zip, merged into this work. Compare `main` against that upstream 1.7.16 commit for the whole change, or apply the `.patch` from the release with `git apply` inside the zip's `source/` directory.
- Release assets: `-merged.bin` (full image, flash at 0x0), `-app.bin` (OTA), and the same `.patch`.
- `docs/screens-160x80.png`: every scene rendered by `lcd_preview`.
- `tools/wdusb.py`: a small host script for the USB session (`caps`, `cmd`, `ota`, `log`). It opens the port without
  resetting the board, and gives up on a board that stops reading for 5 s.

Build (ESP-IDF 5.5.6):

```sh
idf.py -B build-tdongle -D SDKCONFIG=build-tdongle/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.tdongle_c5" set-target esp32c5 build
```
