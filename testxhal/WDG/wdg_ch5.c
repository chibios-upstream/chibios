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
 * Watchdog test of the CH5xx devices. It starts on its own and reports on the
 * UART of the board at 115200 baud, 8N1. No wiring is required besides the
 * UART.
 * The watchdog resets the device several times, the results are kept in RAM
 * meanwhile. At the end the watchdog is stopped.
 */

#include "ch.h"
#include "hal.h"

#include "oop_chprintf.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#if CH5_SIO_USE_UART1 == TRUE
#define TEST_SIO                SIOD1
#else
#define TEST_SIO                SIOD0
#endif

#define TICK                    CH5_WDG_TICK_CYCLES

/* Tolerance of a time in cycles, for the loops that measure it.*/
#define TOLERANCE               1000U

/* The loops that measure run from RAM. From flash and without optimization
   one pass takes several hundred cycles.*/
#define TEST_RAM                __attribute__((noinline, section(".ramtext")))

/* Timeout in the tests without a reset.*/
#define TEST_TICKS              16U

/* Watchdog ticks as system ticks, rounded up.*/
#define ST_CYCLES               (CH5_HCLK / CH_CFG_ST_FREQUENCY)
#define WT2I(n)                 ((sysinterval_t)((((n) * TICK) + ST_CYCLES -  \
                                                  1U) / ST_CYCLES))

#define CHECK(c)                check((c), __LINE__)

/* The steps that end with a reset by the watchdog. The refresh is given by
   the start if there are no others, at a multiple of 1/16 of a tick after the
   beginning of the tick.*/
typedef struct {
  uint32_t                  ticks;
  uint32_t                  refreshes;
  uint32_t                  phase;
} test_step_t;

static const test_step_t steps[] = {
  {2U, 0U, 8U}, {2U, 1U, 2U}, {3U, 0U, 14U}, {16U, 1U, 4U}, {100U, 0U, 1U},
  {256U, 2U, 8U}
};

#define STEPS                   (sizeof steps / sizeof steps[0])

/*===========================================================================*/
/* Test data.                                                                */
/*===========================================================================*/

#define KEEP_MAGIC              0x57444F47U
#define NO_RESET                0xFFU

/* Data that survives the resets.*/
typedef struct {
  uint32_t                  magic;
  uint32_t                  step;
  uint32_t                  cause;      /* Expected cause of a reset.*/
  uint32_t                  elapsed;
  uint32_t                  nominal;
  uint32_t                  line;
  uint32_t                  checks;
  uint32_t                  failures;
} test_keep_t;

static volatile test_keep_t keep __attribute__((section(".noinit")));

static hal_buffered_sio_c bsio1;
static uint8_t bsio1_ib[16];
static uint8_t bsio1_ob[128];
static BaseSequentialStream *chp;
static WDGConfig config;

/*===========================================================================*/
/* Test code.                                                                */
/*===========================================================================*/

static bool check(bool ok, uint32_t line) {

  keep.checks++;
  keep.line = line;
  if (!ok) {
    keep.failures++;
    chprintf(chp, "FAILED line %u\r\n", line);
  }
  return ok;
}

static bool is_near(uint32_t value, uint32_t expected) {

  return (bool)(((value + TOLERANCE) >= expected) &&
                (value <= (expected + TOLERANCE)));
}

static bool is_enabled(void) {

  return (bool)((CH5_RST_WDOG_CTRL & CH5_WDOG_RST_EN) != 0U);
}

static inline __attribute__((always_inline)) uint32_t counter(void) {

  return (uint32_t)HAL_LLD_GET_CNT_VALUE();
}

/* Waits for the beginning of a watchdog tick.*/
static TEST_RAM uint32_t wait_tick(void) {
  uint8_t count = CH5_WDOG_COUNT;

  while (CH5_WDOG_COUNT == count) {
  }
  return counter();
}

/* Records the time since t until the reset, or until two ticks too late.*/
static TEST_RAM void wait_reset(uint32_t t) {

  do {
    keep.elapsed = counter() - t;
  } while (keep.elapsed < (keep.nominal + (2U * TICK)));
}

static msg_t start(uint32_t ticks) {

  config.ticks = ticks;
  return drvStart(&WDGD1, &config);
}

/* The counter must be at the beginning of a timeout.*/
static bool is_refreshed(uint32_t ticks) {
  uint32_t count = CH5_WDOG_COUNT;

  return (bool)((count == (256U - ticks)) ||
                (count == ((257U - ticks) & 255U)));
}

/* Configurations that the unit cannot do.*/
static void test_config(void) {
  static const uint32_t bad[] = {0U, 1U, 257U, 258U, 512U, 0x10010U,
                                 0xFFFFFFFFU};
  static const uint32_t times[] = {1U, 5U, 50U, 100U, 300U};
  static WDGConfig other;
  unsigned i;

  CHECK(WDGD1.state == HAL_DRV_STATE_STOP);
  CHECK(drvStart(&WDGD1, NULL) == HAL_RET_CONFIG_ERROR);
  for (i = 0U; i < sizeof bad / sizeof bad[0]; i++) {
    CHECK(start(bad[i]) == HAL_RET_CONFIG_ERROR);
    CHECK(WDGD1.state == HAL_DRV_STATE_STOP);
    CHECK(!is_enabled());
  }

  /* The shortest time of the converted timeout is not below the request and
     less than one tick above it.*/
  for (i = 0U; i < sizeof times / sizeof times[0]; i++) {
    uint32_t cycles = times[i] * (CH5_HCLK / 1000U);
    uint32_t ticks = CH5_WDG_MS2TICKS(times[i]);

    CHECK(((ticks - 1U) * TICK) >= cycles);
    CHECK(((ticks - 2U) * TICK) < cycles);
  }

  /* A running watchdog refuses them too and keeps its timeout.*/
  CHECK(start(TEST_TICKS) == HAL_RET_SUCCESS);
  for (i = 0U; i < sizeof bad / sizeof bad[0]; i++) {
    other.ticks = bad[i];
    wdgReset(&WDGD1);
    CHECK(drvSetCfgX(&WDGD1, &other) == HAL_RET_CONFIG_ERROR);
    wdgReset(&WDGD1);
    CHECK(is_refreshed(TEST_TICKS));
  }
  drvStop(&WDGD1);
}

static void vt_cb(virtual_timer_t *vtp, void *p) {

  (void)vtp;
  (void)p;
  chSysLockFromISR();
  wdgResetI(&WDGD1);
  chSysUnlockFromISR();
}

/* Everything here must go on without a reset.*/
static void test_no_reset(void) {
  static virtual_timer_t vt;
  static const WDGConfig longest = {.ticks = CH5_WDG_TICKS_MAX};
  uint32_t t;
  unsigned i;

  /* The divider of the unit, interrupts would disturb the measurement.*/
  chSysLock();
  t = wait_tick();
  for (i = 0U; i < 8U; i++) {
    (void)wait_tick();
  }
  t = counter() - t;
  chSysUnlock();
  chprintf(chp, "8 ticks are %u cycles, expected %u\r\n", t, 8U * TICK);
  CHECK(is_near(t, 8U * TICK));

  /* Refreshed by a thread, for twelve timeouts.*/
  CHECK(start(TEST_TICKS) == HAL_RET_SUCCESS);
  CHECK(is_enabled());
  CHECK(is_refreshed(TEST_TICKS));
  for (i = 0U; i < 24U; i++) {
    chThdSleep(WT2I(TEST_TICKS / 2U));
    wdgReset(&WDGD1);
    CHECK(is_refreshed(TEST_TICKS));
  }

  /* Refreshed by an interrupt, for twelve timeouts.*/
  chVTObjectInit(&vt);
  chVTSetContinuous(&vt, WT2I(TEST_TICKS / 2U), vt_cb, NULL);
  chThdSleep(WT2I(TEST_TICKS * 12U));
  CHECK(chVTIsArmed(&vt));
  chVTReset(&vt);
  wdgReset(&WDGD1);

  /* A longer timeout on the fly, the old one passes several times.*/
  CHECK(drvSetCfgX(&WDGD1, &longest) == HAL_RET_SUCCESS);
  CHECK(is_refreshed(CH5_WDG_TICKS_MAX));
  chThdSleep(WT2I(TEST_TICKS * 8U));
  CHECK(is_enabled());

  /* Stopped for longer than the longest timeout.*/
  drvStop(&WDGD1);
  CHECK(WDGD1.state == HAL_DRV_STATE_STOP);
  CHECK(!is_enabled());
  chThdSleep(WT2I(300U));

  /* The overflow while stopped must not count after a new start.*/
  CHECK(start(TEST_TICKS) == HAL_RET_SUCCESS);
  chThdSleep(WT2I(TEST_TICKS / 2U));
  CHECK(is_enabled());
  drvStop(&WDGD1);
  CHECK(!is_enabled());
}

/* Ends with a reset by the watchdog.*/
static void test_reset(const test_step_t *sp) {
  uint32_t i, t, edge;

  /* The console must be idle.*/
  chThdSleepMilliseconds(30);

  /* An interrupt would delay the detection, the one of the system tick takes
     several thousand cycles in a debug build.*/
  chSysLock();
  edge = wait_tick();
  chSysUnlock();
  while ((counter() - edge) < (sp->phase * (TICK / 16U))) {
  }
  keep.cause = CH5_RESET_WDOG;
  t = counter();
  CHECK(start(sp->ticks) == HAL_RET_SUCCESS);

  /* From here on the system is locked up.*/
  chSysLock();
  for (i = 0U; i < sp->refreshes; i++) {
    while ((counter() - t) < ((sp->ticks - 1U) * (TICK / 8U) * 5U)) {
    }
    t = counter();
    wdgResetI(&WDGD1);
  }

  /* A refresh does not restart the current tick, so the reset comes a number
     of whole ticks after the edge.*/
  keep.nominal = (sp->ticks * TICK) - ((t - edge) % TICK);
  wait_reset(t);
  chSysUnlock();

  drvStop(&WDGD1);
  keep.cause = NO_RESET;
  chprintf(chp, "no reset\r\n");
  CHECK(false);
}

/* Ends with a software reset while the watchdog runs.*/
static void test_software_reset(void) {

  chThdSleepMilliseconds(30);
  keep.cause = CH5_RESET_SOFTWARE;
  CHECK(start(CH5_WDG_TICKS_MAX) == HAL_RET_SUCCESS);
  QINGKE_PFIC(QINGKE_PFIC_SCTLR) = QINGKE_PFIC_SCTLR_SYSRST;
  chThdSleep(WT2I(20U));

  drvStop(&WDGD1);
  keep.cause = NO_RESET;
  chprintf(chp, "no reset\r\n");
  CHECK(false);
}

/* Returns false if the test cannot go on.*/
static bool after_reset(uint32_t cause, bool enabled) {
  uint32_t expected = keep.cause;

  keep.cause = NO_RESET;
  if (expected == NO_RESET) {
    chprintf(chp, "unexpected reset, cause %u, after line %u\r\n", cause,
             keep.line);
    (void)CHECK(false);
    return false;
  }
  CHECK(!enabled);
  if (!CHECK(cause == expected)) {
    chprintf(chp, "cause %u, expected %u\r\n", cause, expected);
    return false;
  }
  if (cause == CH5_RESET_WDOG) {
    chprintf(chp, "%u ticks: reset after %u cycles, expected %u\r\n",
             steps[keep.step - 1U].ticks, keep.elapsed, keep.nominal);
    CHECK(is_near(keep.elapsed, keep.nominal));
  }
  return true;
}

int main(void) {
  uint32_t cause = CH5_RESET_STATUS & CH5_RESET_MASK;
  bool enabled = is_enabled();
  bool go = true;

  halInit();
  chSysInit();

  bsioObjectInit(&bsio1, &TEST_SIO, bsio1_ib, sizeof bsio1_ib,
                 bsio1_ob, sizeof bsio1_ob);
  (void)drvStart(&bsio1, NULL);
  chp = (BaseSequentialStream *)&bsio1.chn;

  if (keep.magic == KEEP_MAGIC) {
    go = after_reset(cause, enabled);
  }
  else {
    keep.step = 0U;
    keep.cause = NO_RESET;
    keep.checks = 0U;
    keep.failures = 0U;
    keep.magic = KEEP_MAGIC;
    chThdSleepMilliseconds(500);
    chprintf(chp, "\r\n=== Watchdog test, " PLATFORM_NAME ", HCLK %u\r\n",
             CH5_HCLK);
    chThdSleepMilliseconds(30);
    test_config();
    test_no_reset();
    chprintf(chp, "configurations, refresh and stop done\r\n");
  }

  /* Each of these normally ends with a reset.*/
  while (go && (keep.step < STEPS)) {
    keep.step++;
    test_reset(&steps[keep.step - 1U]);
  }
  if (go && (keep.step == STEPS)) {
    keep.step++;
    test_software_reset();
  }

  chprintf(chp, "%u checks, %u failures\r\n", keep.checks, keep.failures);
  chprintf(chp, "=== Watchdog test %s\r\n",
           keep.failures == 0U ? "PASS" : "FAIL");
  keep.magic = 0U;

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
