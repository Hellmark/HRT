#include <stdio.h>
#include <string.h>
#include "midi_router.h"

static int failures;
static char log_buf[1024];

static void send(midi_out_t out, const uint8_t *b, int len, void *ctx)
{
    (void)ctx;
    static const char *names[] = {"T", "B", "U"};
    char tmp[32];
    int n = snprintf(tmp, sizeof tmp, "%s:", names[out]);
    for (int i = 0; i < len; i++) {
        n += snprintf(tmp + n, sizeof tmp - (size_t)n, "%02X", b[i]);
    }
    snprintf(tmp + n, sizeof tmp - (size_t)n, " ");
    strncat(log_buf, tmp, sizeof log_buf - strlen(log_buf) - 1);
}

static void in(midi_router_t *r, midi_src_t src, uint32_t ms, const uint8_t *b, int len)
{
    midi_msg_t m = {.src = (uint8_t)src, .len = (uint8_t)len};
    memcpy(m.bytes, b, (size_t)len);
    midi_router_in(r, &m, ms);
}

static void expect(const char *name, const char *want)
{
    if (strcmp(log_buf, want) != 0) {
        printf("FAIL %s:\n  got  \"%s\"\n  want \"%s\"\n", name, log_buf, want);
        failures++;
    }
    log_buf[0] = '\0';
}

#define B(...) (const uint8_t[]){__VA_ARGS__}, (int)sizeof((const uint8_t[]){__VA_ARGS__})

int main(void)
{
    midi_router_t r;
    midi_router_init(&r, send, NULL);

    in(&r, MIDI_SRC_USB, 0, B(0x90, 60, 100));
    expect("usb goes to trs and ble", "T:903C64 B:903C64 ");
    in(&r, MIDI_SRC_BLE, 0, B(0x91, 60, 100));
    expect("ble goes to trs and usb", "T:913C64 U:913C64 ");
    in(&r, MIDI_SRC_TRS, 0, B(0x92, 60, 100));
    expect("trs goes to ble and usb", "B:923C64 U:923C64 ");

    /* BLE opens a SysEx; USB notes wait until it ends; real time doesn't */
    in(&r, MIDI_SRC_BLE, 10, B(0xF0, 0x43, 0x10));
    in(&r, MIDI_SRC_USB, 11, B(0x90, 62, 1));
    in(&r, MIDI_SRC_USB, 12, B(0xF8));
    in(&r, MIDI_SRC_BLE, 13, B(0x4C, 0x00));
    in(&r, MIDI_SRC_USB, 14, B(0x80, 62, 0));
    in(&r, MIDI_SRC_BLE, 15, B(0x01, 0xF7));
    expect("sysex holds the others",
           "T:F04310 U:F04310 T:F8 B:F8 T:4C00 U:4C00 T:01F7 U:01F7 T:903E01 B:903E01 T:803E00 B:803E00 ");

    /* the owner's own notes are not held */
    in(&r, MIDI_SRC_BLE, 20, B(0xF0, 1, 2));
    in(&r, MIDI_SRC_BLE, 21, B(0xF7));
    in(&r, MIDI_SRC_USB, 22, B(0x90, 1, 1));
    expect("sysex ending in a lone F7", "T:F00102 U:F00102 T:F7 U:F7 T:900101 B:900101 ");

    /* a status byte from the owner ends its SysEx */
    in(&r, MIDI_SRC_BLE, 30, B(0xF0, 1, 2));
    in(&r, MIDI_SRC_USB, 31, B(0x90, 2, 2));
    in(&r, MIDI_SRC_BLE, 32, B(0x91, 3, 3));
    expect("status ends sysex", "T:F00102 U:F00102 T:910303 U:910303 T:900202 B:900202 ");

    /* a whole SysEx in one piece holds nothing */
    in(&r, MIDI_SRC_TRS, 40, B(0xF0, 0x7E, 0xF7));
    in(&r, MIDI_SRC_USB, 41, B(0x90, 4, 4));
    expect("short sysex", "B:F07EF7 U:F07EF7 T:900404 B:900404 ");

    /* a held message that opens its own SysEx keeps the rest waiting */
    in(&r, MIDI_SRC_BLE, 50, B(0xF0, 1, 2));
    in(&r, MIDI_SRC_USB, 51, B(0xF0, 9, 9));
    in(&r, MIDI_SRC_TRS, 52, B(0x90, 5, 5));
    in(&r, MIDI_SRC_BLE, 53, B(0xF7));
    expect("chained sysex, part 1", "T:F00102 U:F00102 T:F7 U:F7 T:F00909 B:F00909 ");
    in(&r, MIDI_SRC_USB, 54, B(0xF7));
    expect("chained sysex, part 2", "T:F7 B:F7 B:900505 U:900505 ");

    /* a source that goes quiet mid-SysEx loses its hold */
    in(&r, MIDI_SRC_BLE, 100, B(0xF0, 1, 2));
    in(&r, MIDI_SRC_USB, 101, B(0x90, 6, 6));
    midi_router_tick(&r, 100 + MIDI_ROUTER_SYSEX_TIMEOUT_MS - 1);
    expect("still held before the timeout", "T:F00102 U:F00102 ");
    midi_router_tick(&r, 100 + MIDI_ROUTER_SYSEX_TIMEOUT_MS);
    expect("released at the timeout", "T:900606 B:900606 ");

    /* the hold queue drops what doesn't fit, and counts it */
    in(&r, MIDI_SRC_BLE, 200, B(0xF0, 1, 2));
    for (int i = 0; i < MIDI_ROUTER_HOLD_MAX + 3; i++) {
        in(&r, MIDI_SRC_USB, 201, B(0xA0, 1, 1));
    }
    if (r.dropped != 3 || r.held_count != MIDI_ROUTER_HOLD_MAX) {
        printf("FAIL hold queue: dropped %u, held %d\n", (unsigned)r.dropped, r.held_count);
        failures++;
    }
    log_buf[0] = '\0';
    in(&r, MIDI_SRC_BLE, 202, B(0xF7));
    if (r.held_count != 0) {
        printf("FAIL hold queue not emptied\n");
        failures++;
    }

    printf(failures ? "%d failure(s)\n" : "all midi_router tests passed\n", failures);
    return failures != 0;
}
