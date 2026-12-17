# List of the ChibiOS generic CH592 RISC-V QingKe startup files.

STARTUPSRC =

STARTUPASM = $(CHIBIOS)/os/common/startup/RISCV-QINGKE/compilers/GCC/crt0_qingke.S \
             $(CHIBIOS)/os/common/startup/RISCV-QINGKE/compilers/GCC/vectors_qingke.S

STARTUPINC = $(CHIBIOS)/os/common/portability/GCC \
             $(CHIBIOS)/os/common/startup/RISCV-QINGKE/compilers/GCC \
             $(CHIBIOS)/os/common/startup/RISCV-QINGKE/devices/CH592 \
             $(CHIBIOS)/os/common/ports/RISCV-common/include

STARTUPLD  = $(CHIBIOS)/os/common/startup/RISCV-QINGKE/compilers/GCC/ld

# Split word-aligned executable SRAM and initialized data into distinct
# ELF segments. The CH592 has no MMU or 4 KiB page constraint.
ifneq ($(strip $(USE_LDOPT)),)
  override USE_LDOPT := $(USE_LDOPT),-z,separate-code,-z,max-page-size=4
else
  USE_LDOPT := -z,separate-code,-z,max-page-size=4
endif

# Shared variables
ALLXASMSRC += $(STARTUPASM)
ALLCSRC    += $(STARTUPSRC)
ALLINC     += $(STARTUPINC)
