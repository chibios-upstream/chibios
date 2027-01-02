# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
# BLE binding for the XHAL Bluetooth LE radio class.
BLE_BIND_DIR ?= $(CHIBIOS)/os/xhal/lib/complex/ble_bindings
BLE_HOST_DIR ?= $(CHIBIOS)/os/various/ble
include $(BLE_HOST_DIR)/ble.mk
ALLCSRC += $(BLE_BIND_DIR)/ble_radio_xhal.c $(BLE_BIND_DIR)/ble_packet_xhal.c \
           $(BLE_BIND_DIR)/ble_peripheral_xhal.c $(BLE_BIND_DIR)/ble_owner_xhal.c
ALLINC += $(BLE_BIND_DIR)
