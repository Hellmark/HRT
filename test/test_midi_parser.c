#include <stdio.h>
#include <string.h>
#include "midi_parser.h"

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

/* Feeds the bytes one at a time, as a UART hands them over, then flushes. */
static void run(midi_parser_t *p, const char *name, const uint8_t *in, int len,
                const uint8_t *want, int want_len, int want_pieces)
{
    got_len = 0;
    pieces = 0;
    for (int i = 0; i < len; i++) {
        midi_parser_byte(p, in[i]);
    }
    midi_parser_flush(p);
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
    midi_parser_t p;
    midi_parser_init(&p, out, NULL);

#define B(...) (const uint8_t[]){__VA_ARGS__}, (int)sizeof((const uint8_t[]){__VA_ARGS__})
    run(&p, "note on", B(0x90, 60, 100), B(0x90, 60, 100), 1);
    run(&p, "running status", B(62, 100, 64, 0), B(0x90, 62, 100, 0x90, 64, 0), 2);
    run(&p, "running status after a pause", B(65, 90), B(0x90, 65, 90), 1);
    run(&p, "program change", B(0xC2, 7, 8), B(0xC2, 7, 0xC2, 8), 2);
    run(&p, "channel pressure", B(0xD0, 40, 41), B(0xD0, 40, 0xD0, 41), 2);
    run(&p, "pitch bend", B(0xE1, 0, 64), B(0xE1, 0, 64), 1);

    /* real time can land between a status byte and its data */
    run(&p, "clock inside note", B(0x90, 0xF8, 60, 0xF8, 100), B(0xF8, 0xF8, 0x90, 60, 100), 3);
    run(&p, "real time keeps running status", B(0xFE, 61, 1), B(0xFE, 0x90, 61, 1), 2);
    run(&p, "start stop", B(0xFA, 0xFC), B(0xFA, 0xFC), 2);

    run(&p, "song position", B(0xF2, 1, 2), B(0xF2, 1, 2), 1);
    run(&p, "system common ends running status", B(3, 4), NULL, 0, 0);
    run(&p, "song select", B(0xF3, 5), B(0xF3, 5), 1);
    run(&p, "MTC quarter frame", B(0xF1, 0x21), B(0xF1, 0x21), 1);
    run(&p, "tune request", B(0xF6), B(0xF6), 1);

    /* undefined bytes */
    run(&p, "undefined real time", B(0xB0, 7, 0xF9, 100, 0xFD), B(0xB0, 7, 100), 1);
    run(&p, "undefined system common", B(0xF4, 1, 2, 0xF5, 3), NULL, 0, 0);
    run(&p, "data with no status", B(1, 2, 3), NULL, 0, 0);
    run(&p, "status cuts a message short", B(0x90, 60, 0x80, 60, 0), B(0x80, 60, 0), 1);

    /* SysEx F0 7E 7F 06 01 F7: pieces of 3 */
    run(&p, "sysex", B(0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7), B(0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7), 2);
    run(&p, "sysex ends running status", B(1, 2), NULL, 0, 0);
    /* SysEx arriving bit by bit: each flush hands on what has come */
    run(&p, "sysex start", B(0xF0, 0x41), B(0xF0, 0x41), 1);
    run(&p, "sysex middle", B(0x10, 0x42, 0x12, 0x40), B(0x10, 0x42, 0x12, 0x40), 2);
    run(&p, "sysex end", B(0x00, 0xF7), B(0x00, 0xF7), 1);
    run(&p, "real time in sysex", B(0xF0, 1, 0xF8, 2, 0xF7), B(0xF0, 1, 0xF8, 2, 0xF7), 3);
    run(&p, "sysex cut short", B(0xF0, 1, 0x90, 60, 1), B(0xF0, 1, 0xF7, 0x90, 60, 1), 2);
    run(&p, "sysex cut by undefined", B(0xF0, 1, 2, 3, 0xF4, 4), B(0xF0, 1, 2, 3, 0xF7), 2);
    run(&p, "stray F7", B(0xF7), NULL, 0, 0);

    run(&p, "sysex open", B(0x90, 1, 1, 0xF0, 1), B(0x90, 1, 1, 0xF0, 1), 2);
    midi_parser_reset(&p);
    run(&p, "data after reset", B(2, 3, 0xF7), NULL, 0, 0);
#undef B

    printf(failures ? "%d failure(s)\n" : "all midi_parser tests passed\n", failures);
    return failures != 0;
}
