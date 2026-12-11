/* HRT: Host, Relay, Transmit.
 *
 *   USB keyboard -> TRS out, BLE out
 *   BLE in       -> TRS out, USB keyboard
 *   TRS in       -> BLE out, USB keyboard
 *
 * Each source only puts its messages on one queue; the router task takes
 * them off and hands them to the outputs (see midi_router.h), so a busy
 * output never holds up a source. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "ble_midi.h"
#include "midi_router.h"
#include "panel.h"
#include "trs_midi.h"
#include "usb_midi_host.h"
#include "usb_midi_packet.h"

#if CONFIG_HRT_TRS_OUT_TYPE_B
#define TRS_OUT_TYPE_B true
#if CONFIG_HRT_TRS_RING_GPIO < 0
#error "Type B MIDI out needs the ring on a GPIO (HRT menu: TRS MIDI out: ring GPIO)"
#endif
#else
#define TRS_OUT_TYPE_B false
#endif

#define MIDI_QUEUE_LEN       256
#define ROUTER_TASK_PRIORITY 7
#define ROUTER_TICK_MS       100

static const char *TAG = "hrt";

static QueueHandle_t s_queue;
static volatile uint32_t s_dropped;

/* Router task only. */
static midi_router_t s_router;
static usb_midi_enc_t s_usb_enc;

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void enqueue(midi_src_t src, const uint8_t *bytes, int len)
{
    midi_msg_t m = {.src = (uint8_t)src, .len = (uint8_t)len};
    for (int i = 0; i < len && i < 3; i++) {
        m.bytes[i] = bytes[i];
    }
    if (xQueueSend(s_queue, &m, 0) != pdTRUE) {
        s_dropped++;
    }
}

static void on_usb_midi(uint8_t cable, const uint8_t *bytes, int len, void *arg)
{
    (void)cable;
    (void)arg;
    enqueue(MIDI_SRC_USB, bytes, len);
}

static void on_ble_midi(const uint8_t *bytes, int len, void *arg)
{
    (void)arg;
    enqueue(MIDI_SRC_BLE, bytes, len);
}

static void on_trs_midi(const uint8_t *bytes, int len, void *arg)
{
    (void)arg;
    enqueue(MIDI_SRC_TRS, bytes, len);
}

static void send_out(midi_out_t out, const uint8_t *bytes, int len, void *ctx)
{
    (void)ctx;
    switch (out) {
    case MIDI_OUT_TRS:
        trs_midi_send(bytes, len);
        break;
    case MIDI_OUT_BLE:
        ble_midi_send(bytes, len);
        break;
    case MIDI_OUT_USB: {
        uint8_t pkts[USB_MIDI_ENC_MAX_PACKETS][USB_MIDI_PACKET_SIZE];
        int n = usb_midi_enc_piece(&s_usb_enc, 0, bytes, len, pkts);
        if (n > 0) {
            usb_midi_host_send(&pkts[0][0], n);
        }
        break;
    }
    }
}

#if CONFIG_HRT_LOG_MIDI
static void log_msg(const midi_msg_t *m)
{
    static const char *names[] = {"usb", "ble", "trs"};
    char hex[3 * 3 + 1];
    int n = 0;
    for (int i = 0; i < m->len; i++) {
        n += snprintf(hex + n, sizeof(hex) - n, "%02X ", m->bytes[i]);
    }
    ESP_LOGI(TAG, "%s: %s", m->src < MIDI_SRC_COUNT ? names[m->src] : "?", hex);
}
#endif

static void router_task(void *arg)
{
    (void)arg;
    uint32_t dropped_reported = 0;
    uint32_t router_dropped_reported = 0;
    midi_msg_t m;
    for (;;) {
        if (xQueueReceive(s_queue, &m, pdMS_TO_TICKS(ROUTER_TICK_MS)) == pdTRUE) {
            midi_router_in(&s_router, &m, now_ms());
#if CONFIG_HRT_LOG_MIDI
            log_msg(&m);
#endif
            if (uxQueueMessagesWaiting(s_queue) == 0) {
                ble_midi_flush(); /* a chord that arrived together leaves together */
            }
        }
        midi_router_tick(&s_router, now_ms());

        if (s_dropped != dropped_reported) {
            dropped_reported = s_dropped;
            ESP_LOGW(TAG, "queue full: %lu message(s) dropped so far", (unsigned long)dropped_reported);
        }
        if (s_router.dropped != router_dropped_reported) {
            router_dropped_reported = s_router.dropped;
            ESP_LOGW(TAG, "held back during a SysEx and lost: %lu message(s) so far",
                     (unsigned long)router_dropped_reported);
        }
    }
}

static void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    nvs_init();
    s_queue = xQueueCreate(MIDI_QUEUE_LEN, sizeof(midi_msg_t));
    ESP_ERROR_CHECK(s_queue ? ESP_OK : ESP_ERR_NO_MEM);
    midi_router_init(&s_router, send_out, NULL);
    usb_midi_enc_reset(&s_usb_enc);

    ESP_ERROR_CHECK(ble_midi_init(CONFIG_HRT_BLE_NAME, on_ble_midi, NULL));
    ESP_ERROR_CHECK(panel_start());
    xTaskCreatePinnedToCore(router_task, "router", 4096, NULL, ROUTER_TASK_PRIORITY, NULL, 1);
    ESP_ERROR_CHECK(trs_midi_init(CONFIG_HRT_TRS_TIP_GPIO, CONFIG_HRT_TRS_RING_GPIO, TRS_OUT_TYPE_B,
                                  CONFIG_HRT_TRS_RX_GPIO, on_trs_midi, NULL));
    ESP_LOGI(TAG, "TRS MIDI out: Type %s, tip GPIO%d, ring %s", TRS_OUT_TYPE_B ? "B" : "A",
             CONFIG_HRT_TRS_TIP_GPIO, CONFIG_HRT_TRS_RING_GPIO >= 0 ? "on a GPIO" : "on 3.3V");
    if (CONFIG_HRT_TRS_RX_GPIO >= 0) {
        ESP_LOGI(TAG, "TRS MIDI in: GPIO%d", CONFIG_HRT_TRS_RX_GPIO);
    } else {
        ESP_LOGI(TAG, "TRS MIDI in: off");
    }
    ESP_ERROR_CHECK(usb_midi_host_start(on_usb_midi, NULL));
}
