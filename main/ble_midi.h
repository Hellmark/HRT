/* BLE MIDI peripheral (NimBLE): advertises the BLE-MIDI service and sends
 * MIDI to one connected central (computer, phone, tablet, WIDI dongle). */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Starts the Bluetooth stack and advertises under name. Needs NVS
 * initialized first (bonds are stored there). */
esp_err_t ble_midi_init(const char *name);

/* Adds one message piece to the packet being built. Does nothing when no
 * central is listening. Call from one task only (the router). */
void ble_midi_send(const uint8_t *bytes, int len);

/* Sends the packet being built. The router calls this when its queue is
 * empty, so messages that arrive together go out together. */
void ble_midi_flush(void);
