# BLE subsystem build.

# Dependencies.
include $(CHIBIOS)/os/common/oop/oop.mk

# Required files.
ifndef BLESRC
  BLESRC := $(CHIBIOS)/os/xhal/lib/complex/ble/src/ble_controller_base.c
  ALLCSRC += $(BLESRC)
endif

# Required include directories
ifndef BLEINC
  BLEINC := $(CHIBIOS)/os/xhal/lib/complex/ble/include
  ALLINC += $(BLEINC)
endif
