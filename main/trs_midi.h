/* TRS (or 5-pin DIN) MIDI in and out on UART1 at 31250 baud. */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/* Gets each message piece as midi_parser gives it: a whole message, a
 * real-time byte, or up to 3 bytes of SysEx. Called from the TRS
 * receive task. */
typedef void (*trs_midi_rx_cb_t)(const uint8_t *bytes, int len, void *arg);

/* MIDI out: tip_gpio and ring_gpio drive the out jack's tip and ring.
 * One sends the data and the other is held high: the tip sends for Type A,
 * the ring for Type B. ring_gpio < 0 means the ring is wired to 3.3V, so
 * only Type A works. rx_gpio < 0 leaves MIDI in off. */
esp_err_t trs_midi_init(int tip_gpio, int ring_gpio, bool type_b, int rx_gpio,
                        trs_midi_rx_cb_t rx, void *rx_arg);

/* Queues one message piece for sending (running status applied when
 * CONFIG_HRT_TRS_RUNNING_STATUS is on). Blocks only if the UART's
 * transmit buffer is full. Call from one task only. */
void trs_midi_send(const uint8_t *bytes, int len);
