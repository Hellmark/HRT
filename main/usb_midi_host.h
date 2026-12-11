/* USB MIDI host: finds class-compliant MIDI devices on the ESP32-S3's
 * USB OTG port (directly or behind a hub) and hands their messages on. */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Called once per MIDI message piece: a whole channel or system message,
 * or one piece of a SysEx (up to 3 bytes, in order). Runs in the USB
 * client task, so keep it short: copy the bytes into a queue and return. */
typedef void (*usb_midi_host_rx_cb_t)(uint8_t cable, const uint8_t *bytes, int len, void *arg);

/* Installs the USB host library and starts the two tasks that run it.
 * Call once. */
esp_err_t usb_midi_host_start(usb_midi_host_rx_cb_t cb, void *arg);
