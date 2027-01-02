# List of all the board related files.
BOARDSRC = $(CHIBIOS)/os/hal/boards/GENERIC_CH587W/board.c

# Required include directories
BOARDINC = $(CHIBIOS)/os/hal/boards/GENERIC_CH587W

# Shared variables
ALLCSRC += $(BOARDSRC)
ALLINC  += $(BOARDINC)
