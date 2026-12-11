#include <stdio.h>
#include <string.h>
#include "ble_midi_dec.h"

static int failures;
static uint8_t got[64];
static int got_len;
static int pieces;

static void out(const uint8_t *b, int len, void *ctx)
{
    (void)ctx;
    memcpy(got + got_len, b, (size_t)len);
    got_len += len;
    pieces++;
}

static void run(ble_midi_dec_t *dec, const char *name, const uint8_t *pkt, int len,
                const uint8_t *want, int want_len, int want_pieces)
{
    got_len = 0;
    pieces = 0;
    ble_midi_dec_packet(dec, pkt, len);
    if (got_len != want_len || memcmp(got, want, (size_t)want_len) != 0 ||
        (want_pieces >= 0 && pieces != want_pieces)) {
        printf("FAIL %s: %d bytes in %d pieces:", name, got_len, pieces);
        for (int i = 0; i < got_len; i++) {
            printf(" %02X", got[i]);
        }
        printf("\n");
        failures++;
    }
}

int main(void)
{
    ble_midi_dec_t d;
    ble_midi_dec_init(&d, out, NULL);

#define P(...) (const uint8_t[]){__VA_ARGS__}, (int)sizeof((const uint8_t[]){__VA_ARGS__})
    run(&d, "note on", P(0xA4, 0xB4, 0x90, 60, 100), P(0x90, 60, 100), 1);
    run(&d, "chord with timestamps", P(0xA4, 0xB4, 0x90, 60, 100, 0xB5, 0x90, 64, 100),
        P(0x90, 60, 100, 0x90, 64, 100), 2);
    run(&d, "running status with timestamp", P(0xA4, 0xB4, 0x90, 60, 100, 0xB5, 64, 100),
        P(0x90, 60, 100, 0x90, 64, 100), 2);
    run(&d, "running status without timestamp", P(0xA4, 0xB4, 0x90, 60, 100, 64, 100),
        P(0x90, 60, 100, 0x90, 64, 100), 2);
    run(&d, "running status across packets", P(0xA4, 0xB4, 67, 100), P(0x90, 67, 100), 1);
    run(&d, "program change", P(0x80, 0x80, 0xC1, 5, 0x81, 6), P(0xC1, 5, 0xC1, 6), 2);
    run(&d, "real time", P(0x80, 0x80, 0xF8), P(0xF8), 1);
    run(&d, "song position", P(0x80, 0x80, 0xF2, 1, 2), P(0xF2, 1, 2), 1);
    run(&d, "tune request", P(0x80, 0x80, 0xF6), P(0xF6), 1);
    run(&d, "system common ends running status", P(0x80, 0x80, 1, 2), NULL, 0, 0);
    run(&d, "not a packet", P(0x12, 0x80, 0x90, 1, 2), NULL, 0, 0);
    run(&d, "too short", P(0x80), NULL, 0, 0);

    /* SysEx F0 7E 7F 06 01 F7 in one packet: pieces of 3 */
    run(&d, "sysex one packet", P(0x80, 0x80, 0xF0, 0x7E, 0x7F, 0x06, 0x01, 0x80, 0xF7),
        P(0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7), 2);
    /* SysEx over two packets: the second carries on with no timestamp */
    run(&d, "sysex first packet", P(0x80, 0x80, 0xF0, 1, 2, 3, 4), P(0xF0, 1, 2, 3, 4), 2);
    run(&d, "sysex continued", P(0x80, 5, 6, 0x81, 0xF7), P(5, 6, 0xF7), 1);
    /* real time inside SysEx: the bytes before it go first */
    run(&d, "real time in sysex", P(0x80, 0x80, 0xF0, 1, 0x80, 0xF8, 2, 0x80, 0xF7),
        P(0xF0, 1, 0xF8, 2, 0xF7), 3);
    /* a status byte in the middle of SysEx closes it */
    run(&d, "sysex abandoned", P(0x80, 0x80, 0xF0, 1, 0x80, 0x90, 60, 1),
        P(0xF0, 1, 0xF7, 0x90, 60, 1), 2);
    /* reset drops a SysEx in progress */
    run(&d, "sysex open", P(0x80, 0x80, 0xF0, 1), P(0xF0, 1), 1);
    ble_midi_dec_reset(&d);
    run(&d, "data after reset", P(0x80, 2, 3), NULL, 0, 0);
    /* a stray F7 does nothing */
    run(&d, "stray F7", P(0x80, 0x80, 0xF7), NULL, 0, 0);
#undef P

    printf(failures ? "%d failure(s)\n" : "all ble_midi_dec tests passed\n", failures);
    return failures != 0;
}
