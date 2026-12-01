.DEFAULT_GOAL := all

##############################################################################
# Build global options
# NOTE: Can be overridden externally.
#

# Compiler options here.
ifeq ($(USE_OPT),)
  USE_OPT = -Og -ggdb -fomit-frame-pointer -falign-functions=16 --specs=nano.specs
endif

# C specific options here (added to USE_OPT).
ifeq ($(USE_COPT),)
  USE_COPT =
endif

# C++ specific options here (added to USE_OPT).
ifeq ($(USE_CPPOPT),)
  USE_CPPOPT = -fno-rtti
endif

# Enable this if you want the linker to remove unused code and data.
ifeq ($(USE_LINK_GC),)
  USE_LINK_GC = yes
endif

# Linker extra options here.
ifeq ($(USE_LDOPT),)
  USE_LDOPT =
endif

# Enable this if you want link time optimizations (LTO).
ifeq ($(USE_LTO),)
  USE_LTO = yes
endif

# Enable this if you want to see the full log while compiling.
ifeq ($(USE_VERBOSE_COMPILE),)
  USE_VERBOSE_COMPILE = no
endif

# If enabled, this option makes the build process faster by not compiling
# modules not used in the current configuration.
ifeq ($(USE_SMART_BUILD),)
  USE_SMART_BUILD = yes
endif

#
# Build global options
##############################################################################

##############################################################################
# Architecture or project specific options
#

# Stack size to be allocated to the Cortex-M process stack. This stack is
# the stack used by the main() thread.
ifeq ($(USE_PROCESS_STACKSIZE),)
  USE_PROCESS_STACKSIZE = 0x800
endif

# Stack size to the allocated to the Cortex-M main/exceptions stack. This
# stack is used for processing interrupts and exceptions.
ifeq ($(USE_EXCEPTIONS_STACKSIZE),)
  USE_EXCEPTIONS_STACKSIZE = 0x400
endif

# Enables the use of FPU (no, softfp, hard).
ifeq ($(USE_FPU),)
  USE_FPU = no
endif

# FPU-related options.
ifeq ($(USE_FPU_OPT),)
  USE_FPU_OPT = -mfloat-abi=$(USE_FPU) -mfpu=fpv4-sp-d16
endif

#
# Architecture or project specific options
##############################################################################

##############################################################################
# Project, target, sources and paths
#

# Define project name here
PROJECT = ch

# Target settings.
MCU  = cortex-m4

# Imported source files and paths.
CHIBIOS  := ../../..
CONFDIR  := ./cfg/stm32g474re_nucleo64
BUILDDIR := ./build/stm32g474re_nucleo64
DEPDIR   := ./.dep/stm32g474re_nucleo64

# Required modules.
OOPSELECT := base referenced chprintf nullstreams
UTILSSELECT :=

# Licensing files.
include $(CHIBIOS)/os/license/license.mk
# Startup files.
include $(CHIBIOS)/os/common/startup/ARMCMx/compilers/GCC/mk/startup_stm32g4xx.mk
# Common files.
include $(CHIBIOS)/os/common/oop/oop.mk
include $(CHIBIOS)/os/common/utils/utils.mk
# XHAL files.
include $(CHIBIOS)/os/xhal/xhal.mk
include $(CHIBIOS)/os/xhal/ports/STM32/STM32G4xx/platform.mk
include $(CHIBIOS)/os/hal/boards/ST_NUCLEO64_G474RE/board.mk
# RTOS files (optional).
include $(CHIBIOS)/os/rt/rt.mk
include $(CHIBIOS)/os/common/ports/ARMv7-M-ALT/compilers/GCC/mk/port.mk
# SB files (optional).
include $(CHIBIOS)/os/sb/host/compilers/GCC/sbhost.mk
include $(CHIBIOS)/os/sb/vio/sbvio.mk
# VFS files (optional).
include $(CHIBIOS)/os/vfs/vfs.mk
# POSIX TTY over SIO files.
include $(CHIBIOS)/os/xhal/lib/complex/posix_tty-sio/hal_posix_tty_sio.mk
# MMC over SPI and FatFS files, the SD card is optional.
include $(CHIBIOS)/os/xhal/lib/complex/mmc-spi/hal_mmc_spi.mk
include $(CHIBIOS)/os/various/fatfs_bindings/fatfs.mk
# Auto-build files in ./source recursively.
include $(CHIBIOS)/tools/mk/autobuild.mk

# Define linker script file here
LDSCRIPT = ./ld/stm32g474re_nucleo64.ld

# C sources that can be compiled in ARM or THUMB mode depending on the global
# setting.
CSRC = $(ALLCSRC) \
       $(CONFDIR)/portab.c \
       main.c

# C++ sources that can be compiled in ARM or THUMB mode depending on the global
# setting.
CPPSRC = $(ALLCPPSRC)

# List ASM source files here.
ASMSRC = $(ALLASMSRC)

# List ASM with preprocessor source files here.
ASMXSRC = $(ALLXASMSRC)

# Inclusion directories.
INCDIR = $(CONFDIR) $(ALLINC)

# Define C warning options here.
CWARN = -Wall -Wextra -Wundef -Wstrict-prototypes -Wcast-align=strict

# Define C++ warning options here.
CPPWARN = -Wall -Wextra -Wundef

#
# Project, target, sources and paths
##############################################################################

##############################################################################
# Start of user section
#

# List all user C define here, like -D_DEBUG=1
UDEFS = -DOOP_USE_LEGACY

# Define ASM defines here
UADEFS =

# List all user directories here
UINCDIR =

# List the user directory to look for the libraries here
ULIBDIR =

# List all user libraries here
ULIBS =

# Release host for the sandbox benchmarks, "make BENCHMARK=yes": -O2 and
# the kernel state checker, checks and assertions disabled, built in
# separate directories. The sandbox images are not affected.
ifeq ($(BENCHMARK),yes)
  USE_OPT  := $(patsubst -Og,-O2,$(USE_OPT))
  BUILDDIR := $(BUILDDIR)-benchmark
  DEPDIR   := $(DEPDIR)-benchmark
  DBGDEFS  := -DCH_DBG_SYSTEM_STATE_CHECK=FALSE \
              -DCH_DBG_ENABLE_CHECKS=FALSE \
              -DCH_DBG_ENABLE_ASSERTS=FALSE
  UDEFS    += $(DBGDEFS)
  UADEFS   += $(DBGDEFS)
endif

# Single image of the host and of SB2, for the ST-LINK USB drive.
ADDITIONAL_OUTFILES = $(BUILDDIR)/demo.bin

#
# End of user section
##############################################################################

##############################################################################
# Common rules
#

RULESPATH = $(CHIBIOS)/os/common/startup/ARMCMx/compilers/GCC/mk
include $(RULESPATH)/arm-none-eabi.mk
include $(RULESPATH)/rules.mk

#
# Common rules
##############################################################################

##############################################################################
# Custom rules
#

# Sandbox image matching the SB2 flash and RAM slot of this target, it is
# built by its own project as part of the default goal. SB1 is a rambox
# loading its shell from /bin.
SB2_PROJECT := $(CHIBIOS)/demos/various/SB-CLIENT-FREERTOS
SB2_MAKE    := make/128k-08060000-16k-2001C000.make
SB2_BIN     := $(SB2_PROJECT)/build/$(basename $(notdir $(SB2_MAKE)))/sb.bin
SB2_BASE    := 0x08060000

# The sandbox project uses its own directories, also when the host ones
# are overridden on the command line.
SB_DIRS = CONFDIR=./cfg BUILDDIR=./build/$(basename $(notdir $(1)))        \
          DEPDIR=./.dep/$(basename $(notdir $(1)))

# The sandbox make always runs and leaves the image untouched when it is
# up to date, then make checks the image time again.
.PHONY: sandboxes FORCE
FORCE:

$(SB2_BIN): FORCE
	+$(MAKE) --no-print-directory -C $(SB2_PROJECT) -f $(SB2_MAKE)         \
	         $(call SB_DIRS,$(SB2_MAKE)) all

sandboxes: $(SB2_BIN)

all: sandboxes

# The sandbox project is cleaned together with the host.
.PHONY: clean-sandboxes
clean-sandboxes:
	+$(MAKE) --no-print-directory -C $(SB2_PROJECT) -f $(SB2_MAKE)         \
	         $(call SB_DIRS,$(SB2_MAKE)) clean

clean: clean-sandboxes

# Single image for drag-and-drop programming through the ST-LINK USB drive:
# the host image from the flash base, the SB2 image at its slot base, the
# gap filled with 0xFF. Only objcopy is used, so it works on any build host.
$(BUILDDIR)/demo.bin: $(BUILDDIR)/$(PROJECT).elf $(SB2_BIN)
	@echo Creating $@
	@$(BIN) --gap-fill 0xff --add-section .sb2_image=$(SB2_BIN)           \
	        --set-section-flags .sb2_image=alloc,load,readonly,data,contents \
	        --change-section-address .sb2_image=$(SB2_BASE) $< $@

# Explicitly rebuild the sandbox apps and generate the ROMFS in ./source,
# the host flash only holds a minimal /bin.
ROMFS_APPS := msh ls cat hello crash
include $(CHIBIOS)/tools/mk/romfs.mk

#
# Custom rules
##############################################################################
