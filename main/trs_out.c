#include "trs_out.h"

#include "driver/uart.h"
#include "sdkconfig.h"
#include "midi_running_status.h"

#define TRS_UART        UART_NUM_1
#define MIDI_BAUD       31250
#define TX_BUFFER_BYTES 1024
#define RX_BUFFER_BYTES 256 /* unused, but the driver wants one bigger than the FIFO */

static midi_running_status_t s_rs;

esp_err_t trs_out_init(int tx_gpio)
{
    const uart_config_t cfg = {
        .baud_rate = MIDI_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(TRS_UART, RX_BUFFER_BYTES, TX_BUFFER_BYTES, 0, NULL, 0);
    if (err == ESP_OK) {
        err = uart_param_config(TRS_UART, &cfg);
    }
    if (err == ESP_OK) {
        err = uart_set_pin(TRS_UART, tx_gpio, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    }
    midi_running_status_reset(&s_rs);
    return err;
}

void trs_out_send(const uint8_t *bytes, int len)
{
#if CONFIG_HRT_TRS_RUNNING_STATUS
    uint8_t out[3];
    len = midi_running_status_filter(&s_rs, bytes, len, out);
    bytes = out;
#endif
    if (len > 0) {
        uart_write_bytes(TRS_UART, bytes, (size_t)len);
    }
}
