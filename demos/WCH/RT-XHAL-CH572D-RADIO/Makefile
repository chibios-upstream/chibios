# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
# The local cfg/ belongs to CH572. Share the application and radio state
# machine with the CH592 demo, including the portable host bindings.
CHIBIOS := ../../..
DEMO := $(CHIBIOS)/demos/WCH/RT-XHAL-WEACT-CH592F-RADIO
SEC := $(DEMO)/security
MODE ?= secure
AES ?= software
ifeq ($(AES),software)
  AES_SRC := $(SEC)/aes_soft.c
else ifeq ($(AES),hardware)
  AES_SRC := $(SEC)/aes_ch592.c
  override USE_COPT += -DDEMO_CH572_HW_AES=1
else
  $(error AES must be hardware or software)
endif
ALLINC += $(DEMO) $(SEC)/p256
include $(CHIBIOS)/os/xhal/lib/complex/ble_bindings/ble_xhal.mk
override USE_COPT += -DDEMO_CH572=1 -DMBEDTLS_PSA_P256M_DRIVER_ENABLED
override USE_COPT += -DRADIO_NUS=1 -DNUS_GENERAL=1 -DNUS_SECURE=1 -DNUS_SOAK=0 -DRADIO_ECHO=0
MAIN_SRC := $(DEMO)/main.c
ALLCSRC += $(DEMO)/radio.c $(DEMO)/radio_lld.c $(DEMO)/ble_secure.c \
           $(SEC)/entropy.c $(SEC)/provision.c $(SEC)/provider.c $(SEC)/p256/p256-m.c \
           $(AES_SRC) $(SEC)/bonds.c $(SEC)/flash_ch592.c $(SEC)/fatal.c
ifeq ($(MODE),keyboard)
  ALLCSRC += $(DEMO)/hid_app.c $(BLE_HOST_DIR)/ble_hid_keyboard.c
  override USE_COPT += -DBLE_KEYBOARD=1
else ifeq ($(MODE),secure)
  ALLCSRC += $(DEMO)/nus_att.c $(DEMO)/uart_app.c
else
  $(error Select MODE=keyboard or MODE=secure)
endif
ifeq ($(BATTERY_TEST),1)
  ifneq ($(MODE),secure)
    $(error BATTERY_TEST requires MODE=secure)
  endif
  override USE_COPT += -DBLE_BATTERY_TEST=1
endif

OUT ?= .
VARIANT := $(MODE)$(if $(filter 1,$(BATTERY_TEST)),-battery)$(if $(filter software,$(AES)),-soft)
override PROJECT := radio
override BUILDDIR := $(OUT)/build/$(VARIANT)
override DEPDIR := $(OUT)/.dep/$(VARIANT)
override LDSCRIPT := CH572D-radio.ld
USE_OPT := -Os -ggdb -fomit-frame-pointer
USE_PROCESS_STACKSIZE := 0xB00
USE_EXCEPTIONS_STACKSIZE := 0x200
include $(CHIBIOS)/demos/WCH/RT-XHAL-CH572D/Makefile

# Keep AUTO reply selection independent of flash jump tables.
$(OBJDIR)/radio_lld.o: CFLAGS += -fno-jump-tables

.PHONY: check-image
check-image: all
	python3 $(DEMO)/tests/check_image.py $(BUILDDIR) $(TRGT) CH572D
