# Host test of the cryptography of the BLE stack.

BLE       = $(CHIBIOS)/os/various/ble
TESTSRC   = main.c $(BLE)/ble_aes.c $(BLE)/ble_ccm.c $(BLE)/ble_drbg.c
TESTHDR   = $(BLE)/ble_aes.h $(BLE)/ble_bytes.h $(BLE)/ble_ccm.h \
            $(BLE)/ble_drbg.h
TESTFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -pedantic

.PHONY: check

check: $(BUILDDIR)/crypto
	$(BUILDDIR)/crypto

$(BUILDDIR)/crypto: $(TESTSRC) $(TESTHDR)
	$(CC) $(TESTFLAGS) -I$(BLE) $(TESTSRC) -o $@
