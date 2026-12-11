idf_component_register(SRCS "main.c" "usb_midi_host.c" "trs_midi.c" "ble_midi.c" "panel.c"
                       INCLUDE_DIRS "."
                       REQUIRES midi_core esp_driver_uart esp_driver_gpio bt nvs_flash esp_timer)
