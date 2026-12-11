# Host tests for the plain-C code in components/midi_core. Run: make -C test
CC ?= cc
CFLAGS += -std=c11 -Wall -Wextra -Werror -I../components/midi_core/include
BUILD := build

all: $(BUILD)/test_usb_midi_packet
	$(BUILD)/test_usb_midi_packet

$(BUILD)/test_usb_midi_packet: test_usb_midi_packet.c ../components/midi_core/usb_midi_packet.c ../components/midi_core/include/usb_midi_packet.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_usb_midi_packet.c ../components/midi_core/usb_midi_packet.c

clean:
	rm -rf $(BUILD)

.PHONY: all clean
