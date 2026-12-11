idf_component_register(SRCS "main.c" "usb_midi_host.c" "trs_out.c" "ble_midi.c"
                       INCLUDE_DIRS "."
                       REQUIRES midi_core esp_driver_uart bt nvs_flash esp_timer)
