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

/**
 * @file    ch_test_time.h
 * @brief   Timing helpers for RT and NIL tests.
 */

#ifndef CH_TEST_TIME_H
#define CH_TEST_TIME_H

#include "ch.h"

/*
 * Leave half a counter period for wake-up latency and test tolerances.
 * Limit a repeated step before narrowing to sysinterval_t. In particular,
 * TIME_MS2I() itself can already have wrapped on a 16-bit interval build.
 */
#define TEST_TIME_LIMIT             (TIME_MAX_SYSTIME / 2U)
#define TEST_MS_TICKS(ms)                                                   \
  (((uint64_t)(ms) * CH_CFG_ST_FREQUENCY + 999U) / 1000U)
#define TEST_STEP_MS(ms, count)                                             \
  ((sysinterval_t)(TEST_MS_TICKS(ms) > TEST_TIME_LIMIT / (count) ?          \
                   TEST_TIME_LIMIT / (count) : TEST_MS_TICKS(ms)))
#define TEST_MS2I(ms)               TEST_STEP_MS(ms, 1U)

/*
 * Keep testing the sleep conversion macros in their original units.
 * Both the conversion numerator (including rounding) and the final
 * interval must fit. Zero means that even one unit is too long.
 */
static inline uint32_t test_sleep_units(uint32_t requested, uint32_t scale) {
  uint64_t limit = ((time_conv_t)-1 - (scale - 1U)) / CH_CFG_ST_FREQUENCY;
#if CH_CFG_ST_RESOLUTION == 16
  uint64_t units = ((uint64_t)TEST_TIME_LIMIT * scale) / CH_CFG_ST_FREQUENCY;

  if (limit > units) {
    limit = units;
  }
#endif

  return requested > limit ? (uint32_t)limit : requested;
}

/*
 * Preserve the duration of unmeasured sleeps, including the round-robin
 * benchmark, even if one sysinterval_t cannot hold the entire delay.
 */
static inline void test_sleep_ticks(uint64_t ticks) {

  while (ticks > TIME_MAX_INTERVAL / 2U) {
    chThdSleep(TIME_MAX_INTERVAL / 2U);
    ticks -= TIME_MAX_INTERVAL / 2U;
  }
  if (ticks > 0U) {
    chThdSleep((sysinterval_t)ticks);
  }
}

/*
 * Accumulate elapsed ticks across wraps. Sample at intervals shorter
 * than one counter period, including when sysinterval_t is only 16 bits.
 */
typedef struct {
  systime_t last;
  uint32_t elapsed;
} test_benchmark_t;

static inline void test_benchmark_start(test_benchmark_t *bp, systime_t now) {

  bp->last = now;
  bp->elapsed = 0U;
}

static inline uint32_t test_benchmark_elapsed(test_benchmark_t *bp) {
  systime_t now = chVTGetSystemTimeX();

  bp->elapsed += (uint32_t)chTimeDiffX(bp->last, now);
  bp->last = now;
  return bp->elapsed;
}

static inline bool test_benchmark_running(test_benchmark_t *bp) {

#if (CH_CFG_ST_RESOLUTION == 16) && (CH_CFG_ST_FREQUENCY > 32767)
  return test_benchmark_elapsed(bp) < CH_CFG_ST_FREQUENCY;
#else
  /* Keep the single subtraction in the common one-second benchmark loop.*/
  return chVTTimeElapsedSinceX(bp->last) < CH_CFG_ST_FREQUENCY;
#endif
}

#endif /* CH_TEST_TIME_H */
