#include "ble_midi_dec.h"

void ble_midi_dec_init(ble_midi_dec_t *dec, ble_midi_dec_fn out, void *ctx)
{
    dec->out = out;
    dec->ctx = ctx;
    ble_midi_dec_reset(dec);
}

void ble_midi_dec_reset(ble_midi_dec_t *dec)
{
    dec->status = 0;
    dec->need = 0;
    dec->have = 0;
    dec->in_sysex = false;
    dec->sx_len = 0;
}

static void sx_flush(ble_midi_dec_t *dec)
{
    if (dec->sx_len > 0) {
        dec->out(dec->sx, dec->sx_len, dec->ctx);
        dec->sx_len = 0;
    }
}

static void sx_put(ble_midi_dec_t *dec, uint8_t b)
{
    dec->sx[dec->sx_len++] = b;
    if (dec->sx_len == 3) {
        sx_flush(dec);
    }
}

/* A status byte other than F7 or real time while a SysEx is open: close
 * it, so nothing downstream is left waiting for an F7 that never comes. */
static void sx_abandon(ble_midi_dec_t *dec)
{
    if (dec->in_sysex) {
        sx_put(dec, 0xF7);
        sx_flush(dec);
        dec->in_sysex = false;
    }
}

static void emit_message(ble_midi_dec_t *dec)
{
    uint8_t msg[3] = {dec->status, dec->data[0], dec->data[1]};
    dec->out(msg, 1 + dec->need, dec->ctx);
    dec->have = 0;
    if (dec->status >= 0xF0) {
        dec->status = 0; /* system common does not run */
    }
}

static void status_byte(ble_midi_dec_t *dec, uint8_t b)
{
    if (b >= 0xF8) {
        sx_flush(dec); /* keep the order of what came before */
        dec->out(&b, 1, dec->ctx);
        return;
    }
    if (b == 0xF7) {
        if (dec->in_sysex) {
            sx_put(dec, 0xF7);
            sx_flush(dec);
            dec->in_sysex = false;
        }
        return;
    }
    sx_abandon(dec);
    dec->have = 0;
    if (b == 0xF0) {
        dec->status = 0;
        dec->in_sysex = true;
        sx_put(dec, 0xF0);
        return;
    }
    dec->status = b;
    if (b >= 0xF0) {
        dec->need = (b == 0xF2) ? 2 : (b == 0xF1 || b == 0xF3) ? 1 : 0;
    } else {
        uint8_t kind = b & 0xF0;
        dec->need = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
    }
    if (dec->need == 0) {
        emit_message(dec);
    }
}

static void data_byte(ble_midi_dec_t *dec, uint8_t b)
{
    if (dec->in_sysex) {
        sx_put(dec, b);
    } else if (dec->status) {
        dec->data[dec->have++] = b;
        if (dec->have == dec->need) {
            emit_message(dec);
        }
    }
    /* otherwise a data byte with no status: dropped */
}

void ble_midi_dec_packet(ble_midi_dec_t *dec, const uint8_t *pkt, int len)
{
    if (len < 2 || !(pkt[0] & 0x80)) {
        return;
    }
    bool after_timestamp = false;
    for (int i = 1; i < len; i++) {
        uint8_t b = pkt[i];
        if (after_timestamp) {
            after_timestamp = false;
            if (b & 0x80) {
                status_byte(dec, b);
            } else {
                data_byte(dec, b); /* running status after a timestamp */
            }
        } else if (b & 0x80) {
            after_timestamp = true;
        } else {
            data_byte(dec, b); /* running status, or SysEx carrying on */
        }
    }
    sx_flush(dec); /* don't sit on SysEx bytes until the next packet */
}
