#include <stdio.h>
#include <string.h>
#include "usb_midi_packet.h"

static int failures;

static void check(const char *name, const uint8_t pkt[4], const uint8_t *want, int want_len)
{
    uint8_t out[3] = {0};
    int len = usb_midi_packet_decode(pkt, out);
    if (len != want_len || memcmp(out, want, (size_t)want_len) != 0) {
        printf("FAIL %s: got %d bytes\n", name, len);
        failures++;
    }
}

int main(void)
{
    check("note on", (const uint8_t[]){0x09, 0x90, 60, 100}, (const uint8_t[]){0x90, 60, 100}, 3);
    check("note off", (const uint8_t[]){0x08, 0x80, 60, 0}, (const uint8_t[]){0x80, 60, 0}, 3);
    check("control change", (const uint8_t[]){0x0B, 0xB0, 1, 64}, (const uint8_t[]){0xB0, 1, 64}, 3);
    check("program change", (const uint8_t[]){0x0C, 0xC3, 5, 0}, (const uint8_t[]){0xC3, 5}, 2);
    check("channel pressure", (const uint8_t[]){0x0D, 0xD0, 90, 0}, (const uint8_t[]){0xD0, 90}, 2);
    check("pitch bend", (const uint8_t[]){0x0E, 0xE0, 0, 64}, (const uint8_t[]){0xE0, 0, 64}, 3);
    check("timing clock", (const uint8_t[]){0x0F, 0xF8, 0, 0}, (const uint8_t[]){0xF8}, 1);
    check("song select", (const uint8_t[]){0x02, 0xF3, 7, 0}, (const uint8_t[]){0xF3, 7}, 2);
    check("song position", (const uint8_t[]){0x03, 0xF2, 1, 2}, (const uint8_t[]){0xF2, 1, 2}, 3);
    check("tune request", (const uint8_t[]){0x05, 0xF6, 0, 0}, (const uint8_t[]){0xF6}, 1);
    check("padding", (const uint8_t[]){0x00, 0x00, 0x00, 0x00}, NULL, 0);
    check("cable event", (const uint8_t[]){0x01, 0x12, 0x34, 0x56}, NULL, 0);
    check("cable 1 note on", (const uint8_t[]){0x19, 0x91, 64, 1}, (const uint8_t[]){0x91, 64, 1}, 3);
    if (usb_midi_packet_cable(0x19) != 1) {
        printf("FAIL cable number\n");
        failures++;
    }

    /* F0 7E 7F 06 01 F7 (identity request) as USB packets: 04, 04, 06. */
    const uint8_t sysex[][4] = {{0x04, 0xF0, 0x7E, 0x7F}, {0x07, 0x06, 0x01, 0xF7}};
    const uint8_t sysex_want[] = {0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7};
    uint8_t got[8];
    int n = 0;
    for (int i = 0; i < 2; i++) {
        n += usb_midi_packet_decode(sysex[i], got + n);
    }
    if (n != 6 || memcmp(got, sysex_want, 6) != 0) {
        printf("FAIL sysex reassembly\n");
        failures++;
    }
    const uint8_t short_sysex[][4] = {{0x04, 0xF0, 0x43, 0x10}, {0x06, 0x4C, 0xF7, 0x00}};
    n = 0;
    for (int i = 0; i < 2; i++) {
        n += usb_midi_packet_decode(short_sysex[i], got + n);
    }
    if (n != 5 || got[4] != 0xF7) {
        printf("FAIL sysex ending in 2 bytes\n");
        failures++;
    }
    const uint8_t sysex_end1[4] = {0x05, 0xF7, 0, 0};
    if (usb_midi_packet_decode(sysex_end1, got) != 1 || got[0] != 0xF7) {
        printf("FAIL sysex ending in 1 byte\n");
        failures++;
    }

    printf(failures ? "%d failure(s)\n" : "all usb_midi_packet tests passed\n", failures);
    return failures != 0;
}
