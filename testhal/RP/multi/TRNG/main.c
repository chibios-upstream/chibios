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
 * Test of the RP2350 TRNG driver, no wiring is required. The results are
 * printed on the console, 115200-8-N-1.
 */

#include <string.h>

#include "ch.h"
#include "hal.h"
#include "chprintf.h"

#include "portab.h"

#define TEST_GUARD                          0xA5U
#define TEST_BLOCK                          4096U

static uint8_t buf1[TEST_BLOCK + 1U];
static uint8_t buf2[TEST_BLOCK + 1U];
static BaseSequentialStream *const chp =
                            (BaseSequentialStream *)&PORTAB_SIO_CONSOLE;
static unsigned failures;

/*
 * Sampling on every clock cycle, the health checks reject nearly all data.
 */
static const TRNGConfig bad_cfg = {
  .rnd_src_sel  = 0U,
  .sample_cnt1  = 1U
};

/*
 * Not accepted by the driver.
 */
static const TRNGConfig invalid_cfg = {
  .rnd_src_sel  = 0U,
  .sample_cnt1  = 0U
};

/*
 * Longest oscillator and slower sampling.
 */
static const TRNGConfig slow_cfg = {
  .rnd_src_sel  = 3U,
  .sample_cnt1  = 1000U
};

static void check(bool condition, const char *name) {

  chprintf(chp, "%s: %s\r\n", condition ? "PASS" : "FAIL", name);
  if (!condition) {
    failures++;
  }
}

/*
 * Generates into buf1, the byte after the requested ones must not change.
 */
static bool generate(size_t size) {

  memset(buf1, 0, sizeof buf1);
  buf1[size] = TEST_GUARD;

  return !trngGenerate(&TRNGD1, size, buf1) && (buf1[size] == TEST_GUARD);
}

static void test_sizes(void) {
  static const size_t sizes[] = {0U, 1U, 2U, 4U, 15U, 23U, 24U, 25U, 100U};
  bool ok;
  unsigned i;

  ok = true;
  for (i = 0U; i < sizeof sizes / sizeof sizes[0]; i++) {
    ok = generate(sizes[i]) && ok;
  }
  check(ok, "request sizes");
}

static void test_data(void) {
  systime_t start;
  sysinterval_t time;
  unsigned i, j, ones, repeated;
  bool ok;

  start = chVTGetSystemTimeX();
  ok    = generate(TEST_BLOCK);
  time  = chTimeDiffX(start, chVTGetSystemTimeX());
  memcpy(buf2, buf1, sizeof buf2);
  check(ok, "4096 bytes");
  chprintf(chp, "      %u us\r\n", (unsigned)TIME_I2US(time));

  /* Plausibility only: number of ones within six standard deviations and no
     word equal to the previous one.*/
  ones     = 0U;
  repeated = 0U;
  for (i = 0U; i < TEST_BLOCK; i++) {
    for (j = 0U; j < 8U; j++) {
      ones += (buf1[i] >> j) & 1U;
    }
  }
  for (i = 4U; i < TEST_BLOCK; i += 4U) {
    if (memcmp(&buf1[i - 4U], &buf1[i], 4U) == 0) {
      repeated++;
    }
  }
  chprintf(chp, "      %u ones of %u, %u repeated words\r\n",
           ones, TEST_BLOCK * 8U, repeated);
  check((ones > (TEST_BLOCK * 4U) - 543U) &&
        (ones < (TEST_BLOCK * 4U) + 543U) &&
        (repeated == 0U), "data plausibility");

  ok = generate(32U);
  check(ok && (memcmp(buf1, buf2, 32U) != 0), "different data");
  chprintf(chp, "      ");
  for (i = 0U; i < 32U; i++) {
    chprintf(chp, "%02x", buf1[i]);
  }
  chprintf(chp, "\r\n");
}

/*
 * The health checks reject the data, an autocorrelation error stops the TRNG
 * until its reset. The driver has to return in any case and has to work
 * afterward. Some data could be accepted, so the result is only reported.
 */
static void test_rejection(void) {
  systime_t start;
  sysinterval_t time;
  bool err;

  check(trngStart(&TRNGD1, &bad_cfg) == HAL_RET_SUCCESS, "start, bad source");
  start = chVTGetSystemTimeX();
  err   = trngGenerate(&TRNGD1, 32U, buf1);
  time  = chTimeDiffX(start, chVTGetSystemTimeX());
  chprintf(chp, "      %s in %u us\r\n", err ? "error" : "data",
           (unsigned)TIME_I2US(time));

  check((trngStart(&TRNGD1, NULL) == HAL_RET_SUCCESS) && generate(32U),
        "recovery");
}

static void test_configurations(void) {

  trngStop(&TRNGD1);
  check((trngStart(&TRNGD1, &invalid_cfg) == HAL_RET_CONFIG_ERROR) &&
        (TRNGD1.state == TRNG_STOP), "invalid configuration");
  check((trngStart(&TRNGD1, &slow_cfg) == HAL_RET_SUCCESS) && generate(32U),
        "slow configuration");
  trngStop(&TRNGD1);
  check((trngStart(&TRNGD1, NULL) == HAL_RET_SUCCESS) && generate(32U),
        "restart");
  trngStop(&TRNGD1);
}

/*
 * Application entry point.
 */
int main(void) {

  /*
   * System initializations.
   * - HAL initialization, this also initializes the configured device drivers
   *   and performs the board-specific initializations.
   * - Kernel initialization, the main() function becomes a thread and the
   *   RTOS is active.
   */
  halInit();
  chSysInit();

  /* Board-dependent setup code.*/
  portab_setup();
  sioStart(&PORTAB_SIO_CONSOLE, NULL);

  chprintf(chp, "\r\n*** TRNG test\r\n");
  check(trngStart(&TRNGD1, NULL) == HAL_RET_SUCCESS, "start");
  test_sizes();
  test_data();
  test_rejection();
  test_configurations();

  if (failures == 0U) {
    chprintf(chp, "*** ALL TESTS PASSED\r\n");
  }
  else {
    chprintf(chp, "*** %u TESTS FAILED\r\n", failures);
  }

  /* Slow blinking on success, fast on failure.*/
  while (true) {
    palToggleLine(PORTAB_LINE_LED1);
    chThdSleepMilliseconds(failures == 0U ? 500 : 100);
  }
}
