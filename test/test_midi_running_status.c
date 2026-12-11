#include <stdio.h>
#include <string.h>
#include "midi_running_status.h"

static int failures;
static midi_running_status_t rs;

static void step(const char *name, const uint8_t *in, int len, const uint8_t *want, int want_len)
{
    uint8_t out[3] = {0};
    int n = midi_running_status_filter(&rs, in, len, out);
    if (n != want_len || memcmp(out, want, (size_t)want_len) != 0) {
        printf("FAIL %s: got %d bytes\n", name, n);
        failures++;
    }
}

int main(void)
{
    midi_running_status_reset(&rs);
    step("first note on keeps status", (const uint8_t[]){0x90, 60, 100}, 3, (const uint8_t[]){0x90, 60, 100}, 3);
    step("second note on drops it", (const uint8_t[]){0x90, 64, 100}, 3, (const uint8_t[]){64, 100}, 2);
    step("real time passes", (const uint8_t[]){0xF8}, 1, (const uint8_t[]){0xF8}, 1);
    step("real time leaves status", (const uint8_t[]){0x90, 67, 100}, 3, (const uint8_t[]){67, 100}, 2);
    step("other channel sends status", (const uint8_t[]){0x91, 60, 100}, 3, (const uint8_t[]){0x91, 60, 100}, 3);
    step("note off is a new status", (const uint8_t[]){0x81, 60, 0}, 3, (const uint8_t[]){0x81, 60, 0}, 3);
    step("program change", (const uint8_t[]){0xC0, 5}, 2, (const uint8_t[]){0xC0, 5}, 2);
    step("program change repeated", (const uint8_t[]){0xC0, 6}, 2, (const uint8_t[]){6}, 1);
    step("sysex start", (const uint8_t[]){0xF0, 0x7E, 0x7F}, 3, (const uint8_t[]){0xF0, 0x7E, 0x7F}, 3);
    step("sysex end", (const uint8_t[]){0x06, 0x01, 0xF7}, 3, (const uint8_t[]){0x06, 0x01, 0xF7}, 3);
    step("status resent after sysex", (const uint8_t[]){0xC0, 7}, 2, (const uint8_t[]){0xC0, 7}, 2);
    step("song select", (const uint8_t[]){0xF3, 1}, 2, (const uint8_t[]){0xF3, 1}, 2);
    step("status resent after system common", (const uint8_t[]){0xC0, 8}, 2, (const uint8_t[]){0xC0, 8}, 2);
    midi_running_status_reset(&rs);
    step("status resent after reset", (const uint8_t[]){0xC0, 9}, 2, (const uint8_t[]){0xC0, 9}, 2);

    printf(failures ? "%d failure(s)\n" : "all midi_running_status tests passed\n", failures);
    return failures != 0;
}
