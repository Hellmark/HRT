#include "usb_midi_packet.h"

/* USB Device Class Definition for MIDI Devices 1.0, table 4-1. */
static const uint8_t cin_len[16] = {
    0, /* 0x0 reserved (misc function codes) */
    0, /* 0x1 reserved (cable events) */
    2, /* 0x2 two-byte System Common (MTC quarter frame, Song Select) */
    3, /* 0x3 three-byte System Common (Song Position Pointer) */
    3, /* 0x4 SysEx starts or continues */
    1, /* 0x5 single-byte System Common, or SysEx ends with 1 byte */
    2, /* 0x6 SysEx ends with 2 bytes */
    3, /* 0x7 SysEx ends with 3 bytes */
    3, /* 0x8 Note Off */
    3, /* 0x9 Note On */
    3, /* 0xA Poly Key Pressure */
    3, /* 0xB Control Change */
    2, /* 0xC Program Change */
    2, /* 0xD Channel Pressure */
    3, /* 0xE Pitch Bend */
    1, /* 0xF single byte (real time, or an unparsed byte) */
};

int usb_midi_packet_len(uint8_t header)
{
    return cin_len[header & 0x0F];
}

int usb_midi_packet_decode(const uint8_t packet[USB_MIDI_PACKET_SIZE], uint8_t out[3])
{
    int len = usb_midi_packet_len(packet[0]);
    for (int i = 0; i < len; i++) {
        out[i] = packet[1 + i];
    }
    return len;
}
