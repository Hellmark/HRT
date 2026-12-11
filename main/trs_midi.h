/* TRS (or 5-pin DIN) MIDI in and out on UART1 at 31250 baud. */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Gets each message piece as midi_parser gives it: a whole message, a
 * real-time byte, or up to 3 bytes of SysEx. Called from the TRS
 * receive task. */
typedef void (*trs_midi_rx_cb_t)(const uint8_t *bytes, int len, void *arg);

/* rx_gpio < 0 leaves MIDI in off; tx_gpio is always used. */
esp_err_t trs_midi_init(int tx_gpio, int rx_gpio, trs_midi_rx_cb_t rx, void *rx_arg);

/* Queues one message piece for sending (running status applied when
 * CONFIG_HRT_TRS_RUNNING_STATUS is on). Blocks only if the UART's
 * transmit buffer is full. Call from one task only. */
void trs_midi_send(const uint8_t *bytes, int len);
