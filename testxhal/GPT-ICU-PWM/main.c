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
 * GPT, ICU and PWM test of the CH5xx devices. It starts on its own and
 * reports on the UART of the board at 115200 baud, 8N1.
 * No wiring is required besides the UART. Leave open the pads that the test
 * drives: PA4, PA7 and PA8 on the CH572, PA4 and PA7 on the CH570, PA10, PA12
 * and PA13 on the other devices.
 * The CH572 and CH570 have one timer, so the GPT and the ICU have their own
 * builds, select them with DRIVER=GPT and DRIVER=ICU.
 */

#include "ch.h"
#include "hal.h"

#include "oop_chprintf.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#if CH5_SIO_USE_UART1 == TRUE
#define TEST_SIO                SIOD1
#define TEST_GPT                GPTD1
#define TEST_ICU                ICUD1
#define ICU_PAD                 7U
#if defined(CH570D)
/* The package does not have PA8.*/
#define PWM_PADS                {7U, 4U}
#define PWM_PAD_CHANNELS        {0U, 3U}
#else
#define PWM_PADS                {7U, 4U, 8U}
#define PWM_PAD_CHANNELS        {0U, 3U, 4U}
#endif
/* The first PWM output and the timer input are on the same pad.*/
#define HAS_LOOPBACK            TRUE
#else
#define TEST_SIO                SIOD0
#define TEST_GPT                GPTD0
#define TEST_ICU                ICUD1
#define ICU_PAD                 10U
#define PWM_PADS                {12U, 13U}
#define PWM_PAD_CHANNELS        {0U, 1U}
#define HAS_LOOPBACK            FALSE
#endif

/* All the system clocks divide exactly by 64, besides 5.33MHz.*/
#define DIVIDER                 64U
#define FREQUENCY               (CH5_HCLK / DIVIDER)

/* Tolerance of a time measured by an interrupt or by software, in cycles. The
   code runs from flash and with the debug checks.*/
#define LATENCY                 16000U
#define SAMPLING                400U

/* A long divider of the PWM, it divides all the system clocks.*/
#if CH5_PWMX_MAX_DIVIDER > 256U
#define TEST_LONG_DIVIDER   50000U
#else
#define TEST_LONG_DIVIDER   128U
#endif

/* Waiting for an edge in flash is not exact, depending on the cache.*/
#define RAM_CODE                __attribute__((section(".ramtext"), noinline))

#define CHECK(c)                check((c), __LINE__)

/*===========================================================================*/
/* Test code.                                                                */
/*===========================================================================*/

static hal_buffered_sio_c bsio1;
static uint8_t bsio1_ib[16];
static uint8_t bsio1_ob[128];
static BaseSequentialStream *chp;
static unsigned failures, checks;

static bool check(bool ok, unsigned line) {

  checks++;
  if (!ok) {
    failures++;
    chprintf(chp, "FAILED line %u\r\n", line);
    /* The interrupts of the console delay those of the timers.*/
    chThdSleepMilliseconds(20);
  }
  return ok;
}

static bool is_near(uint32_t value, uint32_t expected, uint32_t tolerance) {
  bool ok = (bool)(((value + tolerance) >= expected) &&
                   (value <= (expected + tolerance)));

  if (!ok) {
    chprintf(chp, "  %u, expected %u\r\n", value, expected);
  }
  return ok;
}

static uint32_t counter(void) {

  return (uint32_t)HAL_LLD_GET_CNT_VALUE();
}

/* Times of the callbacks.*/
#define STAMPS                  16U
static volatile uint32_t stamps[STAMPS];
static volatile uint32_t calls;
static uint32_t latency;

static void stamp(void) {

  if (calls < STAMPS) {
    stamps[calls] = counter();
  }
  calls++;
}

static bool wait_calls(uint32_t n) {
  systime_t start = chVTGetSystemTime();

  while (calls < n) {
    if (chVTTimeElapsedSinceX(start) > TIME_MS2I(3000)) {
      return false;
    }
    chThdSleep(1);
  }
  return true;
}

#if HAL_USE_GPT || defined(__DOXYGEN__)
static const hal_gpt_config_t gpt_config = {
  .frequency = FREQUENCY
};
static const hal_gpt_config_t gpt_fast_config = {
  .frequency = CH5_HCLK
};
static const hal_gpt_config_t gpt_bad_config = {
  .frequency = FREQUENCY - 1U
};
static const hal_gpt_config_t gpt_zero_config = {
  .frequency = 0U
};

static void gpt_cb(void *ip) {
  uint32_t n = gptGetCounterX(ip);

  if (n > latency) {
    latency = n;
  }
  stamp();
}

static void gpt_cb_change(void *ip) {

  stamp();
  if (calls == 3U) {
    chSysLockFromISR();
    (void)gptChangeIntervalI(ip, 500U);
    chSysUnlockFromISR();
  }
}

static void gpt_cb_stop(void *ip) {

  stamp();
  if (calls == 4U) {
    chSysLockFromISR();
    gptStopTimerI(ip);
    chSysUnlockFromISR();
  }
}

static void test_gpt(hal_gpt_driver_c *gptp) {
  uint32_t t;
  unsigned i;

  /* Configurations.*/
  CHECK(drvStart(gptp, &gpt_zero_config) == HAL_RET_CONFIG_ERROR);
  CHECK(drvStart(gptp, &gpt_bad_config) == HAL_RET_CONFIG_ERROR);
  CHECK(drvStart(gptp, &gpt_config) == HAL_RET_SUCCESS);
  CHECK(drvSetCfgX(gptp, &gpt_bad_config) != HAL_RET_SUCCESS);

  /* Limits of the interval.*/
  drvSetCallbackX(gptp, gpt_cb);
  CHECK(gptStartContinuous(gptp, 0U) == HAL_RET_INV_ARG);
  CHECK(gptStartContinuous(gptp, (0x3FFFFFFU / DIVIDER) + 1U) ==
        HAL_RET_INV_ARG);
  CHECK(gptStartOneShot(gptp, 0xFFFFFFFFU) == HAL_RET_INV_ARG);
  CHECK(gptStartOneShot(gptp, 0x3FFFFFFU / DIVIDER) == HAL_RET_SUCCESS);
  gptStopTimer(gptp);

  /* Continuous mode, exact on average.*/
  calls = 0U;
  CHECK(gptStartContinuous(gptp, 3000U) == HAL_RET_SUCCESS);
  CHECK(gptGetIntervalX(gptp) == 3000U);
  CHECK(wait_calls(STAMPS));
  for (i = 0U; i < 100U; i++) {
    CHECK(gptGetCounterX(gptp) < 3000U);
  }
  CHECK(is_near(stamps[STAMPS - 1U] - stamps[0],
                (STAMPS - 1U) * 3000U * DIVIDER, LATENCY));

  /* A new interval starts with the next cycle, the current one is not cut
     and not longer.*/
  for (i = 0U; i < 8U; i++) {
    uint32_t next = (i & 1U) != 0U ? 3000U : 1000U;
    uint32_t prev = gptGetIntervalX(gptp);

    chSysLock();
    calls = 0U;
    chSysUnlock();
    CHECK(wait_calls(1U));
    t = counter();
    while ((counter() - t) < (i * 7000U)) {
    }
    chSysLock();
    t = calls;
    CHECK(gptChangeIntervalI(gptp, next) == HAL_RET_SUCCESS);
    chSysUnlock();
    CHECK(gptGetIntervalX(gptp) == next);
    CHECK(wait_calls(t + 4U));
    if ((t + 3U) < STAMPS) {
      CHECK(is_near(stamps[t] - stamps[t - 1U], prev * DIVIDER, LATENCY));
      CHECK(is_near(stamps[t + 1U] - stamps[t], next * DIVIDER, LATENCY));
      CHECK(is_near(stamps[t + 2U] - stamps[t + 1U], next * DIVIDER, LATENCY));
    }
  }
  CHECK(gptChangeInterval(gptp, 0U) == HAL_RET_INV_ARG);

  /* Callback removed and set again while running, a change of the interval
     without a callback.*/
  drvSetCallbackX(gptp, NULL);
  calls = 0U;
  chThdSleepMilliseconds(50);
  CHECK(calls == 0U);
  CHECK(gptChangeInterval(gptp, 700U) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(50);
  CHECK(calls == 0U);
  drvSetCallbackX(gptp, gpt_cb);
  CHECK(wait_calls(4U));
  CHECK(is_near(stamps[3] - stamps[0], 3U * 700U * DIVIDER, LATENCY));
  gptStopTimer(gptp);

  /* Changes and stop from the callback.*/
  calls = 0U;
  drvSetCallbackX(gptp, gpt_cb_change);
  CHECK(gptStartContinuous(gptp, 1000U) == HAL_RET_SUCCESS);
  CHECK(wait_calls(7U));
  CHECK(is_near(stamps[3] - stamps[2], 1000U * DIVIDER, LATENCY));
  CHECK(is_near(stamps[4] - stamps[3], 500U * DIVIDER, LATENCY));
  CHECK(is_near(stamps[5] - stamps[4], 500U * DIVIDER, LATENCY));
  gptStopTimer(gptp);
  calls = 0U;
  drvSetCallbackX(gptp, gpt_cb_stop);
  CHECK(gptStartContinuous(gptp, 200U) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(50);
  CHECK(calls == 4U);
  CHECK(drvGetStateX(gptp) == HAL_DRV_STATE_READY);

  /* One-shot mode.*/
  drvSetCallbackX(gptp, gpt_cb);
  for (i = 0U; i < 5U; i++) {
    chSysLock();
    calls = 0U;
    t = counter();
    (void)gptStartOneShotI(gptp, 1000U + i);
    chSysUnlock();
    CHECK(wait_calls(1U));
    CHECK(is_near(stamps[0] - t, (1000U + i) * DIVIDER, LATENCY));
    chThdSleepMilliseconds(20);
    CHECK(calls == 1U);
    CHECK(drvGetStateX(gptp) == HAL_DRV_STATE_READY);
  }

  /* Polled delay, no callback. One tick is one HCLK cycle.*/
  CHECK(drvSetCfgX(gptp, &gpt_fast_config) == HAL_RET_SUCCESS);
  calls = 0U;
  CHECK(gptPolledDelayX(gptp, 1U) == HAL_RET_INV_ARG);
  CHECK(gptPolledDelayX(gptp, 2U) == HAL_RET_SUCCESS);
  for (i = 1000U; i < 200000U; i += 49999U) {
    chSysLock();
    t = counter();
    (void)gptPolledDelayX(gptp, i);
    t = counter() - t;
    chSysUnlock();
    CHECK((t >= i) && is_near(t, i, 2000U));
  }
  CHECK(calls == 0U);
  drvStop(gptp);
}

#if CH5_GPT_USE_TMR2 && CH5_GPT_USE_TMR3
static volatile uint32_t counts[2];

static void gpt_cb2(void *ip) {

  counts[ip == &GPTD2 ? 0U : 1U]++;
}

/* Three timers at the same time.*/
static void test_gpt_units(void) {
  uint32_t n[3];

  CHECK(drvStart(&GPTD0, &gpt_config) == HAL_RET_SUCCESS);
  CHECK(drvStart(&GPTD2, &gpt_config) == HAL_RET_SUCCESS);
  CHECK(drvStart(&GPTD3, &gpt_config) == HAL_RET_SUCCESS);
  drvSetCallbackX(&GPTD0, gpt_cb);
  drvSetCallbackX(&GPTD2, gpt_cb2);
  drvSetCallbackX(&GPTD3, gpt_cb2);
  calls = 0U;
  counts[0] = counts[1] = 0U;
  CHECK(gptStartContinuous(&GPTD0, 100U) == HAL_RET_SUCCESS);
  CHECK(gptStartContinuous(&GPTD2, 200U) == HAL_RET_SUCCESS);
  CHECK(gptStartContinuous(&GPTD3, 500U) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(200);
  chSysLock();
  n[0] = calls;
  n[1] = counts[0];
  n[2] = counts[1];
  chSysUnlock();
  CHECK(n[0] > 100U);
  CHECK(is_near(n[1] * 2U, n[0], 4U));
  CHECK(is_near(n[2] * 5U, n[0], 8U));
  drvStop(&GPTD0);
  drvStop(&GPTD2);
  drvStop(&GPTD3);
}
#endif
#endif /* HAL_USE_GPT */

#if HAL_USE_PWM || defined(__DOXYGEN__)
static const uint8_t pwm_pads[] = PWM_PADS;
static const uint8_t pwm_channels[] = PWM_PAD_CHANNELS;
static hal_pwm_config_t pwm_config;

static void pwm_cb(void *ip) {

  (void)pwmGetAndClearEventsX(ip, PWM_EVENT_PERIOD);
  stamp();
}

/* Starts all the channels of the connected pads.*/
static msg_t pwm_start(uint32_t frequency, pwmcnt_t period, pwmmode_t mode) {

  drvStop(&PWMDX);
  pwm_config.frequency = frequency;
  pwm_config.period    = period;
  for (unsigned i = 0U; i < sizeof pwm_pads; i++) {
    palClearPad(GPIOA, pwm_pads[i]);
    palSetPadMode(GPIOA, pwm_pads[i], PAL_MODE_OUTPUT_PUSHPULL);
    pwm_config.channels[pwm_channels[i]].mode = mode;
  }
  return drvStart(&PWMDX, &pwm_config);
}

/* Waits for a level, returns the time.*/
RAM_CODE static bool wait_level(unsigned pad, unsigned level, uint32_t *tp) {
  uint32_t t = counter();

  while (palReadPad(GPIOA, pad) != level) {
    if ((counter() - t) > (CH5_HCLK / 4U)) {
      return false;
    }
  }
  *tp = counter();
  return true;
}

/* Measures one cycle of a pad.*/
RAM_CODE static bool pwm_measure(unsigned pad, unsigned active, uint32_t width,
                                 uint32_t period) {
  uint32_t t0, t1, t2;
  bool ok;

  chSysLock();
  ok = wait_level(pad, active ^ 1U, &t0) && wait_level(pad, active, &t0) &&
       wait_level(pad, active ^ 1U, &t1) && wait_level(pad, active, &t2);
  chSysUnlock();
  return ok && is_near(t1 - t0, width, SAMPLING) &&
         is_near(t2 - t0, period, SAMPLING);
}

/* True if the pad does not change.*/
static bool is_constant(unsigned pad, unsigned level) {
  uint32_t t = counter();

  while ((counter() - t) < (2000U * DIVIDER)) {
    if (palReadPad(GPIOA, pad) != level) {
      return false;
    }
  }
  return true;
}

static void test_pwm(void) {
  static const uint16_t widths[] = {10U, 250U, 500U, 990U};
  static const uint16_t periods[] = {1000U, 500U, 3000U, 400U, 999U, 600U};
  uint32_t t;
  unsigned i, j;

  /* Configurations.*/
  CHECK(pwm_start(0U, 1000U, PWM_OUTPUT_ACTIVE_HIGH) != HAL_RET_SUCCESS);
  CHECK(pwm_start(FREQUENCY - 1U, 1000U, PWM_OUTPUT_ACTIVE_HIGH) !=
        HAL_RET_SUCCESS);
  CHECK(pwm_start(FREQUENCY, 1U, PWM_OUTPUT_ACTIVE_HIGH) != HAL_RET_SUCCESS);
  CHECK(pwm_start(FREQUENCY, 65536U, PWM_OUTPUT_ACTIVE_HIGH) !=
        HAL_RET_SUCCESS);
  CHECK(drvStart(&PWMDX, NULL) == HAL_RET_SUCCESS);

  /* Both polarities, all the pads with different widths.*/
  for (j = 0U; j < 2U; j++) {
    unsigned active = j ^ 1U;

    CHECK(pwm_start(FREQUENCY, 1000U, j == 0U ? PWM_OUTPUT_ACTIVE_HIGH :
                                                PWM_OUTPUT_ACTIVE_LOW) ==
          HAL_RET_SUCCESS);
    for (i = 0U; i < sizeof pwm_pads; i++) {
      CHECK(is_constant(pwm_pads[i], active ^ 1U));
    }
    for (i = 0U; i < (sizeof widths / sizeof widths[0]); i++) {
      for (unsigned n = 0U; n < sizeof pwm_pads; n++) {
        pwmEnableChannel(&PWMDX, pwm_channels[n], widths[i] + (n * 3U));
      }
      chThdSleepMilliseconds(25);
      for (unsigned n = 0U; n < sizeof pwm_pads; n++) {
        CHECK(pwm_measure(pwm_pads[n], active, (widths[i] + (n * 3U)) * DIVIDER,
                          1000U * DIVIDER));
      }
    }
    /* 100% and more, then 0%.*/
    pwmEnableChannel(&PWMDX, pwm_channels[0], 1000U);
    pwmEnableChannel(&PWMDX, pwm_channels[1], 100000U);
    chThdSleepMilliseconds(25);
    CHECK(is_constant(pwm_pads[0], active));
    CHECK(is_constant(pwm_pads[1], active));
    pwmDisableChannel(&PWMDX, pwm_channels[0]);
    pwmEnableChannel(&PWMDX, pwm_channels[1], 0U);
    chThdSleepMilliseconds(25);
    CHECK(is_constant(pwm_pads[0], active ^ 1U));
    CHECK(is_constant(pwm_pads[1], active ^ 1U));
  }

  /* After the stop the pad is a GPIO output again.*/
  drvStop(&PWMDX);
  CHECK(palReadPad(GPIOA, pwm_pads[0]) == 0U);
  palSetPad(GPIOA, pwm_pads[0]);
  CHECK(palReadPad(GPIOA, pwm_pads[0]) == 1U);

  /* Notifications, at the start of a cycle and exact on average.*/
  CHECK(pwm_start(FREQUENCY, 1000U, PWM_OUTPUT_ACTIVE_HIGH) ==
        HAL_RET_SUCCESS);
  drvSetCallbackX(&PWMDX, pwm_cb);
  pwmEnableChannel(&PWMDX, pwm_channels[0], 500U);
  chThdSleepMilliseconds(25);
  calls = 0U;
  pwmEnablePeriodicNotification(&PWMDX);
  CHECK(wait_calls(STAMPS));
  pwmDisablePeriodicNotification(&PWMDX);
  CHECK(is_near(stamps[STAMPS - 1U] - stamps[0],
                (STAMPS - 1U) * 1000U * DIVIDER, LATENCY));
  chSysLock();
  (void)wait_level(pwm_pads[0], 0U, &t);
  (void)wait_level(pwm_pads[0], 1U, &t);
  chSysUnlock();
  CHECK(((t - stamps[0]) % (1000U * DIVIDER)) < LATENCY ||
        ((t - stamps[0]) % (1000U * DIVIDER)) > ((1000U * DIVIDER) - LATENCY));
  chThdSleepMilliseconds(2);
  calls = 0U;
  chThdSleepMilliseconds(50);
  CHECK(calls == 0U);

  /* New periods at any time of the cycle, with a width, notifications off
     and on. An interrupt can hide one edge, then two cycles are seen as one,
     they must never be longer than that.*/
  for (i = 0U; i < 60U; i++) {
    uint32_t period = periods[i % 6U];
    uint32_t prev = periods[(i + 5U) % 6U];
    uint32_t t0, t1, slowest = 0U;
    bool ok = true;

    if (i == 30U) {
      pwmEnablePeriodicNotification(&PWMDX);
    }
    chSysLock();
    (void)wait_level(pwm_pads[0], 0U, &t0);
    (void)wait_level(pwm_pads[0], 1U, &t0);
    t = counter();
    while ((counter() - t) < (((i * 7U) % 60U) * prev)) {
    }
    pwmChangePeriodI(&PWMDX, period);
    pwmEnableChannelI(&PWMDX, pwm_channels[0], period / 2U);
    chSysUnlock();
    for (j = 0U; j < 4U; j++) {
      ok = ok && wait_level(pwm_pads[0], 0U, &t1) &&
           wait_level(pwm_pads[0], 1U, &t1);
      if (ok && ((t1 - t0) > slowest)) {
        slowest = t1 - t0;
      }
      t0 = t1;
    }
    if (!CHECK(ok && (slowest < (((prev + period) * DIVIDER) + LATENCY)))) {
      chprintf(chp, "  %u cycles, from %u to %u ticks, step %u\r\n", slowest,
               prev, period, i);
    }
    CHECK(pwm_measure(pwm_pads[0], 1U, (period / 2U) * DIVIDER,
                      period * DIVIDER));
  }

  /* All the channels have the new period.*/
  for (i = 0U; i < sizeof pwm_pads; i++) {
    pwmEnableChannel(&PWMDX, pwm_channels[i], 50U);
  }
  pwmChangePeriod(&PWMDX, 400U);
  chThdSleepMilliseconds(25);
  for (i = 0U; i < sizeof pwm_pads; i++) {
    CHECK(pwm_measure(pwm_pads[i], 1U, 50U * DIVIDER, 400U * DIVIDER));
  }

  /* From a long period to a short one, the first cycle is not long.*/
  for (i = 0U; i < 20U; i++) {
    uint32_t divider = (i & 1U) != 0U ? DIVIDER : TEST_LONG_DIVIDER;

    CHECK(pwm_start(CH5_HCLK / divider, 60000U, PWM_OUTPUT_ACTIVE_HIGH) ==
          HAL_RET_SUCCESS);
    chThdSleepMilliseconds(20U + i);
    chSysLock();
    calls = 0U;
    chSysUnlock();
    pwm_config.enabled_events = PWM_EVENT_PERIOD;
    t = counter();
    CHECK(pwm_start(FREQUENCY, 100U, PWM_OUTPUT_ACTIVE_HIGH) ==
          HAL_RET_SUCCESS);
    pwm_config.enabled_events = 0U;
    CHECK(wait_calls(1U));
    CHECK((stamps[0] - t) < (1000U * DIVIDER));
  }
  drvSetCallbackX(&PWMDX, NULL);
  drvStop(&PWMDX);
}
#endif /* HAL_USE_PWM */

#if HAL_USE_ICU || defined(__DOXYGEN__)
static hal_icu_config_t icu_config;
static volatile icu_events_t icu_events[STAMPS];
static volatile uint32_t icu_values[STAMPS];

static void icu_cb(void *ip) {
  icu_events_t events = icuGetAndClearEventsX(ip, ICU_EVENT_ALL);

  if (calls < STAMPS) {
    icu_events[calls] = events;
    icu_values[calls] = events == ICU_EVENT_WIDTH  ? icuGetWidthX(ip) :
                        events == ICU_EVENT_PERIOD ? icuGetPeriodX(ip) : 0U;
  }
  calls++;
}

static msg_t icu_start(icumode_t mode, uint32_t frequency, uint32_t timeout,
                       icu_events_t events) {

  drvStop(&TEST_ICU);
  icu_config.mode      = mode;
  icu_config.frequency = frequency;
  icu_config.timeout   = timeout;
  drvSetCallbackX(&TEST_ICU, icu_cb);
  if (drvStart(&TEST_ICU, &icu_config) != HAL_RET_SUCCESS) {
    return HAL_RET_CONFIG_ERROR;
  }
  chSysLock();
  calls = 0U;
  icuStartCaptureI(&TEST_ICU);
  if (events != 0U) {
    icuEnableEventsI(&TEST_ICU, events);
  }
  chSysUnlock();
  return HAL_RET_SUCCESS;
}

/* Moves the pad, returns the time of the edge.*/
RAM_CODE static uint32_t edge(unsigned level, uint32_t start, uint32_t delay) {
  uint32_t t;

  while ((counter() - start) < delay) {
  }
  chSysLock();
  palWritePad(GPIOA, ICU_PAD, level);
  t = counter();
  chSysUnlock();
  return t;
}

/* Two and a half cycles made by software, the events and the values of the
   callback are compared with the times of the edges.*/
static void test_icu_edges(icumode_t mode, icu_events_t events,
                           uint32_t divider) {
  unsigned active = mode == ICU_INPUT_ACTIVE_HIGH ? 1U : 0U;
  uint32_t t[6], n = 0U;

  palWritePad(GPIOA, ICU_PAD, active ^ 1U);
  CHECK(icu_start(mode, CH5_HCLK / divider, 0U, events) == HAL_RET_SUCCESS);
  t[0] = edge(active, counter(), 5000U);
  t[1] = edge(active ^ 1U, t[0], 7000U);
  t[2] = edge(active, t[1], 20000U);
  t[3] = edge(active ^ 1U, t[2], 40000U);
  t[4] = edge(active, t[3], 9000U);
  t[5] = edge(active ^ 1U, t[4], 3000U);
  chThdSleepMilliseconds(2);
  for (unsigned i = 1U; i < 6U; i++) {
    icu_events_t event = (i & 1U) != 0U ? ICU_EVENT_WIDTH : ICU_EVENT_PERIOD;
    uint32_t value = (i & 1U) != 0U ? t[i] - t[i - 1U] : t[i] - t[i - 2U];

    if ((events & event) != 0U) {
      CHECK((calls > n) && (icu_events[n] == event));
      CHECK(is_near(icu_values[n] * divider, value, 20U + divider));
      n++;
    }
  }
  CHECK(calls == n);
  icuStopCapture(&TEST_ICU);
}

static void test_icu(void) {
  uint32_t t, t0, t1;
  unsigned i;

  palClearPad(GPIOA, ICU_PAD);
  palSetPadMode(GPIOA, ICU_PAD, PAL_MODE_OUTPUT_PUSHPULL);

  /* Configurations.*/
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, 0U, 0U, 0U) != HAL_RET_SUCCESS);
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, FREQUENCY - 1U, 0U, 0U) !=
        HAL_RET_SUCCESS);
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, FREQUENCY, 0x1FFFFFFU, 0U) !=
        HAL_RET_SUCCESS);
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, CH5_HCLK, 1U, 0U) !=
        HAL_RET_SUCCESS);
  CHECK(drvStart(&TEST_ICU, NULL) == HAL_RET_SUCCESS);

  /* Both levels, all the events and only one of them.*/
  for (i = 0U; i < 10U; i++) {
    test_icu_edges(ICU_INPUT_ACTIVE_HIGH, ICU_EVENT_ALL, 1U);
    test_icu_edges(ICU_INPUT_ACTIVE_LOW, ICU_EVENT_ALL, 1U);
    test_icu_edges(ICU_INPUT_ACTIVE_HIGH, ICU_EVENT_WIDTH, 16U);
    test_icu_edges(ICU_INPUT_ACTIVE_LOW, ICU_EVENT_PERIOD, 16U);
  }

  /* Start within a pulse, its width is not reported.*/
  for (i = 0U; i < 2U; i++) {
    unsigned active = i ^ 1U;

    palWritePad(GPIOA, ICU_PAD, active);
    chThdSleepMilliseconds(1);
    CHECK(icu_start(active != 0U ? ICU_INPUT_ACTIVE_HIGH :
                                   ICU_INPUT_ACTIVE_LOW,
                    CH5_HCLK, 0U, ICU_EVENT_ALL) == HAL_RET_SUCCESS);
    t = edge(active ^ 1U, counter(), 5000U);
    t = edge(active, t, 5000U);
    chThdSleepMilliseconds(2);
    CHECK(calls == 0U);
    t = edge(active ^ 1U, t, 5000U) - t;
    chThdSleepMilliseconds(2);
    CHECK((calls == 1U) && is_near(icu_values[0], t, CH5_HCLK / 100U));
    icuStopCapture(&TEST_ICU);
  }

  /* Overflow with a static input, then a cycle. The signal is slower than
     the timeout in the first pulse, that cycle is not reported.*/
  palClearPad(GPIOA, ICU_PAD);
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, FREQUENCY, 1000U, ICU_EVENT_ALL) ==
        HAL_RET_SUCCESS);
  t = counter();
  while ((counter() - t) < (3500U * DIVIDER)) {
  }
  CHECK((calls == 3U) && (icu_events[2] == ICU_EVENT_OVERFLOW));
  t = edge(1U, counter(), 0U);
  t = edge(0U, t, 1500U * DIVIDER);
  CHECK((calls == 4U) && (icu_events[3] == ICU_EVENT_OVERFLOW));
  t0 = edge(1U, t, 500U * DIVIDER);
  t1 = edge(0U, t0, 300U * DIVIDER);
  t = edge(1U, t1, 300U * DIVIDER);
  while ((counter() - t) < (100U * DIVIDER)) {
  }
  CHECK((calls == 6U) && (icu_events[4] == ICU_EVENT_WIDTH) &&
        (icu_events[5] == ICU_EVENT_PERIOD));
  CHECK(is_near(icu_values[4] * DIVIDER, t1 - t0, 2U * DIVIDER));
  CHECK(is_near(icu_values[5] * DIVIDER, t - t0, 2U * DIVIDER));

  /* Notifications off and on again, a long gap is not reported.*/
  icuDisableNotifications(&TEST_ICU);
  CHECK(!icuAreNotificationsEnabledX(&TEST_ICU));
  calls = 0U;
  for (i = 0U; i < 30U; i++) {
    t = edge(i & 1U, counter(), 300U);
  }
  CHECK(calls == 0U);
  palClearPad(GPIOA, ICU_PAD);
  icuEnableNotifications(&TEST_ICU);
  t0 = edge(1U, counter(), 300U * DIVIDER);
  t = edge(0U, t0, 400U * DIVIDER);
  while ((counter() - t) < (100U * DIVIDER)) {
  }
  CHECK((calls == 1U) && (icu_events[0] == ICU_EVENT_WIDTH) &&
        is_near(icu_values[0] * DIVIDER, t - t0, 2U * DIVIDER));

  /* More edges than the FIFO can hold, then a cycle. The values must belong
     to a real pulse.*/
  calls = 0U;
  chSysLock();
  for (i = 0U; i < 30U; i++) {
    palWritePad(GPIOA, ICU_PAD, i & 1U);
    t = counter();
    while ((counter() - t) < 200U) {
    }
  }
  palClearPad(GPIOA, ICU_PAD);
  chSysUnlock();
  t0 = edge(1U, counter(), 300U * DIVIDER);
  t = edge(0U, t0, 350U * DIVIDER);
  while ((counter() - t) < (100U * DIVIDER)) {
  }
  CHECK((calls == 1U) && (icu_events[0] == ICU_EVENT_WIDTH) &&
        is_near(icu_values[0] * DIVIDER, t - t0, 2U * DIVIDER));
  icuStopCapture(&TEST_ICU);

  /* Polled overflow.*/
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, FREQUENCY, 1000U, 0U) ==
        HAL_RET_SUCCESS);
  t = counter();
  CHECK(icuWaitCapture(&TEST_ICU));
  CHECK(is_near(counter() - t, 1000U * DIVIDER, LATENCY));
  icuStopCapture(&TEST_ICU);
  drvStop(&TEST_ICU);
}

#if HAL_USE_GPT
static void gpt_cb_toggle(void *ip) {
  static uint32_t n;

  (void)ip;
  /* A pulse of one interval in three.*/
  n = n == 2U ? 0U : n + 1U;
  palWritePad(GPIOA, ICU_PAD, n == 0U ? 1U : 0U);
}
#endif

/* Polled captures of a continuous signal, from the PWM where it is on the
   same pad or from a GPT.*/
static void test_icu_signal(void) {
  uint32_t tolerance;
  unsigned i;

#if HAS_LOOPBACK == TRUE
  CHECK(pwm_start(FREQUENCY, 3000U, PWM_OUTPUT_ACTIVE_HIGH) ==
        HAL_RET_SUCCESS);
  pwmEnableChannel(&PWMDX, 0U, 1000U);
  tolerance = 0U;
#else
  CHECK(drvStart(&TEST_GPT, &gpt_config) == HAL_RET_SUCCESS);
  drvSetCallbackX(&TEST_GPT, gpt_cb_toggle);
  CHECK(gptStartContinuous(&TEST_GPT, 1000U) == HAL_RET_SUCCESS);
  tolerance = LATENCY;
#endif
  chThdSleepMilliseconds(100);

  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, CH5_HCLK, 0U, 0U) == HAL_RET_SUCCESS);
  for (i = 0U; i < 20U; i++) {
    CHECK(!icuWaitCapture(&TEST_ICU));
    CHECK(is_near(icuGetWidthX(&TEST_ICU), 1000U * DIVIDER, tolerance));
    CHECK(is_near(icuGetPeriodX(&TEST_ICU), 3000U * DIVIDER, tolerance));
    if (i == 10U) {
      /* The FIFO overflows.*/
      chThdSleepMilliseconds(300);
    }
  }
  icuStopCapture(&TEST_ICU);

  /* The same signal with notifications.*/
  CHECK(icu_start(ICU_INPUT_ACTIVE_LOW, FREQUENCY, 0U, ICU_EVENT_ALL) ==
        HAL_RET_SUCCESS);
  CHECK(wait_calls(STAMPS));
  for (i = 0U; i < STAMPS; i++) {
    CHECK(icu_events[i] == ((i & 1U) == 0U ? ICU_EVENT_WIDTH :
                                             ICU_EVENT_PERIOD));
    CHECK(is_near(icu_values[i], (i & 1U) == 0U ? 2000U : 3000U,
                  tolerance / DIVIDER));
  }
  icuStopCapture(&TEST_ICU);

#if HAS_LOOPBACK == TRUE
  /* Exact measures from two cycles up to the full period, one tick is one
     HCLK cycle. The timer does not see a pulse of one cycle.*/
  CHECK(pwm_start(CH5_HCLK, 50000U, PWM_OUTPUT_ACTIVE_HIGH) ==
        HAL_RET_SUCCESS);
  CHECK(icu_start(ICU_INPUT_ACTIVE_HIGH, CH5_HCLK, 0U, 0U) == HAL_RET_SUCCESS);
  for (i = 2U; i < 50000U; i = i < 5U ? i + 1U : (i * 2U) + 1U) {
    pwmEnableChannel(&PWMDX, 0U, i);
    /* Until the FIFO overflows, it holds four cycles.*/
    chThdSleepMilliseconds(20U + (300000000U / CH5_HCLK));
    CHECK(!icuWaitCapture(&TEST_ICU));
    CHECK(!icuWaitCapture(&TEST_ICU));
    CHECK(is_near(icuGetWidthX(&TEST_ICU), i, 0U));
    CHECK(is_near(icuGetPeriodX(&TEST_ICU), 50000U, 0U));
  }
  icuStopCapture(&TEST_ICU);
  drvStop(&PWMDX);
#else
  drvStop(&TEST_GPT);
#endif
  drvStop(&TEST_ICU);
}
#endif /* HAL_USE_ICU */

int main(void) {

  halInit();
  chSysInit();

  bsioObjectInit(&bsio1, &TEST_SIO, bsio1_ib, sizeof bsio1_ib,
                 bsio1_ob, sizeof bsio1_ob);
  (void)drvStart(&bsio1, NULL);
  chp = (BaseSequentialStream *)&bsio1.chn;
  chThdSleepMilliseconds(500);
  chprintf(chp, "\r\n=== Timers test, " PLATFORM_NAME ", HCLK %u\r\n",
           CH5_HCLK);

#if HAL_USE_GPT
  chprintf(chp, "GPT\r\n");
  chThdSleepMilliseconds(20);
  test_gpt(&TEST_GPT);
#if CH5_GPT_USE_TMR2 && CH5_GPT_USE_TMR3
  test_gpt(&GPTD2);
  test_gpt(&GPTD3);
  test_gpt_units();
#endif
#endif
#if HAL_USE_PWM
  chprintf(chp, "PWM\r\n");
  chThdSleepMilliseconds(20);
  test_pwm();
#endif
#if HAL_USE_ICU
  chprintf(chp, "ICU\r\n");
  chThdSleepMilliseconds(20);
  test_icu();
  test_icu_signal();
#endif

  chprintf(chp, "%u checks, %u failures, latency %u cycles\r\n", checks,
           failures, latency * DIVIDER);
  chprintf(chp, "=== Timers test %s\r\n", failures == 0U ? "PASS" : "FAIL");

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
