# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Eric Molitor
# The local cfg/ belongs to CH572. Share the application with the CH592 demo,
# including the portable host bindings.
CHIBIOS := ../../..
DEMO := $(CHIBIOS)/demos/WCH/RT-XHAL-WEACT-CH592F-RADIO
SEC := $(DEMO)/security
MODE ?= secure
AES ?= software
CHIP ?= CH572D
# Both CH570D profiles use the software block provider exclusively.
ifeq ($(CHIP),CH570D)
  ifneq ($(AES),software)
    $(error CHIP=CH570D requires AES=software)
  endif
  # The port refuses the radio of a part without specified Bluetooth support.
  override USE_COPT += -DCH5_CH570D_RADIO_EXPERIMENT
endif
ifeq ($(AES),software)
  AES_SRC := $(SEC)/aes_soft.c
  # Reserve space for the SRAM AES code on the 12 KiB device. The longest path
  # of the call graph needs 1648 bytes and an interrupt with a context switch
  # 144 more.
  USE_PROCESS_STACKSIZE := 0x800
else ifeq ($(AES),hardware)
  AES_SRC := $(SEC)/aes_ch592.c
  USE_PROCESS_STACKSIZE := 0xA00
  override USE_COPT += -DDEMO_CH572_HW_AES=1
else
  $(error AES must be hardware or software)
endif
ALLINC += $(DEMO) $(SEC)/p256
include $(CHIBIOS)/os/xhal/lib/complex/ble_bindings/ble_xhal.mk
override USE_COPT += -DDEMO_CH572=1 -DMBEDTLS_PSA_P256M_DRIVER_ENABLED
override USE_COPT += -DRADIO_NUS=1 -DNUS_GENERAL=1 -DNUS_SECURE=1 -DNUS_SOAK=0 -DRADIO_ECHO=0
MAIN_SRC := $(DEMO)/main.c
ALLCSRC += $(DEMO)/ble_secure.c \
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
ifeq ($(CHIP),CH570D)
  VARIANT := ch570d-$(VARIANT)
endif
override PROJECT := radio
override BUILDDIR := $(OUT)/build/$(VARIANT)
override DEPDIR := $(OUT)/.dep/$(VARIANT)
override LDSCRIPT := CH572D-radio.ld
# Enable V3C ROM_LOOP_ACC at reset. Keep the CH57x 0x25 settings, including
# interrupt remapping, unchanged across radio initialization and operation.
DADEFS += -DCRT0_CORECFGR_INIT=0x2D
USE_OPT := -Os -ggdb -fomit-frame-pointer
USE_EXCEPTIONS_STACKSIZE := 0x200
include $(CHIBIOS)/demos/WCH/RT-XHAL-CH572D/Makefile

.PHONY: check-image
check-image: all
	python3 $(DEMO)/tests/check_image.py $(BUILDDIR) $(TRGT) $(CHIP)
