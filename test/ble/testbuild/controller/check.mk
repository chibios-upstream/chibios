# Host test of the controller base class.

include $(CHIBIOS)/os/xhal/lib/complex/ble/ble.mk

TESTSRC   = main.c support.c controller.c ch.c test_object.c test_state.c \
            test_command.c test_argument.c test_event.c test_order.c \
            test_wakeup.c $(ALLCSRC)
TESTINC   = $(patsubst %,-I%,$(ALLINC) $(CHIBIOS)/os/common/portability/GCC)
TESTFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -pedantic

.PHONY: check

# The interfaces do without a kernel, so the host is built without it. The rest
# is built with the ch.h of this directory.
check:
	$(CC) $(TESTFLAGS) $(TESTINC) -c host.c -o $(BUILDDIR)/host.o
	$(CC) $(TESTFLAGS) $(TESTINC) -I. -DOOP_USE_CHIBIOS $(TESTSRC) \
	  $(BUILDDIR)/host.o -o $(BUILDDIR)/controller
	$(BUILDDIR)/controller
