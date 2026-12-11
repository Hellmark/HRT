/* BLE-MIDI 1.0 packet decoder: turns the packets a central writes into
 * message pieces like the ones usb_midi_packet_decode gives: a whole
 * channel or system message, a real-time byte, or up to 3 bytes of SysEx
 * (the first piece starts with F0, the last ends with F7). Timestamps are
 * dropped; messages go out as soon as they arrive. Accepts running status
 * within and across packets and SysEx running over several packets.
 * Plain C with no ESP-IDF dependency. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ble_midi_dec_fn)(const uint8_t *bytes, int len, void *ctx);

typedef struct {
    uint8_t status;   /* running status; 0 = none */
    uint8_t data[2];
    uint8_t need;     /* data bytes the current status takes */
    uint8_t have;
    bool in_sysex;
    uint8_t sx[3];    /* SysEx bytes not yet handed on */
    uint8_t sx_len;
    ble_midi_dec_fn out;
    void *ctx;
} ble_midi_dec_t;

void ble_midi_dec_init(ble_midi_dec_t *dec, ble_midi_dec_fn out, void *ctx);

/* Forgets running status and any SysEx in progress (on disconnect). */
void ble_midi_dec_reset(ble_midi_dec_t *dec);

/* Decodes one packet (one characteristic write). A packet whose first
 * byte is not a header is ignored. */
void ble_midi_dec_packet(ble_midi_dec_t *dec, const uint8_t *pkt, int len);

#ifdef __cplusplus
}
#endif
