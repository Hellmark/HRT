#include <stdio.h>
#include <string.h>
#include "ble_midi_enc.h"

static int failures;
static uint8_t pkts[8][BLE_MIDI_PACKET_MAX];
static int pkt_len[8];
static int npkts;

static void emit(const uint8_t *p, int len, void *ctx)
{
    (void)ctx;
    if (npkts < 8) {
        memcpy(pkts[npkts], p, (size_t)len);
        pkt_len[npkts] = len;
    }
    npkts++;
}

static void expect(const char *name, int idx, const uint8_t *want, int want_len)
{
    if (idx >= npkts || pkt_len[idx] != want_len || memcmp(pkts[idx], want, (size_t)want_len) != 0) {
        printf("FAIL %s: packet %d", name, idx);
        if (idx < npkts) {
            printf(" (%d bytes:", pkt_len[idx]);
            for (int i = 0; i < pkt_len[idx]; i++) {
                printf(" %02X", pkts[idx][i]);
            }
            printf(")");
        }
        printf("\n");
        failures++;
    }
}

static void expect_count(const char *name, int n)
{
    if (npkts != n) {
        printf("FAIL %s: %d packets, wanted %d\n", name, npkts, n);
        failures++;
    }
}

int main(void)
{
    ble_midi_enc_t enc;
    const uint32_t T = 0x1234; /* header 0x80|0x24 = A4, timestamp 0x80|0x34 = B4 */

    /* one note */
    ble_midi_enc_init(&enc, emit, NULL);
    npkts = 0;
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0x90, 60, 100}, 3);
    expect_count("nothing before flush", 0);
    ble_midi_enc_flush(&enc);
    expect("note on", 0, (const uint8_t[]){0xA4, 0xB4, 0x90, 60, 100}, 5);
    ble_midi_enc_flush(&enc);
    expect_count("empty flush sends nothing", 1);

    /* a chord in one packet */
    npkts = 0;
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0x90, 60, 100}, 3);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0x90, 64, 100}, 3);
    ble_midi_enc_add(&enc, T + 1, (const uint8_t[]){0x90, 67, 100}, 3);
    ble_midi_enc_flush(&enc);
    expect("chord", 0, (const uint8_t[]){0xA4, 0xB4, 0x90, 60, 100, 0xB4, 0x90, 64, 100, 0xB5, 0x90, 67, 100}, 13);

    /* five notes overflow 20 bytes: 1 + 4*4 = 17, the fifth starts a new packet */
    npkts = 0;
    for (int i = 0; i < 5; i++) {
        ble_midi_enc_add(&enc, T, (const uint8_t[]){0x80, (uint8_t)(60 + i), 0}, 3);
    }
    ble_midi_enc_flush(&enc);
    expect_count("overflow", 2);
    if (pkt_len[0] != 17 || pkt_len[1] != 5) {
        printf("FAIL overflow sizes %d %d\n", pkt_len[0], pkt_len[1]);
        failures++;
    }
    expect("overflow second", 1, (const uint8_t[]){0xA4, 0xB4, 0x80, 64, 0}, 5);

    /* program change and real time */
    npkts = 0;
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xC0, 5}, 2);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF8}, 1);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF3, 2}, 2);
    ble_midi_enc_flush(&enc);
    expect("short messages", 0, (const uint8_t[]){0xA4, 0xB4, 0xC0, 5, 0xB4, 0xF8, 0xB4, 0xF3, 2}, 9);

    /* SysEx: F0, 30 data bytes, F7 in USB pieces, 20-byte packets.
       Packet 1: header, ts, F0, 17 data = 20. Packet 2: header, 13 data, ts, F7 = 16. */
    npkts = 0;
    uint8_t data[30];
    for (int i = 0; i < 30; i++) {
        data[i] = (uint8_t)i;
    }
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF0, data[0], data[1]}, 3);
    for (int i = 2; i < 29; i += 3) {
        ble_midi_enc_add(&enc, T, &data[i], 3);
    }
    ble_midi_enc_add(&enc, T, (const uint8_t[]){data[29], 0xF7}, 2);
    ble_midi_enc_flush(&enc);
    expect_count("sysex packets", 2);
    uint8_t want1[20] = {0xA4, 0xB4, 0xF0};
    memcpy(want1 + 3, data, 17);
    expect("sysex first", 0, want1, 20);
    uint8_t want2[16] = {0xA4};
    memcpy(want2 + 1, data + 17, 13);
    want2[14] = 0xB4;
    want2[15] = 0xF7;
    expect("sysex continued", 1, want2, 16);

    /* real time inside SysEx gets its own timestamp; the data carries on */
    npkts = 0;
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF0, 1, 2}, 3);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF8}, 1);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){3, 0xF7}, 2);
    ble_midi_enc_flush(&enc);
    expect("real time in sysex", 0, (const uint8_t[]){0xA4, 0xB4, 0xF0, 1, 2, 0xB4, 0xF8, 3, 0xB4, 0xF7}, 10);

    /* reset drops a half-built packet and the SysEx state */
    npkts = 0;
    ble_midi_enc_add(&enc, T, (const uint8_t[]){0xF0, 1, 2}, 3);
    ble_midi_enc_reset(&enc);
    ble_midi_enc_add(&enc, T, (const uint8_t[]){3, 4, 5}, 3);
    ble_midi_enc_flush(&enc);
    expect_count("stray sysex data after reset", 0);

    /* a bigger MTU packs more; a smaller one sends what no longer fits */
    npkts = 0;
    ble_midi_enc_set_max(&enc, 100);
    for (int i = 0; i < 10; i++) {
        ble_midi_enc_add(&enc, T, (const uint8_t[]){0x90, (uint8_t)i, 1}, 3);
    }
    expect_count("big MTU holds 10 notes", 0);
    ble_midi_enc_set_max(&enc, 20);
    expect_count("shrinking sends the big packet", 1);
    if (pkt_len[0] != 41) {
        printf("FAIL big packet size %d\n", pkt_len[0]);
        failures++;
    }
    ble_midi_enc_set_max(&enc, 1);
    if (enc.max != BLE_MIDI_PACKET_MIN) {
        printf("FAIL max clamp\n");
        failures++;
    }

    /* timestamp wraps at 13 bits */
    npkts = 0;
    ble_midi_enc_add(&enc, 0x2000 + 0x85, (const uint8_t[]){0xF8}, 1);
    ble_midi_enc_flush(&enc);
    expect("13-bit wrap", 0, (const uint8_t[]){0x81, 0x85, 0xF8}, 3);

    printf(failures ? "%d failure(s)\n" : "all ble_midi_enc tests passed\n", failures);
    return failures != 0;
}
