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
 * Embedded flash test of the CH5xx devices. It starts on its own and
 * reports on the UART of the board at 115200 baud, 8N1: the checks of the
 * driver first, then the MFS test suite.
 * It erases the last three sectors of the code flash and, where the device
 * has one, the whole data flash. No wiring is required besides the UART.
 */

#include <string.h>

#include "ch.h"
#include "hal.h"

#include "oop_chprintf.h"
#include "hal_mfs.h"
#include "mfs_test_root.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#if CH5_SIO_USE_UART1 == TRUE
#define TEST_SIO                SIOD1
#else
#define TEST_SIO                SIOD0
#endif

#define SECTOR                  CH5_EFL_SECTOR_SIZE
#define CODE_SECTORS            (CH5_CODE_FLASH_SIZE / SECTOR)
#define CODE_SECTOR             (CODE_SECTORS - 3U)

/* MFS works on the data flash where there is one.*/
#if CH5_HAS_DATA_FLASH == TRUE
#define MFS_EFL                 EFLD2
#define MFS_SECTOR              0U
#else
#define MFS_EFL                 EFLD1
#define MFS_SECTOR              (CODE_SECTORS - 2U)
#endif

#define CYCLES                  20U
#define COUNTS_US               (CH5_HCLK / 1000000U)

#define CHECK(c)                check((c), __LINE__)

/*===========================================================================*/
/* Test data.                                                                */
/*===========================================================================*/

const MFSConfig mfscfg1 = {
  .flashp           = (BaseFlash *)&MFS_EFL,
  .erased           = 0xFFFFFFFFU,
  .bank_size        = SECTOR,
  .bank0_start      = MFS_SECTOR,
  .bank0_sectors    = 1U,
  .bank1_start      = MFS_SECTOR + 1U,
  .bank1_sectors    = 1U
};

static const hal_efl_config_t mapped_config = {
  .mapped           = true
};

/* A source in flash, which is offline while it is programmed.*/
static const uint8_t flash_source[] =
  "The quick brown fox jumps over the lazy dog, then over 64 bytes. ABCDEF";

static hal_buffered_sio_c bsio1;
static uint8_t bsio1_ib[16];
static uint8_t bsio1_ob[128];
static BaseSequentialStream *chp;

static uint8_t model[600];
static uint8_t data[600];
static unsigned failures;
static uint32_t erase_max, program_max;
static uint32_t rnd = 1U;

/*===========================================================================*/
/* Test code.                                                                */
/*===========================================================================*/

static void check(bool ok, unsigned line) {
  uint32_t mstatus;

  if (!ok) {
    failures++;
    chprintf(chp, "FAILED line %u\r\n", line);
  }

  /* The interrupts must be enabled after every operation.*/
  __asm__ volatile ("csrr %0, mstatus" : "=r" (mstatus));
  if ((mstatus & 8U) == 0U) {
    failures++;
    chprintf(chp, "FAILED line %u, interrupts disabled\r\n", line);
  }
}

static uint32_t counter(void) {

  return (uint32_t)HAL_LLD_GET_CNT_VALUE();
}

static uint32_t next_random(void) {

  rnd = (rnd * 1664525U) + 1013904223U;
  return rnd >> 8;
}

static flash_error_t erase(hal_efl_driver_c *eflp, flash_sector_t sector) {
  flash_error_t err;
  uint32_t t;

  t   = counter();
  err = flashStartEraseSector(eflp, sector);
  t   = counter() - t;
  if (t > erase_max) {
    erase_max = t;
  }
  if (err == FLASH_NO_ERROR) {
    err = flashQueryErase(eflp, NULL);
  }
  return err;
}

static flash_error_t program(hal_efl_driver_c *eflp, flash_offset_t offset,
                             size_t n, const uint8_t *pp) {
  flash_error_t err;
  uint32_t t;

  t   = counter();
  err = flashProgram(eflp, offset, n, pp);
  t   = counter() - t;
  if ((n == 256U) && (t > program_max)) {
    program_max = t;
  }
  return err;
}

/* Compares an area with the model.*/
static bool matches(hal_efl_driver_c *eflp, flash_offset_t offset,
                    size_t n) {

  memset(data, 0x55, sizeof data);
  return (flashRead(eflp, offset, n, data) == FLASH_NO_ERROR) &&
         (memcmp(data, model, n) == 0);
}

static void test_cells(hal_efl_driver_c *eflp, flash_sector_t sector) {
  static const struct {
    uint16_t                offset;
    uint16_t                size;
  } spans[] = {
    {0U, 1U}, {3U, 2U}, {7U, 1U}, {9U, 70U}, {127U, 130U}, {300U, 256U},
    {599U, 1U}
  };
  const flash_descriptor_t *dp = flashGetDescriptor(eflp);
  flash_offset_t base = (flash_offset_t)sector * SECTOR;
  flash_error_t err;
  uint8_t b;
  unsigned i, j;

  CHECK((dp->attributes & (FLASH_ATTR_ERASED_IS_ONE |
                           FLASH_ATTR_MEMORY_MAPPED)) ==
        FLASH_ATTR_ERASED_IS_ONE);
  CHECK(dp->sectors_count * dp->sectors_size == dp->size);

  /* An erased sector.*/
  CHECK(erase(eflp, sector) == FLASH_NO_ERROR);
  CHECK(flashVerifyErase(eflp, sector) == FLASH_NO_ERROR);
  memset(model, 0xFF, sizeof model);
  CHECK(matches(eflp, base, sizeof model));
  CHECK(matches(eflp, base + SECTOR - sizeof model, sizeof model));

  /* Requests of any size and alignment, the other bytes stay erased.*/
  for (i = 0U; i < sizeof spans / sizeof spans[0]; i++) {
    for (j = 0U; j < spans[i].size; j++) {
      model[spans[i].offset + j] = (uint8_t)next_random();
    }
    CHECK(program(eflp, base + spans[i].offset, spans[i].size,
                  &model[spans[i].offset]) == FLASH_NO_ERROR);
    CHECK(matches(eflp, base, sizeof model));
  }
  CHECK(flashVerifyErase(eflp, sector) == FLASH_ERROR_VERIFY);

  /* Bits can be cleared later. Setting them is refused, the memory of the
     CH592 does it by rewriting the page.*/
  b = 0xF0U;
  CHECK(program(eflp, base + 1000U, 1U, &b) == FLASH_NO_ERROR);
  b = 0x30U;
  CHECK(program(eflp, base + 1000U, 1U, &b) == FLASH_NO_ERROR);
  b = 0x31U;
  err = program(eflp, base + 1000U, 1U, &b);
  CHECK((err == FLASH_NO_ERROR) || (err == FLASH_ERROR_PROGRAM));
  CHECK((flashRead(eflp, base + 1000U, 1U, &b) == FLASH_NO_ERROR) &&
        (b == (err == FLASH_NO_ERROR ? 0x31U : 0x30U)));

  /* A source in flash.*/
  memcpy(model, flash_source, sizeof flash_source);
  CHECK(program(eflp, base + 1025U, sizeof flash_source, flash_source) ==
        FLASH_NO_ERROR);
  CHECK(matches(eflp, base + 1025U, sizeof flash_source));

  CHECK(erase(eflp, sector) == FLASH_NO_ERROR);
  CHECK(flashVerifyErase(eflp, sector) == FLASH_NO_ERROR);
}

static void test_mapped(hal_efl_driver_c *eflp, flash_sector_t sector) {
  const uint8_t *p = (const uint8_t *)((uint32_t)sector * SECTOR);
  flash_offset_t base = (flash_offset_t)sector * SECTOR;
  uint32_t word;
  unsigned i;

  CHECK(drvStart(eflp, &mapped_config) == HAL_RET_SUCCESS);
  CHECK(flashGetDescriptor(eflp)->attributes == FLASH_ATTR_MEMORY_MAPPED);

  CHECK(erase(eflp, sector) == FLASH_NO_ERROR);
  CHECK(flashVerifyErase(eflp, sector) == FLASH_NO_ERROR);
  memcpy(&word, p, 4U);
  CHECK(word == CH5_EFL_MAPPED_ERASED);

  /* The data is readable by the CPU as it was written.*/
  for (i = 0U; i < sizeof model; i++) {
    model[i] = (uint8_t)next_random();
  }
  CHECK(program(eflp, base + 4U, 256U, model) == FLASH_NO_ERROR);
  CHECK(program(eflp, base + 260U, sizeof model - 256U, &model[256]) ==
        FLASH_NO_ERROR);
  CHECK(memcmp(p + 4U, model, sizeof model) == 0);
  CHECK(matches(eflp, base + 4U, sizeof model));
  memcpy(&word, p, 4U);
  CHECK(word == CH5_EFL_MAPPED_ERASED);

  /* Refused requests leave the memory unchanged.*/
  word = 0U;
  CHECK(program(eflp, base + 4U, 4U, (const uint8_t *)&word) ==
        FLASH_ERROR_PROGRAM);
  CHECK(program(eflp, base + 2049U, 4U, (const uint8_t *)&word) ==
        FLASH_ERROR_PROGRAM);
  CHECK(program(eflp, base + 2048U, 3U, (const uint8_t *)&word) ==
        FLASH_ERROR_PROGRAM);
  CHECK(matches(eflp, base + 4U, sizeof model));
  memcpy(&word, p + 2048U, 4U);
  CHECK(word == CH5_EFL_MAPPED_ERASED);

  /* The views differ.*/
  drvStop(eflp);
  CHECK(drvStart(eflp, NULL) == HAL_RET_SUCCESS);
  CHECK(!matches(eflp, base + 4U, sizeof model));
  CHECK(erase(eflp, sector) == FLASH_NO_ERROR);
}

static void test_cycles(hal_efl_driver_c *eflp, flash_sector_t sector) {
  flash_offset_t base = (flash_offset_t)sector * SECTOR;
  systime_t start = chVTGetSystemTimeX();
  uint32_t t = counter();
  unsigned i, j;

  for (i = 0U; i < CYCLES; i++) {
    for (j = 0U; j < 256U; j++) {
      model[j] = (uint8_t)next_random();
    }
    CHECK(erase(eflp, sector) == FLASH_NO_ERROR);
    for (j = 0U; j < SECTOR; j += 256U) {
      CHECK(program(eflp, base + j, 256U, model) == FLASH_NO_ERROR);
    }
    for (j = 0U; j < SECTOR; j += 256U) {
      CHECK(matches(eflp, base + j, 256U));
    }
  }

  /* The ticks that became due during the erases have been served.*/
  t = (counter() - t) / (CH5_HCLK / 1000U);
  i = (unsigned)TIME_I2MS(chVTTimeElapsedSinceX(start));
  chprintf(chp, "Cycles in %u ms, system time %u ms\r\n", t, i);
  CHECK((i <= t + 2U) && (i + 2U >= t));
}

int main(void) {
  hal_efl_driver_c *eflp = &EFLD1;
  bool ok;

  halInit();
  chSysInit();

  bsioObjectInit(&bsio1, &TEST_SIO, bsio1_ib, sizeof bsio1_ib,
                 bsio1_ob, sizeof bsio1_ob);
  (void)drvStart(&bsio1, NULL);
  chp = (BaseSequentialStream *)&bsio1.chn;
  chThdSleepMilliseconds(500);
  chprintf(chp, "\r\n=== EFL test, " PLATFORM_NAME "\r\n");

  CHECK(drvStart(eflp, NULL) == HAL_RET_SUCCESS);
  CHECK(flashStartEraseAll(eflp) == FLASH_ERROR_UNIMPLEMENTED);
  test_cells(eflp, CODE_SECTOR);
  drvStop(eflp);
  test_mapped(eflp, CODE_SECTOR);
  test_cycles(eflp, CODE_SECTOR);
#if CH5_HAS_DATA_FLASH == TRUE
  eflp = &EFLD2;
  CHECK(drvStart(eflp, &mapped_config) == HAL_RET_CONFIG_ERROR);
  CHECK(drvStart(eflp, NULL) == HAL_RET_SUCCESS);
  CHECK(flashStartEraseAll(eflp) == FLASH_NO_ERROR);
  CHECK(flashQueryErase(eflp, NULL) == FLASH_NO_ERROR);
  test_cells(eflp, 0U);
  test_cells(eflp, (CH5_DATA_FLASH_SIZE / SECTOR) - 1U);
  test_cycles(eflp, 0U);
#endif
  chprintf(chp, "Sector erase %u us, 256 bytes program %u us\r\n",
           erase_max / COUNTS_US, program_max / COUNTS_US);
  chprintf(chp, "Driver checks: %u failures\r\n", failures);

  ok = !test_execute(chp, &mfs_test_suite) && (failures == 0U);
  chprintf(chp, "\r\n=== EFL test %s\r\n", ok ? "PASS" : "FAIL");

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
