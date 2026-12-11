/* USB-MIDI 1.0 event packets: 4 bytes, a header (cable number in the high
 * nibble, Code Index Number in the low nibble) and up to 3 MIDI bytes.
 * Plain C with no ESP-IDF dependency, so it also builds in the host tests. */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define USB_MIDI_PACKET_SIZE 4

/* Number of MIDI bytes the packet carries, from its Code Index Number.
 * 0 for the reserved CINs 0x0 and 0x1, which also covers the all-zero
 * padding some devices put at the end of a transfer. */
int usb_midi_packet_len(uint8_t header);

/* Virtual cable number (0-15) of the packet. */
static inline uint8_t usb_midi_packet_cable(uint8_t header) { return header >> 4; }

/* Copies the MIDI bytes of one packet into out (room for 3) and returns
 * how many there are. SysEx arrives in pieces across several packets;
 * the pieces come out in order, ready to send byte for byte. */
int usb_midi_packet_decode(const uint8_t packet[USB_MIDI_PACKET_SIZE], uint8_t out[3]);

#ifdef __cplusplus
}
#endif
