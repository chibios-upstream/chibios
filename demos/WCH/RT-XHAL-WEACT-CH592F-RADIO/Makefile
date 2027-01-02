# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
# Use the WeAct build rules with local configuration in cfg/.
MODE ?= adv
AES ?= hardware
ifeq ($(AES),software)
  ifeq ($(filter secure secure-soak keyboard,$(MODE)),)
    $(error AES=software requires MODE=secure, secure-soak or keyboard)
  endif
  AES_SRC := security/aes_soft.c
else ifeq ($(AES),hardware)
  AES_SRC := security/aes_ch592.c
else
  $(error AES must be hardware or software)
endif
SECURITY_COMMON := security/entropy.c security/provision.c security/provider.c security/p256/p256-m.c
SECURITY_BOARD := $(SECURITY_COMMON) $(AES_SRC) security/bonds.c security/flash_ch592.c security/fatal.c
CHIBIOS ?= ../../..
BLE_HOST_DIR ?= $(CHIBIOS)/os/various/ble
BLE_BIND_DIR ?= $(CHIBIOS)/os/xhal/lib/complex/ble_bindings
ALLINC += $(BLE_BIND_DIR)
ifneq ($(filter peripheral secure secure-soak keyboard,$(MODE)),)
  include $(BLE_BIND_DIR)/ble_xhal.mk
else ifneq ($(filter uart soak,$(MODE)),)
  include $(BLE_HOST_DIR)/ble.mk
  ALLCSRC += $(BLE_BIND_DIR)/ble_radio_xhal.c $(BLE_BIND_DIR)/ble_packet_xhal.c
else
  # The other modes only use the radio events of the binding.
  ALLCSRC += $(BLE_BIND_DIR)/ble_radio_xhal.c
endif
ifneq ($(filter adv bench secure-soak,$(MODE)),)
  # Report the time taken by the reply callback.
  override USE_COPT += -DBLE_EVENT_TIMING=1
endif
ifeq ($(BATTERY_TEST),1)
  ifneq ($(MODE),secure)
    $(error BATTERY_TEST requires MODE=secure)
  endif
  override USE_COPT += -DBLE_BATTERY_TEST=1
endif
ifneq ($(filter secure secure-soak keyboard,$(MODE)),)
  ifeq ($(MODE),secure-soak)
    override USE_COPT += -DSC_SOAK=1
  endif
  override USE_COPT += -DRADIO_NUS=1 -DNUS_GENERAL=1 -DNUS_SECURE=1 -DNUS_SOAK=0 -DRADIO_ECHO=0
  override USE_COPT += -Isecurity/p256 -DMBEDTLS_PSA_P256M_DRIVER_ENABLED
  ALLCSRC += ble_secure.c $(SECURITY_BOARD)
  ifeq ($(MODE),keyboard)
    override USE_COPT += -DBLE_KEYBOARD=1
    ALLCSRC += hid_app.c $(BLE_HOST_DIR)/ble_hid_keyboard.c
  else
    ALLCSRC += nus_att.c uart_app.c
  endif
else ifeq ($(MODE),peripheral)
  override USE_COPT += -DRADIO_NUS=1 -DNUS_GENERAL=1 -DNUS_SOAK=0 -DRADIO_ECHO=0
  ALLCSRC += nus_att.c uart_app.c
else ifeq ($(MODE),uart)
  override USE_COPT += -DRADIO_NUS=1 -DNUS_SOAK=0 -DRADIO_ECHO=0
  ALLCSRC += nus_att.c nus_link.c
else ifeq ($(MODE),soak)
  override USE_COPT += -DRADIO_NUS=1 -DNUS_SOAK=1 -DRADIO_ECHO=0
  ifeq ($(NUS_0DBM),1)
    override USE_COPT += -DNUS_0DBM=1
  endif
  ALLCSRC += nus_att.c nus_link.c
else ifeq ($(MODE),echo)
  override USE_COPT += -DRADIO_ECHO=1
else ifeq ($(MODE),bench)
  override USE_COPT += -DRADIO_ECHO=0 -DRADIO_BENCH=1
else ifeq ($(MODE),trial)
  override USE_COPT += -DRADIO_ECHO=0 -DRADIO_TRIAL=1
else ifeq ($(MODE),link)
  ALLINC += $(BLE_HOST_DIR)
  override USE_COPT += -DRADIO_ECHO=0 -DRADIO_LINK=1
else ifeq ($(MODE),adv)
  override USE_COPT += -DRADIO_ECHO=0
else
  $(error MODE must be adv, bench, trial, link, echo, uart, peripheral, keyboard, secure, secure-soak or soak)
endif

OUT ?= .
BASE := RT-XHAL-WEACT-CH592F
# Keep the scripted Battery fixture separate even when OUT is reused.
VARIANT := $(MODE)$(if $(filter 1,$(BATTERY_TEST)),-battery)$(if $(filter software,$(AES)),-soft)
override BUILDDIR := $(OUT)/build/$(VARIANT)
override DEPDIR := $(OUT)/.dep/$(VARIANT)
override PROJECT := radio
override LDSCRIPT := CH592-radio.ld
USE_PROCESS_STACKSIZE := $(if $(filter secure secure-soak keyboard,$(MODE)),0x1800,0x800)
include $(CHIBIOS)/demos/WCH/$(BASE)/Makefile

.PHONY: check-image
check-image: all
	python3 tests/check_image.py $(BUILDDIR) $(TRGT)
