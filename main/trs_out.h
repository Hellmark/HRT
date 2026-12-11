/* TRS (or 5-pin DIN) MIDI out: UART1 at 31250 baud, TX only. */
#pragma once

#include <stdint.h>
#include "esp_err.h"

esp_err_t trs_out_init(int tx_gpio);

/* Queues one message piece for sending (running status applied when
 * CONFIG_HRT_TRS_RUNNING_STATUS is on). Blocks only if the UART's
 * transmit buffer is full. Call from one task only. */
void trs_out_send(const uint8_t *bytes, int len);
