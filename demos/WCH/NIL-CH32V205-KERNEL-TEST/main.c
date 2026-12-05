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
 * Kernel-only test application for the RISCV-QINGKE port on a CH32V205,
 * NIL version.
 *
 * No HAL is used. The system tick comes from the core SysTick, left free
 * running by the port as the realtime counter: the tick handler moves the
 * compare value forward. The NIL and OSLIB test suites print into a RAM
 * buffer which is read back with a debug probe once the application has
 * parked itself, see the "status" word.
 *
 * The buffer is in a section that the start-up code does not clear and
 * main() is the first to write it: after a reset without a power cycle an
 * image that does not reach main() leaves the record of the previous run
 * in place. Clear the "magic" word through the probe, or remove power,
 * before starting a run whose record is to be trusted.
 */

#include "ch.h"
#include "hal.h"

#include "ch_test.h"
#include "nil_test_root.h"
#include "oslib_test_root.h"

#include "testlog.h"

/* The chip runs from the 8MHz internal oscillator after reset.*/
#define HCLK_FREQUENCY          8000000U
#define TICK_PERIOD             (HCLK_FREQUENCY / CH_CFG_ST_FREQUENCY)
#define TICK_MARGIN             16U

volatile struct test_log test_log __attribute__((section(".noinit"), used));

/*
 * RAM log stream. The suites print far more than fits in RAM, so the stream
 * works line by line and keeps only the lines that carry a verdict: test
 * case and sequence titles, results, and anything mentioning a failure.
 */
static char log_line[128];
static size_t log_line_len;

static bool log_line_is_wanted(void) {
  static const char * const keep[] = {
    "--- Test Case", "--- Result", "=== Test Sequence", "Final result",
    "*** ChibiOS", "*** Compiled", "--- Port Info", "--- Core Variant",
    "--- Compiler"
  };
  size_t i, j;

  for (i = 0; i < sizeof keep / sizeof keep[0]; i++) {
    for (j = 0; keep[i][j] != '\0'; j++) {
      if ((j >= log_line_len) || (log_line[j] != keep[i][j])) {
        break;
      }
    }
    if (keep[i][j] == '\0') {
      return true;
    }
  }
  for (i = 0; i + 4 <= log_line_len; i++) {
    if ((log_line[i] == 'F') && (log_line[i + 1] == 'A') &&
        (log_line[i + 2] == 'I') && (log_line[i + 3] == 'L')) {
      return true;
    }
  }
  return false;
}

static void log_char(uint8_t b) {
  size_t i;

  if (b == (uint8_t)'\r') {
    return;
  }
  if (b != (uint8_t)'\n') {
    if (log_line_len < sizeof log_line) {
      log_line[log_line_len++] = (char)b;
    }
    return;
  }
  if (log_line_is_wanted()) {
    if (test_log.length + log_line_len + 1U <= LOG_SIZE) {
      for (i = 0; i < log_line_len; i++) {
        test_log.text[test_log.length++] = log_line[i];
      }
      test_log.text[test_log.length++] = '\n';
    }
    else {
      test_log.dropped++;
    }
  }
  log_line_len = 0;
}

static size_t log_write(void *ip, const uint8_t *bp, size_t n) {
  size_t i;

  (void)ip;
  for (i = 0; i < n; i++) {
    log_char(bp[i]);
  }
  return n;
}

static size_t log_read(void *ip, uint8_t *bp, size_t n) {

  (void)ip;
  (void)bp;
  (void)n;
  return 0;
}

static msg_t log_put(void *ip, uint8_t b) {

  (void)ip;
  log_char(b);
  return MSG_OK;
}

static msg_t log_get(void *ip) {

  (void)ip;
  return MSG_RESET;
}

static const struct BaseSequentialStreamVMT log_vmt = {
  (size_t)0, log_write, log_read, log_put, log_get
};

static BaseSequentialStream log_stream = {&log_vmt};

/*
 * System tick, SysTick compare interrupt.
 */
CH_IRQ_HANDLER(Vector30) {
  uint32_t cmp, cnt, late;

  CH_IRQ_PROLOGUE();

  cmp  = QINGKE_STK(QINGKE_STK_CMP);
  late = QINGKE_STK(QINGKE_STK_CNT) - cmp;
  if (late > test_log.max_tick_late) {
    test_log.max_tick_late = late;
  }

  /* The match that caused this interrupt is acknowledged before the next
     one is armed, so that a match on the new compare value is never
     cleared. The software interrupt request in the same register is left
     as it is: nothing in this application sets it, the read and the write
     need no protection.*/
  QINGKE_STK(QINGKE_STK_SR) = QINGKE_STK(QINGKE_STK_SR) & ~1U;

  /* The compare is equality-only on a free running counter. After writing
     the next deadline the counter is sampled again. A deadline that is
     still ahead of the counter is never replaced: its match could come
     between the check and the new value, and the next interrupt would then
     find a compare value it does not belong to. One that is too close to
     be sure of the match, TICK_MARGIN counts ahead or less, is waited for
     until the counter has passed it. A deadline that is behind the counter
     is moved forward unless the match flag shows that it has been seen.*/
  cmp += TICK_PERIOD;
  while (true) {
    QINGKE_STK(QINGKE_STK_CMP) = cmp;
    do {
      cnt = QINGKE_STK(QINGKE_STK_CNT);
    } while ((cmp - cnt) <= TICK_MARGIN);
    if ((int32_t)(cmp - cnt) > 0) {
      break;
    }
    if ((QINGKE_STK(QINGKE_STK_SR) & 1U) != 0U) {
      break;
    }
    cmp = cnt + TICK_PERIOD;
    test_log.ticks_rescheduled++;
  }
  test_log.ticks++;

  chSysLockFromISR();
  chSysTimerHandlerI();
  chSysUnlockFromISR();

  CH_IRQ_EPILOGUE();
}

static void tick_start(void) {
  uint32_t cmp, cnt;

  /* The SysTick can come running from the code that started this image,
     with a compare value, a match and an interrupt request of its own. Its
     request is closed and its compare value replaced first: the match flag
     and the request latched in the PFIC, cleared after that, cannot be set
     again by the old compare value.*/
  QINGKE_STK(QINGKE_STK_CTLR) = QINGKE_STK(QINGKE_STK_CTLR) &
                                ~QINGKE_STK_CTLR_STIE;
  cmp = QINGKE_STK(QINGKE_STK_CNT) + TICK_PERIOD;
  QINGKE_STK(QINGKE_STK_CMP) = cmp;
  QINGKE_STK(QINGKE_STK_SR)  = QINGKE_STK(QINGKE_STK_SR) & ~1U;
  qingke_irq_force_clear(QINGKE_IRQ_SYSTICK);

  /* As in the handler, the first deadline is good when the counter, sampled
     after writing it, has not reached it yet or the match flag shows that
     it has been seen, and one that is close is waited for.*/
  while (true) {
    do {
      cnt = QINGKE_STK(QINGKE_STK_CNT);
    } while ((cmp - cnt) <= TICK_MARGIN);
    if ((int32_t)(cmp - cnt) > 0) {
      break;
    }
    if ((QINGKE_STK(QINGKE_STK_SR) & 1U) != 0U) {
      break;
    }
    cmp = cnt + TICK_PERIOD;
    QINGKE_STK(QINGKE_STK_CMP) = cmp;
  }
  QINGKE_STK(QINGKE_STK_CTLR) = QINGKE_STK(QINGKE_STK_CTLR) |
                                QINGKE_STK_CTLR_STIE;
  qingke_irq_enable(QINGKE_IRQ_SYSTICK);
}

/*
 * Records why the system stopped, called by chSysHalt() through the
 * CH_CFG_SYSTEM_HALT_HOOK defined in chconf.h.
 */
void test_halt_hook(const char *reason) {

  test_log.halt_reason = reason;
  test_log.status = 2U;
}

/*
 * A thread that does nothing but sleep, at a priority above the tester: its
 * wake-ups preempt the test suites.
 */
static THD_WORKING_AREA(waSleeper, 256);
static THD_FUNCTION(Sleeper, arg) {

  (void)arg;

  while (true) {
    chThdSleepMilliseconds(7);
  }
}

/*
 * Tester thread.
 */
static THD_WORKING_AREA(waTester, 1024);
static THD_FUNCTION(Tester, arg) {

  (void)arg;

  /* Leaves time for a debug probe to finish talking to the chip after a
     reset before anything interesting happens.*/
  chThdSleepMilliseconds(500);

  test_log.rt_failed    = (uint32_t)test_execute(&log_stream, &nil_test_suite);
  test_log.oslib_failed = (uint32_t)test_execute(&log_stream,
                                                 &oslib_test_suite);

  /* Parked with interrupts disabled: a probe can read the log safely.*/
  chSysDisable();
  test_log.status = 1U;
  while (true) {
  }
}

/*
 * Threads creation table, one entry per thread. The test suites create
 * threads at the priorities next to the one of the tester, those slots are
 * left free.
 */
THD_TABLE_BEGIN
  THD_TABLE_THREAD(0, "sleeper", waSleeper, Sleeper, NULL)
  THD_TABLE_THREAD(4, "tester",  waTester,  Tester,  NULL)
THD_TABLE_END

/*
 * Application entry point.
 */
int main(void) {
  uint32_t i;

  test_log.status       = 0U;
  test_log.rt_failed    = 0U;
  test_log.oslib_failed = 0U;
  test_log.length       = 0U;
  test_log.dropped      = 0U;
  test_log.ticks        = 0U;
  test_log.halt_reason  = NULL;
  test_log.max_tick_late     = 0U;
  test_log.ticks_rescheduled = 0U;
  for (i = 0U; i < (sizeof test_log.reserved / sizeof test_log.reserved[0]);
       i++) {
    test_log.reserved[i] = 0U;
  }

  /* The magic word is written last: a record that has it is the record of
     this run from its first field on.*/
  test_log.magic = LOG_MAGIC;

  /* The threads of the table run as soon as the kernel is initialized and
     this point is reached when all of them are sleeping: the tick that
     wakes them up is started here.*/
  chSysInit();
  tick_start();

  /* This is now the idle thread loop.*/
  while (true) {
  }
}
