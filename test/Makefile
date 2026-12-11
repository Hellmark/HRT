# Host tests for the plain-C code in components/midi_core. Run: make -C test
CC ?= cc
CFLAGS += -std=c11 -Wall -Wextra -Werror -I../components/midi_core/include
CORE := ../components/midi_core
BUILD := build
TESTS := test_usb_midi_packet test_midi_running_status

all: $(addprefix $(BUILD)/,$(TESTS))
	@for t in $(TESTS); do $(BUILD)/$$t || exit 1; done

$(BUILD)/test_usb_midi_packet: test_usb_midi_packet.c $(CORE)/usb_midi_packet.c $(CORE)/include/usb_midi_packet.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_usb_midi_packet.c $(CORE)/usb_midi_packet.c

$(BUILD)/test_midi_running_status: test_midi_running_status.c $(CORE)/midi_running_status.c $(CORE)/include/midi_running_status.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_midi_running_status.c $(CORE)/midi_running_status.c

clean:
	rm -rf $(BUILD)

.PHONY: all clean
