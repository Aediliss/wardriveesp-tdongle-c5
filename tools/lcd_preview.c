// Renders the color screens' scenes on a PC with the firmware's own drawing code (main/lcd_draw.c), as PPM images
// (each scene at 240x320, 172x320 and 128x128), so the layout can be checked without flashing a board.
//   zig cc -O2 -I main tools/lcd_preview.c main/lcd_draw.c -o lcd_preview && ./lcd_preview <out dir>
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <string.h>
#include "lcd_draw.h"

static void save1(const char *dir, const char *name, const lcd_frame_t *f) {
    static uint16_t strip[LCD_W * LCD_SH];
    char path[512];
    snprintf(path, sizeof(path), "%s/%s-%dx%d.ppm", dir, name, f->w, f->h);
    FILE *o = fopen(path, "wb");
    if (!o) { perror(path); return; }
    fprintf(o, "P6\n%d %d\n255\n", f->w, f->h);
    for (int y0 = 0; y0 < f->h; y0 += LCD_SH) {
        lcd_draw_strip(strip, y0, f);
        int rows = f->h - y0 < LCD_SH ? f->h - y0 : LCD_SH;   // 170 rows: the last strip is two
        for (int i = 0; i < f->w * rows; i++) {
            uint16_t c = (uint16_t)((strip[i] >> 8) | (strip[i] << 8));
            unsigned char px[3] = { (unsigned char)((c >> 11) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63),
                                    (unsigned char)((c & 31) * 255 / 31) };
            fwrite(px, 1, 3, o);
        }
    }
    fclose(o);
    printf("%s\n", path);
}

// Each scene on both panels.
static void save(const char *dir, const char *name, lcd_frame_t *f) {
    f->w = 240; f->h = 320; save1(dir, name, f);
    f->w = 172; f->h = 320; save1(dir, name, f);
    f->w = 128; f->h = 128; save1(dir, name, f);
    f->w = 160; f->h = 80; save1(dir, name, f);   // T-Dongle C5
    f->w = 170; f->h = 320; save1(dir, name, f);  // T-Display C5
    f->w = 320; f->h = 170; save1(dir, name, f);  // T-Display C5 on its side (lcd rotate landscape)
    f->w = 320; f->h = 480; f->touch = true; save1(dir, name, f);   // the S3 3.5 has touch
    f->touch = false;
}

// The 320x480 panel's other pages (touch boards: a swipe away).
static void save_pages(const char *dir, const char *name, lcd_frame_t *f) {
    char n[64];
    f->w = 320; f->h = 480; f->touch = true;
    for (int p = 1; p <= 2; p++) { f->page = (uint8_t)p; snprintf(n, sizeof(n), "%s-page%d", name, p); save1(dir, n, f); }
    f->w = 240; f->h = 320;   // Koko V8 / AWOK Dual C5: touch
    for (int p = 0; p <= 2; p++) { f->page = (uint8_t)p; snprintf(n, sizeof(n), "%s-koko-page%d", name, p); save1(dir, n, f); }
    f->w = 170; f->h = 320;   // the T-Display C5: the narrow panel with touch
    for (int p = 0; p <= 2; p++) { f->page = (uint8_t)p; snprintf(n, sizeof(n), "%s-td5-page%d", name, p); save1(dir, n, f); }
    f->w = 320; f->h = 170; f->page = 1; snprintf(n, sizeof(n), "%s-page1", name); save1(dir, n, f); f->page = 0;
    f->w = 160; f->h = 80;   // T-Dongle C5: the details page a button press away
    for (int p = 1; p <= 1; p++) { f->page = (uint8_t)p; snprintf(n, sizeof(n), "%s-page%d", name, p); save1(dir, n, f); }
    f->page = 0; f->touch = false;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    lcd_frame_t f;
    memset(&f, 0, sizeof(f));
    f.board = "Koko Marauder V8";
    f.version = "1.6.9";
    f.t0 = 1000;
    f.st.batt_pct = 87;
    static const uint8_t ACT[LCD_ACT_N] = { 120, 10, 30, 0, 0, 240, 60, 0, 20, 0, 200, 40, 0, 0,
                                           180, 90, 0, 140, 0, 0, 60, 0, 0, 0, 30, 0, 0, 0,
                                           0, 0, 0, 0, 0, 0, 220, 70, 150, 0, 30, 0, 0, 0 };
    memcpy(f.act, ACT, sizeof(ACT));

    f.now = f.t0 + 700;
    save(dir, "1-splash", &f);

    f.now = f.t0 + 754000;
    f.st.usb = true;
    strcpy(f.st.holder, "Jeremy's OnePlus");
    strcpy(f.st.mode, "WIFI");
    f.st.channel = 36;
    f.cur = lcd_act_index(36);
    f.st.captures = 3;
    f.st.bt_devices = 41;
    f.live = 187;
    f.session = 1287;
    f.run = 412;
    f.fresh = 12;
    f.st.gps = 1;
    f.st.gps_sats = 9;
    save(dir, "2-dashboard", &f);
    save_pages(dir, "2-dashboard", &f);
    // Linked over Bluetooth: a long holder name, a long single word, and a short one.
    f.st.usb = false; f.st.ble = true;
    strcpy(f.st.mode, "CAP");
    strcpy(f.st.holder, "RocketGod's iPad");
    save(dir, "2b-bt-long-name", &f);
    strcpy(f.st.holder, "RocketGodWardriv");
    save(dir, "2c-bt-one-word", &f);
    strcpy(f.st.holder, "Oze");
    save(dir, "2d-bt-short-name", &f);
    f.st.ble = false; f.st.usb = true;
    strcpy(f.st.holder, "Jeremy's OnePlus");

    f.st.usb = false;
    f.st.holder[0] = 0;
    strcpy(f.st.mode, "CSI");
    f.st.channel = 6;
    f.cur = lcd_act_index(6);
    f.live = 1934;
    f.session = 248913;
    f.fresh = 0;
    f.st.captures = 0;
    f.st.batt_pct = 12;
    f.st.gps = -1;
    f.st.no_slot = true;
    save(dir, "3-dashboard-idle", &f);
    save_pages(dir, "3-dashboard-idle", &f);
    f.st.no_slot = false;
    f.st.gps = 0;
    f.st.gps_sats = 4;
    f.st.sd_wait_gps = true;
    save(dir, "3a-dashboard-nofix", &f);
    save_pages(dir, "3a-dashboard-nofix", &f);
    f.st.sd_wait_gps = false;
    f.st.gps = 1;
    f.st.gps_sats = 7;
    f.st.sd_log = true;   // no phone, saving to the card
    f.st.sd_rows = 38412;
    f.st.sd_waiting = 3;
    f.run = 2871;
    strcpy(f.st.mode, "WIFI");
    f.live = 143;
    f.session = 2871;
    f.fresh = 9;
    save(dir, "3b-dashboard-saving", &f);
    save_pages(dir, "3b-dashboard-saving", &f);
    f.st.sd_log = false;   // a phone linked, capture mode with two handshakes
    f.st.ble = true;
    strcpy(f.st.mode, "CAP");
    f.st.channel = 149;
    f.cur = lcd_act_index(149);
    f.st.captures = 2;
    f.live = 63;
    f.run = 1288;
    save(dir, "3c-dashboard-capture", &f);
    strcpy(f.st.mode, "BT");   // the same phone, a Bluetooth scan
    f.st.channel = 0;
    f.cur = -1;
    f.st.captures = 0;
    f.st.bt_devices = 41;
    save(dir, "3d-dashboard-bt", &f);
    strcpy(f.st.holder, "iPhone");
    save(dir, "3e-dashboard-iphone", &f);
    f.st.band24_only = true;   // a 2.4 GHz-only chip (the CYD's classic ESP32)
    f.st.channel = 6;
    f.cur = lcd_act_index(6);
    strcpy(f.st.mode, "WIFI");
    strcpy(f.st.holder, "Jeremy's OnePlus");
    save(dir, "3f-dashboard-24only", &f);
    f.st.band24_only = false;
    strcpy(f.st.holder, "Jeremy's OnePlus");
    f.st.ble = false;
    f.st.sd_log = true;
    f.st.sd_log = false;
    f.st.sd_rows = 0;

    f.alerting = true;
    f.alert_on = true;
    strcpy(f.alert, "FLOCK CAMERA");
    save(dir, "4-alert-on", &f);
    f.alert_on = false;
    save(dir, "5-alert-off", &f);
    strcpy(f.alert, "ADULT TOY");
    save(dir, "6-alert-toy", &f);
    f.now += 900;
    save(dir, "7-alert-toy-later", &f);
    strcpy(f.alert, "LED 50%");
    save(dir, "7b-led-brightness", &f);

    f.alerting = false;
    f.st.ota = true;
    f.st.ota_pct = 63;
    f.st.ota_total_kb = 1601;
    f.st.ota_kb = 1009;
    save(dir, "8-update", &f);
    f.st.ota_pct = 100;
    f.st.ota_kb = 1601;
    f.st.ota_installing = true;
    save(dir, "9-update-installing", &f);

    // offline runs going to the phone
    memset(&f.st, 0, sizeof(f.st));
    f.st.batt_pct = 87;
    f.st.ble = true;
    f.st.sd_send = true;
    f.st.sd_run = 2;
    f.st.sd_runs = 3;
    strcpy(f.st.sd_file, "run_12.csv");
    f.st.sd_size = 1280 * 1024;
    f.st.sd_bytes = 412 * 1024;
    f.st.sd_rate = 6246;
    save(dir, "10-sd-sending", &f);
    f.now += 130;
    save(dir, "11-sd-sending-later", &f);
    f.st.sd_run = 3;
    strcpy(f.st.sd_file, "run_13.csv");
    f.st.sd_size = 38 * 1024 + 300;
    f.st.sd_bytes = f.st.sd_size;
    save(dir, "12-sd-saving", &f);
    f.st.sd_send = false;
    f.st.sd_sent = true;
    f.st.sd_sent_ms = 1200;
    f.st.sd_sent_bytes = 2391 * 1024;
    save(dir, "13-sd-sent", &f);
    return 0;
}
