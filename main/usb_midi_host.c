#include "usb_midi_host.h"

#include <stdbool.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "usb_midi_packet.h"

#define MAX_DEVICES          4
#define CLIENT_EVENT_MSGS    8
#define HOST_TASK_PRIORITY   5
#define CLIENT_TASK_PRIORITY 6
#define USB_SUBCLASS_MIDI_STREAMING 0x03

static const char *TAG = "usb_midi";

typedef struct {
    uint8_t addr;               /* bus address; 0 = slot free */
    bool open_pending;
    bool close_pending;
    usb_device_handle_t dev;
    bool claimed;
    uint8_t iface;
    uint8_t ep_in;
    usb_transfer_t *xfer;
    bool xfer_busy;
} midi_dev_t;

static usb_host_client_handle_t s_client;
static midi_dev_t s_devs[MAX_DEVICES];
static usb_midi_host_rx_cb_t s_cb;
static void *s_cb_arg;

/* ---- transfers ---------------------------------------------------- */

static void in_xfer_cb(usb_transfer_t *xfer)
{
    midi_dev_t *d = xfer->context;
    d->xfer_busy = false;

    switch (xfer->status) {
    case USB_TRANSFER_STATUS_COMPLETED: {
        int n = xfer->actual_num_bytes - xfer->actual_num_bytes % USB_MIDI_PACKET_SIZE;
        for (int i = 0; i < n; i += USB_MIDI_PACKET_SIZE) {
            const uint8_t *pkt = xfer->data_buffer + i;
            uint8_t bytes[3];
            int len = usb_midi_packet_decode(pkt, bytes);
            if (len > 0 && s_cb) {
                s_cb(usb_midi_packet_cable(pkt[0]), bytes, len, s_cb_arg);
            }
        }
        break;
    }
    case USB_TRANSFER_STATUS_NO_DEVICE:
    case USB_TRANSFER_STATUS_CANCELED:
        return; /* the device is going away; the close path cleans up */
    default:
        ESP_LOGW(TAG, "IN transfer on address %d ended with status %d", d->addr, xfer->status);
        if (xfer->status == USB_TRANSFER_STATUS_STALL) {
            usb_host_endpoint_clear(d->dev, d->ep_in);
        }
        break;
    }

    if (!d->close_pending && usb_host_transfer_submit(xfer) == ESP_OK) {
        d->xfer_busy = true;
    }
}

/* ---- opening and closing devices ---------------------------------- */

static void log_product(midi_dev_t *d)
{
    usb_device_info_t info;
    if (usb_host_device_info(d->dev, &info) != ESP_OK || !info.str_desc_product) {
        return;
    }
    const usb_str_desc_t *s = info.str_desc_product;
    char name[64];
    int chars = (s->bLength - 2) / 2;
    int n = 0;
    for (int i = 0; i < chars && n < (int)sizeof(name) - 1; i++) {
        uint16_t c = s->wData[i];
        name[n++] = (c >= 0x20 && c < 0x7F) ? (char)c : '?';
    }
    name[n] = '\0';
    ESP_LOGI(TAG, "address %d: %s", d->addr, name);
}

/* Finds the first MIDI Streaming interface and its first IN endpoint
 * (bulk, or interrupt on a few odd devices). */
static bool find_midi_in(const usb_config_desc_t *cfg, uint8_t *iface, uint8_t *alt,
                         uint8_t *ep, uint16_t *mps)
{
    int offset = 0;
    const usb_standard_desc_t *desc = (const usb_standard_desc_t *)cfg;
    bool in_midi_iface = false;

    while ((desc = usb_parse_next_descriptor(desc, cfg->wTotalLength, &offset)) != NULL) {
        if (desc->bDescriptorType == USB_B_DESCRIPTOR_TYPE_INTERFACE) {
            const usb_intf_desc_t *intf = (const usb_intf_desc_t *)desc;
            in_midi_iface = intf->bInterfaceClass == USB_CLASS_AUDIO &&
                            intf->bInterfaceSubClass == USB_SUBCLASS_MIDI_STREAMING;
            if (in_midi_iface) {
                *iface = intf->bInterfaceNumber;
                *alt = intf->bAlternateSetting;
            }
        } else if (in_midi_iface && desc->bDescriptorType == USB_B_DESCRIPTOR_TYPE_ENDPOINT) {
            const usb_ep_desc_t *e = (const usb_ep_desc_t *)desc;
            usb_transfer_type_t type = USB_EP_DESC_GET_XFERTYPE(e);
            if (USB_EP_DESC_GET_EP_DIR(e) &&
                (type == USB_TRANSFER_TYPE_BULK || type == USB_TRANSFER_TYPE_INTR)) {
                *ep = e->bEndpointAddress;
                *mps = USB_EP_DESC_GET_MPS(e);
                return true;
            }
        }
    }
    return false;
}

static void close_dev(midi_dev_t *d)
{
    if (d->xfer_busy) {
        /* Cancel the outstanding read and let its callback run. */
        usb_host_endpoint_halt(d->dev, d->ep_in);
        usb_host_endpoint_flush(d->dev, d->ep_in);
        while (d->xfer_busy) {
            usb_host_client_handle_events(s_client, pdMS_TO_TICKS(10));
        }
    }
    if (d->claimed) {
        usb_host_interface_release(s_client, d->dev, d->iface);
    }
    if (d->xfer) {
        usb_host_transfer_free(d->xfer);
    }
    if (d->dev) {
        usb_host_device_close(s_client, d->dev);
    }
    memset(d, 0, sizeof(*d));
}

static void open_dev(midi_dev_t *d)
{
    if (usb_host_device_open(s_client, d->addr, &d->dev) != ESP_OK) {
        ESP_LOGW(TAG, "could not open device at address %d", d->addr);
        d->dev = NULL;
        close_dev(d);
        return;
    }

    const usb_config_desc_t *cfg;
    uint8_t alt = 0;
    uint16_t mps = 0;
    if (usb_host_get_active_config_descriptor(d->dev, &cfg) != ESP_OK ||
        !find_midi_in(cfg, &d->iface, &alt, &d->ep_in, &mps) || mps == 0) {
        ESP_LOGI(TAG, "address %d is not a MIDI device, ignoring it", d->addr);
        close_dev(d);
        return;
    }
    log_product(d);

    esp_err_t err = usb_host_interface_claim(s_client, d->dev, d->iface, alt);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "could not claim MIDI interface %d: %s", d->iface, esp_err_to_name(err));
        close_dev(d);
        return;
    }
    d->claimed = true;

    if (usb_host_transfer_alloc(mps, 0, &d->xfer) != ESP_OK) {
        ESP_LOGE(TAG, "out of memory for the IN transfer");
        close_dev(d);
        return;
    }
    d->xfer->device_handle = d->dev;
    d->xfer->bEndpointAddress = d->ep_in;
    d->xfer->callback = in_xfer_cb;
    d->xfer->context = d;
    d->xfer->num_bytes = mps;

    err = usb_host_transfer_submit(d->xfer);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "could not start reading: %s", esp_err_to_name(err));
        close_dev(d);
        return;
    }
    d->xfer_busy = true;
    ESP_LOGI(TAG, "address %d: listening on interface %d, endpoint 0x%02x (%d-byte packets)",
             d->addr, d->iface, d->ep_in, mps);
}

/* ---- client task -------------------------------------------------- */

static void client_event_cb(const usb_host_client_event_msg_t *msg, void *arg)
{
    (void)arg;
    switch (msg->event) {
    case USB_HOST_CLIENT_EVENT_NEW_DEV:
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (s_devs[i].addr == 0) {
                s_devs[i].addr = msg->new_dev.address;
                s_devs[i].open_pending = true;
                return;
            }
        }
        ESP_LOGW(TAG, "more than %d devices; ignoring address %d", MAX_DEVICES, msg->new_dev.address);
        break;
    case USB_HOST_CLIENT_EVENT_DEV_GONE:
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (s_devs[i].dev == msg->dev_gone.dev_hdl) {
                s_devs[i].close_pending = true;
                ESP_LOGI(TAG, "address %d unplugged", s_devs[i].addr);
            }
        }
        break;
    default:
        break;
    }
}

static void client_task(void *arg)
{
    const usb_host_client_config_t cfg = {
        .is_synchronous = false,
        .max_num_event_msg = CLIENT_EVENT_MSGS,
        .async = {
            .client_event_callback = client_event_cb,
            .callback_arg = NULL,
        },
    };
    ESP_ERROR_CHECK(usb_host_client_register(&cfg, &s_client));
    xTaskNotifyGive((TaskHandle_t)arg);

    for (;;) {
        usb_host_client_handle_events(s_client, portMAX_DELAY);
        for (int i = 0; i < MAX_DEVICES; i++) {
            midi_dev_t *d = &s_devs[i];
            if (d->close_pending) {
                close_dev(d);
            } else if (d->open_pending) {
                d->open_pending = false;
                open_dev(d);
            }
        }
    }
}

/* ---- host library task -------------------------------------------- */

static void host_task(void *arg)
{
    const usb_host_config_t cfg = {
        .skip_phy_setup = false,
        .intr_flags = ESP_INTR_FLAG_LOWMED,
        .peripheral_map = BIT0,
    };
    ESP_ERROR_CHECK(usb_host_install(&cfg));
    xTaskNotifyGive((TaskHandle_t)arg);

    for (;;) {
        uint32_t flags;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
    }
}

esp_err_t usb_midi_host_start(usb_midi_host_rx_cb_t cb, void *arg)
{
    s_cb = cb;
    s_cb_arg = arg;
    TaskHandle_t self = xTaskGetCurrentTaskHandle();

    if (xTaskCreatePinnedToCore(host_task, "usb_host", 4096, self, HOST_TASK_PRIORITY, NULL, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    if (xTaskCreatePinnedToCore(client_task, "usb_midi", 4096, self, CLIENT_TASK_PRIORITY, NULL, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    ESP_LOGI(TAG, "USB host ready; plug in a MIDI keyboard");
    return ESP_OK;
}
