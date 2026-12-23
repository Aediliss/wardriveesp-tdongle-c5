idf_component_register(
    SRCS "wardrive_bridge.c" "display.c" "lcd.c" "lcd_draw.c" "apcount.c" "sdrun.c"
    INCLUDE_DIRS "."
    REQUIRES bt esp_lcd esp_wifi esp_event esp_netif nvs_flash esp_timer driver esp_driver_uart esp_driver_usb_serial_jtag esp_driver_tsens
             esp_driver_gpio esp_driver_i2c esp_driver_rmt esp_driver_spi esp_driver_ledc
             app_update spi_flash esp_system heap fatfs sdmmc esp_driver_sdspi efuse
)
# Record the cause of a crash in RTC memory before the stock panic handler runs (reported as WD:CRASH next boot).
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")

# esp_wifi's net80211 lib also defines ieee80211_raw_frame_sanity_check as a strong symbol, so the override in
# wardrive_bridge.c collides at link. Allow the duplicate: our object links first, so the linker keeps ours and
# esp_wifi_80211_tx then accepts the recon tool's spoofed-source frames. First definition wins, this link only.
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--allow-multiple-definition")
