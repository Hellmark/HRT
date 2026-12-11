/* HRT: Host, Relay, Transmit. A USB MIDI keyboard goes in; MIDI comes
 * out on TRS and BLE. This first step only logs what the keyboard sends. */
#include <stdio.h>
#include "esp_log.h"
#include "usb_midi_host.h"

static const char *TAG = "hrt";

static void on_midi(uint8_t cable, const uint8_t *bytes, int len, void *arg)
{
    (void)arg;
    char hex[3 * 3 + 1];
    int n = 0;
    for (int i = 0; i < len; i++) {
        n += snprintf(hex + n, sizeof(hex) - n, "%02X ", bytes[i]);
    }
    ESP_LOGI(TAG, "cable %d: %s", cable, hex);
}

void app_main(void)
{
    ESP_ERROR_CHECK(usb_midi_host_start(on_midi, NULL));
}
