/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

/*
 * Kernel lock test for multi-core systems.
 *
 * X-class functions can be called after chSysDisable() and chSysSuspend(),
 * chSysGetStatusAndLockX() must exclude the other core from there too and
 * chSysRestoreStatusX() must go back to the same state. Core 1 enters a zone
 * protected by chSysLock() in a loop while core 0 enters it from each state.
 */

#include "ch.h"
#include "hal.h"
#include "oop_chprintf.h"

#include "smp_lock.h"

#define TEST_LOOPS                  20000U
#define ZONE_FREE                   0xFFFFFFFFU

volatile bool zone_run;
volatile uint32_t c1_loops;

/* Protected by the kernel lock.*/
static volatile uint32_t zone_owner = ZONE_FREE;
static volatile uint32_t zone_overlaps;
static volatile uint32_t zone_count;

static volatile bool woken;
static semaphore_t wakeup_sem;
static hal_buffered_sio_c bsio1;
static uint8_t rxbuf[32];
static uint8_t txbuf[32];
static sequential_stream_i *chp;
static unsigned pass_count, fail_count;

typedef enum {
  STATE_NORMAL = 0,
  STATE_SUSPENDED = 1,
  STATE_DISABLED = 2,
  STATE_DISABLED_SUSPENDED = 3,
  STATE_SUSPENDED_DISABLED = 4
} test_state_t;

static const char * const state_names[] = {
  "normal", "suspended", "disabled", "disabled then suspended",
  "suspended then disabled"
};

static void report(const char *state, const char *name, bool ok) {

  chprintf(chp, "  [%s] %s: %s\r\n", ok ? "PASS" : "FAIL", state, name);
  if (ok) {
    pass_count++;
  }
  else {
    fail_count++;
  }
}

/*
 * Body of the zone, records if the other core is inside.
 */
void zone_enter(uint32_t core) {
  uint32_t n;

  if (zone_owner != ZONE_FREE) {
    zone_overlaps++;
  }
  zone_owner = core;
  n = zone_count;
  chSysPolledDelayX((rtcnt_t)1);
  if (zone_owner != core) {
    zone_overlaps++;
  }
  zone_count = n + 1U;
  zone_owner = ZONE_FREE;
}

static void state_enter(test_state_t state) {

  if ((state == STATE_SUSPENDED) || (state == STATE_SUSPENDED_DISABLED)) {
    chSysSuspend();
    if (state == STATE_SUSPENDED_DISABLED) {
      chSysDisable();
    }
  }
  else if (state >= STATE_DISABLED) {
    chSysDisable();
    if (state == STATE_DISABLED_SUSPENDED) {
      chSysSuspend();
    }
  }
}

/*
 * Raw interrupts mask of this core.
 */
static uint32_t get_mask(void) {
#if defined(__riscv)
  uint32_t mask;

  __asm__ volatile ("csrr %0, mstatus" : "=r" (mask));

  return mask & 8U;
#elif defined(__ARM_ARCH_6M__)
  return __get_PRIMASK();
#else
  return (__get_BASEPRI() << 1) | __get_PRIMASK();
#endif
}

static void state_leave(test_state_t state) {

  if (state != STATE_NORMAL) {
    chSysEnable();
  }
}

/*
 * Exclusion, the inner call finds the lock already taken and its restore must
 * not release it.
 */
static void test_exclusion(test_state_t state) {
  uint32_t i, start;
  bool mask_ok = true;

  chSysLock();
  zone_overlaps = 0U;
  zone_count    = 0U;
  c1_loops      = 0U;
  chSysUnlock();
  zone_run = true;

  while (c1_loops == 0U) {
  }
  start = c1_loops;

  for (i = 0U; i < TEST_LOOPS; i++) {
    syssts_t outer, inner;
    uint32_t mask;

    state_enter(state);
    mask  = get_mask();
    outer = chSysGetStatusAndLockX();
    inner = chSysGetStatusAndLockX();
    chSysRestoreStatusX(inner);
    zone_enter(0U);
    chSysRestoreStatusX(outer);
    if (get_mask() != mask) {
      mask_ok = false;
    }
    state_leave(state);
  }

  zone_run = false;
  chThdSleepMilliseconds(5);

  report(state_names[state], "core 1 was running", c1_loops != start);
  report(state_names[state], "no overlap in the zone", zone_overlaps == 0U);
  report(state_names[state], "interrupts mask restored", mask_ok);
  report(state_names[state], "no lost update",
         zone_count == (TEST_LOOPS + c1_loops));
}

static THD_WORKING_AREA(wa_wakeup, 512);
static THD_FUNCTION(wakeup_thread, arg) {

  (void)arg;
  chRegSetThreadName("wakeup");
  while (true) {
    chSemWait(&wakeup_sem);
    woken = true;
  }
}

/*
 * A thread made ready from a masked state must run when interrupts are
 * enabled again, not before.
 */
static void test_wakeup(test_state_t state) {
  bool early = false, late = false;
  unsigned i;

  for (i = 0U; i < 1000U; i++) {
    syssts_t sts;
    rtcnt_t start;

    woken = false;
    state_enter(state);
    sts = chSysGetStatusAndLockX();
    chSemSignalI(&wakeup_sem);
    chSysRestoreStatusX(sts);

    /* Longer than any interrupt latency.*/
    chSysPolledDelayX((rtcnt_t)20);
    if (woken && (state != STATE_NORMAL)) {
      early = true;
    }
    state_leave(state);

    /* The reschedule could still be pending in this critical section.*/
    chSysLock();
    chSysUnlock();

    start = chSysGetRealtimeCounterX();
    while (!woken) {
      if ((rtcnt_t)(chSysGetRealtimeCounterX() - start) > (rtcnt_t)100) {
        late = true;
        chThdSleepMilliseconds(1);
        break;
      }
    }
  }

  report(state_names[state], "interrupts stay masked", !early);
  report(state_names[state], "ready thread runs after enable", !late);
}

static void wfi_cb(virtual_timer_t *vtp, void *arg) {

  (void)vtp;
  *(volatile bool *)arg = true;
}

/*
 * WFI with all interrupts disabled must be left when an interrupt becomes
 * pending, its handler runs after enabling. The test hangs if it is not.
 */
static void test_wfi(void) {
  static virtual_timer_t vt;
  volatile bool served = false;
  bool early;

  chprintf(chp, "  WFI with interrupts disabled...\r\n");
  chThdSleepMilliseconds(10);
  chVTObjectInit(&vt);
  chVTSet(&vt, TIME_MS2I(5), wfi_cb, (void *)&served);
  chSysDisable();
  __asm__ volatile ("wfi");
  early = served;
  chSysEnable();
  chThdSleepMilliseconds(10);

  report("disabled", "WFI is left on a pending interrupt", served && !early);
}

/*
 * Application entry point.
 */
int main(void) {
  unsigned state;

  halInit();
  chSysInit();

  palSetLineMode(0U, PAL_MODE_ALTERNATE_UART);
  palSetLineMode(1U, PAL_MODE_ALTERNATE_UART);
  bsioObjectInit(&bsio1, &SIOD0, rxbuf, sizeof rxbuf, txbuf, sizeof txbuf);
  (void) drvStart(&bsio1, NULL);
  chp = (sequential_stream_i *)oopGetIf(&bsio1, chn);

  chSemObjectInit(&wakeup_sem, (cnt_t)0);
  chThdCreateStatic(wa_wakeup, sizeof wa_wakeup, NORMALPRIO + 10,
                    wakeup_thread, NULL);

  chprintf(chp, "\r\nSMP kernel lock test\r\n");

  for (state = 0U; state <= (unsigned)STATE_SUSPENDED_DISABLED; state++) {
    test_exclusion((test_state_t)state);
  }
  for (state = 0U; state <= (unsigned)STATE_SUSPENDED_DISABLED; state++) {
    test_wakeup((test_state_t)state);
  }

  test_wfi();

  chprintf(chp, "\r\nResults: %u pass, %u fail\r\n", pass_count, fail_count);
  chprintf(chp, "%s\r\n", fail_count == 0U ? "ALL TESTS PASSED" :
                                           "FAILURES DETECTED");

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
