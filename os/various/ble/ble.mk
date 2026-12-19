# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
# Kernel-independent BLE host.
BLE_HOST_DIR ?= $(CHIBIOS)/os/various/ble
BLE_HOST_SRC := $(BLE_HOST_DIR)/ble_gatt.c $(BLE_HOST_DIR)/ble_l2cap.c \
                $(BLE_HOST_DIR)/ble_gap.c $(BLE_HOST_DIR)/ble_smp.c $(BLE_HOST_DIR)/ble_channels.c
BLE_CONTROLLER_SRC := $(BLE_HOST_DIR)/ble_ll.c $(BLE_HOST_DIR)/ble_ll_crypto.c \
                      $(BLE_HOST_DIR)/ble_crypto.c $(BLE_HOST_DIR)/ble_controller.c
ALLCSRC += $(BLE_HOST_SRC) $(BLE_CONTROLLER_SRC)
ALLINC += $(BLE_HOST_DIR)
