# Host test of the link layer core.

BLE       = $(CHIBIOS)/os/various/ble
TESTSRC   = main.c support.c test_access.c test_channel.c test_connect.c \
            test_control.c test_event.c test_sequence.c $(BLE)/ble_ll.c
TESTHDR   = support.h $(BLE)/ble_ll.h $(BLE)/ble_bytes.h
TESTFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -pedantic

.PHONY: check

check: $(BUILDDIR)/ll
	$(BUILDDIR)/ll

$(BUILDDIR)/ll: $(TESTSRC) $(TESTHDR)
	$(CC) $(TESTFLAGS) -I$(BLE) $(TESTSRC) -o $@
