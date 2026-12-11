/* HRT: Host, Relay, Transmit. A USB MIDI keyboard goes in; MIDI comes
 * out on TRS (and, later, BLE). The USB task only queues each message;
 * the router task sends it to the outputs, so a busy output never holds
 * up USB. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "trs_out.h"
#include "usb_midi_host.h"

#define MIDI_QUEUE_LEN       256
#define ROUTER_TASK_PRIORITY 7

static const char *TAG = "hrt";

typedef struct {
    uint8_t cable;
    uint8_t len;
    uint8_t bytes[3];
} midi_msg_t;

static QueueHandle_t s_queue;
static volatile uint32_t s_dropped;

static void on_usb_midi(uint8_t cable, const uint8_t *bytes, int len, void *arg)
{
    (void)arg;
    midi_msg_t m = {.cable = cable, .len = (uint8_t)len};
    for (int i = 0; i < len; i++) {
        m.bytes[i] = bytes[i];
    }
    if (xQueueSend(s_queue, &m, 0) != pdTRUE) {
        s_dropped++;
    }
}

static void router_task(void *arg)
{
    (void)arg;
    uint32_t dropped_reported = 0;
    midi_msg_t m;
    for (;;) {
        xQueueReceive(s_queue, &m, portMAX_DELAY);
        trs_out_send(m.bytes, m.len);
#if CONFIG_HRT_LOG_MIDI
        char hex[3 * 3 + 1];
        int n = 0;
        for (int i = 0; i < m.len; i++) {
            n += snprintf(hex + n, sizeof(hex) - n, "%02X ", m.bytes[i]);
        }
        ESP_LOGI(TAG, "cable %d: %s", m.cable, hex);
#endif
        if (s_dropped != dropped_reported) {
            dropped_reported = s_dropped;
            ESP_LOGW(TAG, "queue full: %lu message(s) dropped so far", (unsigned long)dropped_reported);
        }
    }
}

void app_main(void)
{
    s_queue = xQueueCreate(MIDI_QUEUE_LEN, sizeof(midi_msg_t));
    ESP_ERROR_CHECK(s_queue ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(trs_out_init(CONFIG_HRT_TRS_TX_GPIO));
    ESP_LOGI(TAG, "TRS MIDI out on GPIO%d", CONFIG_HRT_TRS_TX_GPIO);
    xTaskCreatePinnedToCore(router_task, "router", 3072, NULL, ROUTER_TASK_PRIORITY, NULL, 1);
    ESP_ERROR_CHECK(usb_midi_host_start(on_usb_midi, NULL));
}
