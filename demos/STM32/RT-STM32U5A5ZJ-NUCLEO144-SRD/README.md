# STM32U5A5ZJ NUCLEO144 Smart Run Domain demo

This demo exercises the SYSTICKv3 LPTIM backend on a NUCLEO-U5A5ZJ-Q. It uses
LPTIM3, clocked from LSE through the divide-by-4 prescaler, as an 8192 Hz,
16-bit ChibiOS system timer.

`CH_CFG_ST_TIMEDELTA` remains eight ST ticks (approximately 0.977 ms).
This retains the SYSTICKv3 default tick margin; target-specific interrupt
latency and register synchronization still require validation.

Compare-write acknowledgement (`CMP1OK`) depends on `lptim_ker_ck / prescaler`.
Custom-board measurements of the remaining acknowledgement wait were about
2.81 ms at LSE/32 (1024 Hz), 1.40-1.42 ms at LSE/16 (2048 Hz), and 0.30 ms at
LSE/4 (8192 Hz). These are observations, not an exact universal three-cycle
guarantee. Faster counter clocking reduces time blocked by compare updates.
Tickless 8192 Hz does not mean 8192 periodic IRQs per second. With a 16-bit
counter it does shorten wrap time to eight seconds and half-range timestamp
maintenance to about four seconds. The application-owned CCR2 maintenance
below must therefore remain enabled.

Hardware validation on NUCLEO-U5A5ZJ-Q is recorded below.

The user button or console command `t` starts a two-second STOP2 interval.
The LPTIM3 CCR1 compare wakes
the core, and the common ChibiOS IRQ-prologue hook restores the default RUN
clock tree before the SYSTICKv3 driver dispatches the virtual-timer callback.
The Makefile enables `PORT_ENABLE_WFI_IDLE` so the idle thread executes `WFI`;
the idle-enter hook alone only selects the power mode.
The callback turns on the green LED and wakes the application thread. Results
are reported over SD1 at the ChibiOS demo default of 38400 baud. Before arming
STOP2, the application waits for `CHN_TRANSMISSION_END` so the entry message
has left USART1 before its PCLK2 clock stops. USART1 is then stopped and PA10
falling-edge EXTI is armed. A disposable console byte can interrupt the test
and hold the board in shallow idle, allowing SWD debugging without attempting
to connect while the core is in STOP2. USART1 restarts after RUN clock
restoration. The elapsed-time measurement excludes the entry transmission.

The common hook runs after ChibiOS has entered its statistics, trace and debug
state, but before any normal IRQ driver body. It therefore covers system-timer
and other kernel-aware wake sources without a driver-specific hook. The demo
also owns LPTIM3 CCR2 in this application hook. A CCR2-only timestamp-
maintenance interrupt remains on the lightweight STOP wake clock; simultaneous
enabled CCR1 and CCR2 flags restore the RUN clocks normally.

The clock-restore hook uses the public `halClockResume()` API to restore the
saved RUN configuration without rewriting retained peripheral selectors. It
masks all maskable interrupts with PRIMASK. On resume failure, it records the
failure and attempts a full `halClockSwitchMode()` to the default configuration.
If that also fails, it halts with interrupts still masked; the demo does not
continue on a partially restored clock tree. A ChibiOS
kernel lock uses BASEPRI and does not mask priority-zero autonomous interrupts;
allowing one of those handlers to run during RCC and Flash reconfiguration
would expose a partially restored clock tree. Fast priority-zero handlers do
not enter the ChibiOS IRQ prologue and remain outside this wake policy.

## Time measurement

Application elapsed time is measured with `systimestamp_t`,
`chVTGetTimeStamp()`, and `chTimeStampDiffX()`. The wrapping 16-bit system-time
counter is not used as an application clock.

The reduced SYSTICKv3 driver owns only CCR1. The application independently
enables CCR2 at `TIME_MAX_SYSTIME / 2` and services its enabled match from
`CH_CFG_IRQ_PROLOGUE_HOOK()`. The hook calls `chVTGetTimeStampI()` under a
balanced ISR lock before the 16-bit timer can wrap. Each next match is derived
from the previous compare to remain phase-locked; a late or invalid compare is
recovered relative to the current counter and reported in the diagnostics.

This split also demonstrates why SYSTICKv3 alarm operations preserve non-CCR1
`DIER` bits and why its ISR qualifies `CC1IF` with `CC1IE`: the application can
use CCR2 without the system-timer driver enabling, disabling or dispatching it.

## Autonomous activity probe

LPTIM1 uses retained 4 MHz MSIK with a divide-by-128 prescaler. Channel 1
generates an internal nominal 2 Hz PWM signal. Its rising edges gate
individual word transfers in a circular LPDMA1 memory-to-memory list which
alternately sets and clears LPGPIO1_P0. PA1 is configured as AF11 and exposes a
nominal 1 Hz square wave which continues while the core is in STOP2. Its
frequency follows the MSIK oscillator tolerance. The LPDMA
descriptor and source words are placed in SRAM4. No LPTIM1 or LPDMA interrupt
is required. The probe uses the channel trigger, not the LPTIM update DMA
request, whose update-event flag would need a separate acknowledgement.

None of the three onboard LED pins has an LPGPIO alternate function:

- blue: PB7
- green: PC7
- red: PG2

The autonomous waveform must therefore be observed on PA1 with a scope or
logic analyzer. The onboard green LED is deliberately reserved for post-wake
confirmation.

Set `DEMO_USE_AUTONOMOUS_PROBE` to `FALSE` in `main.c` if PA1 is needed by an
expansion board.

## Operation

1. Build and program the demo.
2. Open the ST-LINK virtual COM port at 38400 baud, 8-N-1.
3. Optionally observe PA1; it should toggle once every 500 ms.
4. Press and release the blue user button, or send `t` without a line ending.
5. Observe the two-second output pause and the green LED at the timer wake.
6. Check that the cumulative timer-wake and STOP flag counts increase, there
   are no clock restore failures, and elapsed time is approximately 16384 ticks.

Sending any character during STOP2 wakes early and prints `Console wake`.
That run does not count as a completed timer wake. Between tests the board
uses shallow idle until USER or `t` starts another test.

For a meaningful STOP2 current measurement, low-power debug must not be held
active by the debugger. The demo clears `DBG_STOP` before arming STOP2.

## Hardware validation

Tested on 29 November 2026 with NUCLEO-U5A5ZJ-Q (STM32U5A5, revision X),
xPack Arm GCC 15.2.1, and a Rigol MSO5074 on PA1, channel 3, with scope ground
connected. No SWD session was active during the measurements.

- Twenty consecutive timed STOP2 cycles completed at 16389 timestamp ticks
  (2001 ms reported), with a confirmed STOP flag on every cycle, zero clock
  restore failures, and zero timestamp recoveries.
- The PA1 capture spanning STOP2 entry and timer wake showed a continuous
  0.99996 Hz square wave with 50% duty cycle.
- An early console wake completed after 5255 ticks (642 ms), without incrementing
  the timer-wake count or recording a clock restore failure.

The demo configures an active MSIK consumer, a 4 MHz range, and Stop retention
in `mcuconf.h`. This keeps MSIK within the 24 MHz Stop limit and its range
unchanged across wake-up, as required by the upstream clock-resume path.
Shared HAL and XHAL sources are unchanged.

These tests validate operation and the autonomous signal; supply current was
not measured.
