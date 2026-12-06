/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.
    SPDX-License-Identifier: Apache-2.0
*/

/*
 * CH32V205 EFL driver test. It uses sectors 120 to 127, the top 16kB of the
 * flash, writes its findings to efl_log and parks with the interrupts
 * disabled, where a debug probe can read the record.
 *
 * A timer interrupt runs during the program and erase tests, in the
 * advanced interrupt mode it is a fast interrupt with its handler in RAM,
 * entered without any fetch from the flash. It counts its entries that see
 * the controller busy: the driver must mask it during every operation. The
 * build option EFL_TEST_UNMASKED programs one page without masking it, as a
 * negative control: the masking check must fail.
 *
 * In the compact mode the handler is reached through the vector table in
 * the flash, and a fetch from the flash waits while the controller is busy:
 * an entry there cannot see BSY set whether masked or not, the busy count
 * proves the masking in the advanced mode only. The gap measured over a
 * multi-page program call shows in both modes that the interrupt is served
 * between two pages.
 */

#include <string.h>

#include "hal.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#if !defined(EFL_TEST_UNMASKED)
#define EFL_TEST_UNMASKED       FALSE
#endif

#define ADVANCED_MODE           (RISCV_QINGKE_SIMPLIFIED_PRIORITY == FALSE)

/* In the compact mode the kernel lock masks the timer interrupt too, the
   negative control would show nothing.*/
#if (EFL_TEST_UNMASKED == TRUE) && !ADVANCED_MODE
#error "the negative control needs the advanced interrupt mode"
#endif

#define EFL_LOG_MAGIC           0x5445464CU
#define TEST_FIRST_SECTOR       120U
#define TEST_SECTORS            8U
#define CYCLE_FIRST_SECTOR      124U
#define CYCLE_SECTORS           4U
#define CYCLES                  200U
#define CYCLE_SEED              100U

#define PAGE                    CH32_FLASH_PAGE_SIZE
#define SECTOR                  CH32_FLASH_SECTOR_SIZE

/* Timer interrupt period, in timer clock cycles.*/
#define STORM_RELOAD            7199U

/* SysTick counts per microsecond.*/
#define COUNTS_US               (CH32_HCLK / 1000000U)

/* Interrupt latency allowed above the longest single operation.*/
#define LATENCY_SLACK           (200U * COUNTS_US)

/* Longest masked window allowed whatever was measured: the datasheet
   maximum of a sector erase, 7.5ms.*/
#define LATENCY_CAP             (7500U * COUNTS_US)

/* Longest masked window allowed during a multi-page program call: the
   datasheet maximum of one page program, 2.5ms.*/
#define PAGE_CAP                (2500U * COUNTS_US)

/* Longest wait for timer interrupt entries.*/
#define ENTRIES_TIMEOUT         (10000U * COUNTS_US)

/* A request of erased bytes only does not program: its call is short.*/
#define BLANK_CALL_MAX          (200U * COUNTS_US)

/* SysTick counts per kernel tick.*/
#define TICK_COUNTS             (CH32_HCLK / CH_CFG_ST_FREQUENCY)

/* Failure bits, the names are in tests/read_efl.py.*/
#define FAIL_DESCRIPTOR         (1U << 0)
#define FAIL_LOCK               (1U << 1)
#define FAIL_START              (1U << 2)
#define FAIL_ERASE              (1U << 3)
#define FAIL_PROGRAM            (1U << 4)
#define FAIL_READBACK           (1U << 5)
#define FAIL_NEIGHBOURS         (1U << 6)
#define FAIL_REFUSAL            (1U << 7)
#define FAIL_MASK               (1U << 8)
#define FAIL_LATENCY            (1U << 9)
#define FAIL_TICKS              (1U << 10)
#define FAIL_IRQ_STATE          (1U << 11)
#define FAIL_STORM              (1U << 12)
#define FAIL_ERASE_ALL          (1U << 13)
#define FAIL_HSI                (1U << 14)
#define FAIL_IMAGE              (1U << 15)
#define FAIL_BLANK_REQUEST      (1U << 16)
#define FAIL_VERIFY             (1U << 17)
#define FAIL_REWRITE            (1U << 18)

/* Phases completed, the reader requires those of the image's mode.*/
#define PH_DESCRIPTOR           (1U << 0)
#define PH_LOCK                 (1U << 1)
#define PH_HSI                  (1U << 2)
#define PH_ERASE                (1U << 3)
#define PH_PROGRAM              (1U << 4)
#define PH_VERIFY               (1U << 5)
#define PH_UNALIGNED            (1U << 6)
#define PH_BLANK_REQUEST        (1U << 7)
#define PH_REFUSAL              (1U << 8)
#define PH_UNMASKED             (1U << 9)
#define PH_CYCLES               (1U << 10)
#define PH_CLEANUP              (1U << 11)
#define PH_FINAL                (1U << 12)
#define PH_REWRITE              (1U << 13)

#define RAMFN                   __attribute__((noipa, section(".ramtext")))

/*===========================================================================*/
/* Test record.                                                              */
/*===========================================================================*/

struct efl_log {
  uint32_t      magic;
  uint32_t      status;             /* 0 running, 1 done and parked.*/
  uint32_t      fail_mask;
  uint32_t      fail_line;          /* Line of the first failed check.*/
  uint32_t      fail_count;
  uint32_t      checks;
  uint32_t      mode;               /* Bit 0 advanced, 1 rewritable,
                                       2 unmasked negative control.*/
  uint32_t      hclk;
  uint32_t      last_error;         /* Last unexpected driver error.*/
  uint32_t      prog_count;         /* One page programs, SysTick counts.*/
  uint32_t      prog_min;
  uint32_t      prog_max;
  uint32_t      erase_count;        /* Sector erases, SysTick counts.*/
  uint32_t      erase_min;
  uint32_t      erase_max;
  uint32_t      op_max;             /* Longest driver call.*/
  uint32_t      cycles;             /* Cycles passed whole.*/
  uint32_t      isr_count;
  uint32_t      isr_bsy;            /* Entries that saw the controller busy.*/
  uint32_t      isr_max_gap;        /* Longest time between two entries.*/
  uint32_t      isr_in_unmasked;    /* Entries during the negative control.*/
  uint32_t      ticks_expected;
  uint32_t      ticks_counted;
  uint32_t      irq_state_bad;      /* MIE clear or threshold set after a
                                       driver call.*/
  uint32_t      phases;
  uint32_t      image_end;          /* End of the image in the flash.*/
  uint32_t      blank_call;         /* Request of erased bytes only.*/
  uint32_t      isr_bsy_unmasked;   /* Busy entries during the negative
                                       control.*/
  uint32_t      multi_gap;          /* Longest gap during the whole sector
                                       program calls.*/
  uint32_t      gap_windows;        /* Whole sector calls measured whole.*/
};

volatile struct efl_log efl_log __attribute__((section(".noinit"), used));

/* End of the flash image, from the linker script.*/
extern uint8_t __textdata_base__[], __data_base__[], __data_end__[];

/*===========================================================================*/
/* Test local variables.                                                     */
/*===========================================================================*/

static uint8_t buf[SECTOR];
static uint8_t snap[SECTOR];
static uint8_t rdbuf[SECTOR];
static uint8_t ref[SECTOR];
static const uint8_t zeros[PAGE];

static volatile uint32_t isr_last;
static volatile bool isr_started;

static uint32_t tk_cnt_last;
static systime_t tk_sys_last;
static uint64_t tk_counts;

/*===========================================================================*/
/* Checks.                                                                   */
/*===========================================================================*/

#define CHECK(cond, bit) check_result((cond), (bit), __LINE__)

static bool check_result(bool ok, uint32_t bit, uint32_t line) {

  efl_log.checks++;
  if (!ok) {
    if (efl_log.fail_count == 0U) {
      efl_log.fail_line = line;
    }
    efl_log.fail_mask |= bit;
    efl_log.fail_count++;
  }

  return ok;
}

/* MIE cleared, the fast interrupts included, the previous bit returned.*/
static uint32_t mie_save(void) {
  uint32_t mstatus;

  __asm__ volatile ("csrrci %0, mstatus, 8" : "=r" (mstatus) : : "memory");

  return mstatus & 8U;
}

static void mie_restore(uint32_t mie) {

  if (mie != 0U) {
    __asm__ volatile ("csrsi mstatus, 8" : : : "memory");
  }
}

static void check_irq_state(void) {
  uint32_t mstatus;

  __asm__ volatile ("csrr %0, mstatus" : "=r" (mstatus));
  if ((mstatus & 8U) == 0U) {
    efl_log.irq_state_bad++;
  }
#if ADVANCED_MODE
  if (QINGKE_PFIC(QINGKE_PFIC_ITHRESDR) != 0U) {
    efl_log.irq_state_bad++;
  }
#endif
}

/*===========================================================================*/
/* Timer interrupt.                                                          */
/*===========================================================================*/

/* Runs from RAM, reads peripherals and RAM only.*/
RAMFN __attribute__((used)) static void storm_body(void) {
  uint32_t now, gap;

  now = QINGKE_STK(QINGKE_STK_CNT);
  TIM2->INTFR = 0U;
  if ((FLASH->STATR & FLASH_STATR_BSY) != 0U) {
    efl_log.isr_bsy++;
  }
  if (isr_started) {
    gap = now - isr_last;
    if (gap > efl_log.isr_max_gap) {
      efl_log.isr_max_gap = gap;
    }
  }
  isr_last    = now;
  isr_started = true;
  efl_log.isr_count++;
}

#if ADVANCED_MODE
/* Fast interrupt entry, in RAM: the VTF channel jumps here directly.*/
__attribute__((section(".ramtext"), naked, used, aligned(4)))
static void storm_fast_entry(void) {

  __asm__ ("call    storm_body\n\tmret");
}
#else
CH_IRQ_HANDLER(VectorB0) {

  CH_IRQ_PROLOGUE();
  storm_body();
  CH_IRQ_EPILOGUE();
}
#endif

static void storm_start(void) {

  RCC->PB1PCENR  |= RCC_PB1PCENR_TIM2EN;
  TIM2->CTLR1     = 0U;
  TIM2->PSC       = 0U;
  TIM2->ATRLR     = STORM_RELOAD;
  TIM2->CNT       = 0U;
  TIM2->INTFR     = 0U;
  TIM2->DMAINTENR = GPTM_DMAINTENR_UIE;
#if ADVANCED_MODE
  pficEnableFastVector(0U, TIM2_IRQn, 0U, storm_fast_entry);
#else
  pficEnableVector(TIM2_IRQn, 3U);
#endif
  TIM2->CTLR1     = GPTM_CTLR1_CEN;
}

static void storm_stop(void) {

  TIM2->CTLR1     = 0U;
  TIM2->DMAINTENR = 0U;
#if ADVANCED_MODE
  pficDisableFastVector(0U, TIM2_IRQn);
#else
  pficDisableVector(TIM2_IRQn);
#endif
  TIM2->INTFR     = 0U;
}

#if EFL_TEST_UNMASKED == TRUE
/* The driver's program sequence without its interrupt masking.*/
RAMFN static void unmasked_program_page(volatile uint32_t *dst,
                                        const uint32_t *src) {
  unsigned i;

  while ((FLASH->STATR & FLASH_STATR_BSY) != 0U) {
  }
  FLASH->STATR = FLASH_STATR_EOP | FLASH_STATR_WRPRTERR |
                 FLASH_STATR_FWAKE_FLAG;
  FLASH->CTLR |= FLASH_CTLR_FTPG;
  FLASH->CTLR |= FLASH_CTLR_BUFRST;
  while ((FLASH->STATR & FLASH_STATR_BSY) != 0U) {
  }
  FLASH->STATR = FLASH_STATR_EOP | FLASH_STATR_FWAKE_FLAG;
  for (i = 0U; i < PAGE / 4U; i++) {
    dst[i] = src[i];
    FLASH->CTLR |= FLASH_CTLR_BUFLOAD;
    while ((FLASH->STATR & FLASH_STATR_BSY) != 0U) {
    }
  }
  FLASH->ADDR = (uint32_t)dst;
  FLASH->CTLR |= FLASH_CTLR_STRT;
  while ((FLASH->STATR & FLASH_STATR_BSY) != 0U) {
  }
  FLASH->STATR = FLASH_STATR_EOP | FLASH_STATR_WRPRTERR |
                 FLASH_STATR_FWAKE_FLAG;
  FLASH->CTLR &= ~FLASH_CTLR_FTPG;
}
#endif

/*===========================================================================*/
/* Kernel ticks against the SysTick.                                         */
/*===========================================================================*/

/* Sampled at least every 20s, the SysTick wraps in 29s at 144MHz.*/
static void ticks_sample(bool first) {
  syssts_t sts;
  uint32_t cnt;
  systime_t now;

  sts = chSysGetStatusAndLockX();
  cnt = QINGKE_STK(QINGKE_STK_CNT);
  now = chVTGetSystemTimeX();
  chSysRestoreStatusX(sts);

  if (!first) {
    tk_counts += cnt - tk_cnt_last;
    efl_log.ticks_counted += (uint32_t)chTimeDiffX(tk_sys_last, now);
  }
  tk_cnt_last = cnt;
  tk_sys_last = now;
}

/*===========================================================================*/
/* Driver calls, timed.                                                      */
/*===========================================================================*/

static void record_op(uint32_t dt) {

  if (dt > efl_log.op_max) {
    efl_log.op_max = dt;
  }
  check_irq_state();
}

static flash_error_t prog_timed(flash_offset_t offset, size_t n,
                                const uint8_t *p, uint32_t *dtp) {
  uint32_t t0, dt;
  flash_error_t err;

  t0  = QINGKE_STK(QINGKE_STK_CNT);
  err = flsProgram(&EFLD1.fls, offset, n, p);
  dt  = QINGKE_STK(QINGKE_STK_CNT) - t0;
  record_op(dt);
  if ((n == PAGE) && ((offset % PAGE) == 0U) && (err == FLASH_NO_ERROR)) {
    efl_log.prog_count++;
    if ((efl_log.prog_min == 0U) || (dt < efl_log.prog_min)) {
      efl_log.prog_min = dt;
    }
    if (dt > efl_log.prog_max) {
      efl_log.prog_max = dt;
    }
  }
  if (dtp != NULL) {
    *dtp = dt;
  }

  return err;
}

static flash_error_t prog(flash_offset_t offset, size_t n, const uint8_t *p) {

  return prog_timed(offset, n, p, NULL);
}

/* Waits for n more timer interrupt entries, at most 10ms: a driver that
   left the interrupts masked fails the check instead of hanging the test.*/
static bool wait_entries(uint32_t n) {
  uint32_t entries, t0;

  entries = efl_log.isr_count;
  t0 = QINGKE_STK(QINGKE_STK_CNT);
  while (efl_log.isr_count - entries < n) {
    if (QINGKE_STK(QINGKE_STK_CNT) - t0 > ENTRIES_TIMEOUT) {
      return CHECK(false, FAIL_STORM);
    }
  }

  return true;
}

/* A multi-page program call with the longest interrupt gap of its own
   measured: the interrupt is served between two pages, no gap is longer
   than one page program. The measurement opens after an entry and closes
   after two more, the gaps across both ends of the call are counted. A
   window that is not observed whole is not counted, *observedp says so.*/
static flash_error_t prog_gap(flash_offset_t offset, size_t n,
                              const uint8_t *p, bool *observedp) {
  uint32_t mie, saved;
  bool opened, closed;
  flash_error_t err;

  opened = wait_entries(1U);
  mie = mie_save();
  saved = efl_log.isr_max_gap;
  efl_log.isr_max_gap = 0U;
  mie_restore(mie);

  err = prog(offset, n, p);

  closed = wait_entries(2U);
  mie = mie_save();
  if (opened && closed) {
    if (efl_log.isr_max_gap > efl_log.multi_gap) {
      efl_log.multi_gap = efl_log.isr_max_gap;
    }
    efl_log.gap_windows++;
  }
  if (saved > efl_log.isr_max_gap) {
    efl_log.isr_max_gap = saved;
  }
  mie_restore(mie);
  *observedp = opened && closed;

  return err;
}

/* Erase, then the base class state, the wait and the erase verification.*/
static bool erase(flash_sector_t sector) {
  uint32_t t0, dt;
  flash_error_t err;
  bool ok;

  t0  = QINGKE_STK(QINGKE_STK_CNT);
  err = flsStartEraseSector(&EFLD1.fls, sector);
  dt  = QINGKE_STK(QINGKE_STK_CNT) - t0;
  record_op(dt);
  ok = err == FLASH_NO_ERROR;
  if (!ok) {
    efl_log.last_error = (uint32_t)err;
    return false;
  }
  efl_log.erase_count++;
  if ((efl_log.erase_min == 0U) || (dt < efl_log.erase_min)) {
    efl_log.erase_min = dt;
  }
  if (dt > efl_log.erase_max) {
    efl_log.erase_max = dt;
  }
  ok = ok && (EFLD1.state == FLASH_ERASE);
  ok = ok && (flashWaitErase(&EFLD1) == FLASH_NO_ERROR);
  ok = ok && (EFLD1.state == HAL_DRV_STATE_READY);
  ok = ok && (flsVerifyErase(&EFLD1.fls, sector) == FLASH_NO_ERROR);

  return ok;
}

/*===========================================================================*/
/* Data and views.                                                           */
/*===========================================================================*/

static void fill(uint8_t *p, size_t n, uint32_t seed) {
  uint32_t x = (seed * 2654435761U) | 1U;
  size_t i;

  for (i = 0U; i < n; i++) {
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    p[i] = (uint8_t)(x >> 7);
  }
}

static const uint8_t *flash_at(flash_offset_t offset) {

  return EFLD1.descriptor.address + offset;
}

/* The same bytes through the 0x08000000 view, the 0x00000000 alias, which
   the code runs from, and the driver read.*/
static bool views_match(flash_offset_t offset, const uint8_t *p, size_t n) {
  const uint8_t *alias = (const uint8_t *)(uintptr_t)offset;

  if (memcmp(flash_at(offset), p, n) != 0) {
    return false;
  }
  if (memcmp(alias, p, n) != 0) {
    return false;
  }
  memset(rdbuf, 0, n);
  if (flsRead(&EFLD1.fls, offset, n, rdbuf) != FLASH_NO_ERROR) {
    return false;
  }

  return memcmp(rdbuf, p, n) == 0;
}

/* A sector holds the data of a seed.*/
static bool sector_holds(flash_sector_t sector, uint32_t seed) {

  fill(snap, SECTOR, seed);

  return views_match((flash_offset_t)sector * SECTOR, snap, SECTOR);
}

static bool is_blank(flash_offset_t offset, size_t n) {
  const uint8_t *p = flash_at(offset);
  size_t i;

  for (i = 0U; i < n; i++) {
    if (p[i] != 0xFFU) {
      return false;
    }
  }

  return true;
}

static flash_offset_t sector_offset(flash_sector_t sector) {

  return (flash_offset_t)sector * SECTOR;
}

static bool locked(void) {

  return (FLASH->CTLR & (FLASH_CTLR_LOCK | FLASH_CTLR_FLOCK)) ==
         (FLASH_CTLR_LOCK | FLASH_CTLR_FLOCK);
}

static bool unlocked(void) {

  return (FLASH->CTLR & (FLASH_CTLR_LOCK | FLASH_CTLR_FLOCK)) == 0U;
}

static void rcc_ctlr_change(uint32_t clear, uint32_t set) {
  syssts_t sts;

  sts = chSysGetStatusAndLockX();
  RCC->CTLR = (RCC->CTLR & ~clear) | set;
  chSysRestoreStatusX(sts);
}

/*===========================================================================*/
/* Test steps.                                                               */
/*===========================================================================*/

static void test_descriptor(void) {
  const flash_descriptor_t *d = flsGetDescriptor(&EFLD1.fls);
  uint32_t attr = FLASH_ATTR_ERASED_IS_ONE | FLASH_ATTR_MEMORY_MAPPED;

#if (CH32_EFL_REWRITABLE) == TRUE
  attr |= FLASH_ATTR_REWRITABLE;
#endif
  CHECK(d->attributes == attr, FAIL_DESCRIPTOR);
  CHECK(d->page_size == 256U, FAIL_DESCRIPTOR);
  CHECK(d->sectors_count == 128U, FAIL_DESCRIPTOR);
  CHECK(d->sectors == NULL, FAIL_DESCRIPTOR);
  CHECK(d->sectors_size == 2048U, FAIL_DESCRIPTOR);
  CHECK(d->address == (uint8_t *)0x08000000U, FAIL_DESCRIPTOR);
  CHECK(d->size == 256U * 1024U, FAIL_DESCRIPTOR);
  efl_log.phases |= PH_DESCRIPTOR;
}

/* Start and stop, then a start with the controller half unlocked: the
   driver writes only the sequence still needed.*/
static void test_lock(void) {
  uint32_t mie;

  CHECK(locked(), FAIL_LOCK);
  CHECK(drvStart(&EFLD1, NULL) == HAL_RET_SUCCESS, FAIL_START);
  CHECK(unlocked(), FAIL_LOCK);
  drvStop(&EFLD1);
  CHECK(locked(), FAIL_LOCK);

  /* The key pair with nothing in between, as the driver writes it.*/
  mie = mie_save();
  FLASH->KEYR = 0x45670123U;
  FLASH->KEYR = 0xCDEF89ABU;
  mie_restore(mie);
  CHECK((FLASH->CTLR & FLASH_CTLR_LOCK) == 0U, FAIL_LOCK);
  CHECK((FLASH->CTLR & FLASH_CTLR_FLOCK) != 0U, FAIL_LOCK);
  CHECK(drvStart(&EFLD1, NULL) == HAL_RET_SUCCESS, FAIL_START);
  CHECK(unlocked(), FAIL_LOCK);
  drvStop(&EFLD1);
  CHECK(locked(), FAIL_LOCK);
  efl_log.phases |= PH_LOCK;
}

/* The system runs from the PLL on the HSE, the HSI is free. The driver
   refuses its low power mode, starts it when it is off and leaves it on.
   The rest of the test runs with the HSI that the driver started.*/
static void test_hsi(void) {

  rcc_ctlr_change(0U, RCC_CTLR_HSILP);
  CHECK(drvStart(&EFLD1, NULL) == HAL_RET_HW_FAILURE, FAIL_HSI);
  CHECK(locked(), FAIL_LOCK);
  rcc_ctlr_change(RCC_CTLR_HSILP, 0U);

  rcc_ctlr_change(RCC_CTLR_HSION, 0U);
  CHECK(!halRegWaitAllClear32X(&RCC->CTLR, RCC_CTLR_HSIRDY, 1000U, NULL),
        FAIL_HSI);
  CHECK(drvStart(&EFLD1, NULL) == HAL_RET_SUCCESS, FAIL_START);
  CHECK((RCC->CTLR & (RCC_CTLR_HSION | RCC_CTLR_HSIRDY)) ==
        (RCC_CTLR_HSION | RCC_CTLR_HSIRDY), FAIL_HSI);
  CHECK(unlocked(), FAIL_LOCK);
  drvStop(&EFLD1);
  CHECK((RCC->CTLR & RCC_CTLR_HSION) != 0U, FAIL_HSI);

  CHECK(drvStart(&EFLD1, NULL) == HAL_RET_SUCCESS, FAIL_START);
  CHECK(unlocked(), FAIL_LOCK);
  efl_log.phases |= PH_HSI;
}

static void test_erase(void) {
  flash_sector_t s;
  flash_error_t err;

  /* Not supported, the base class goes back to ready.*/
  err = flsStartEraseAll(&EFLD1.fls);
  CHECK(err == FLASH_ERROR_UNIMPLEMENTED, FAIL_ERASE_ALL);
  CHECK(EFLD1.state == HAL_DRV_STATE_READY, FAIL_ERASE_ALL);

  /* First sector by hand: a second erase is refused until the erase is
     queried, the query accepts no interval pointer.*/
  err = flsStartEraseSector(&EFLD1.fls, TEST_FIRST_SECTOR);
  CHECK(err == FLASH_NO_ERROR, FAIL_ERASE);
  CHECK(EFLD1.state == FLASH_ERASE, FAIL_ERASE);
  CHECK(flsStartEraseSector(&EFLD1.fls, TEST_FIRST_SECTOR + 1U) ==
        FLASH_BUSY_ERASING, FAIL_ERASE);
  CHECK(flsQueryErase(&EFLD1.fls, NULL) == FLASH_NO_ERROR, FAIL_ERASE);
  CHECK(EFLD1.state == HAL_DRV_STATE_READY, FAIL_ERASE);
  CHECK(flsVerifyErase(&EFLD1.fls, TEST_FIRST_SECTOR) == FLASH_NO_ERROR,
        FAIL_ERASE);
  check_irq_state();

  for (s = TEST_FIRST_SECTOR + 1U; s < TEST_FIRST_SECTOR + TEST_SECTORS; s++) {
    CHECK(erase(s), FAIL_ERASE);
  }
  CHECK(is_blank(sector_offset(TEST_FIRST_SECTOR), TEST_SECTORS * SECTOR),
        FAIL_ERASE);
  efl_log.phases |= PH_ERASE;
}

/* One page per call, which times the page program, then a whole sector in
   one call, whose interrupt gap is measured.*/
static void test_program(void) {
  flash_offset_t base;
  bool observed;
  unsigned i;

  base = sector_offset(TEST_FIRST_SECTOR + 1U);
  fill(buf, SECTOR, 2U);
  for (i = 0U; i < SECTOR / PAGE; i++) {
    CHECK(prog(base + (i * PAGE), PAGE, buf + (i * PAGE)) == FLASH_NO_ERROR,
          FAIL_PROGRAM);
  }
  CHECK(views_match(base, buf, SECTOR), FAIL_READBACK);

  base = sector_offset(TEST_FIRST_SECTOR);
  fill(buf, SECTOR, 1U);
  CHECK(prog_gap(base, SECTOR, buf, &observed) == FLASH_NO_ERROR,
        FAIL_PROGRAM);
  CHECK(views_match(base, buf, SECTOR), FAIL_READBACK);
  efl_log.phases |= PH_PROGRAM;
}

/* The verification of a sector that is not erased fails, also when only
   its last word is programmed.*/
static void test_verify(void) {
  flash_sector_t last = TEST_FIRST_SECTOR + TEST_SECTORS - 1U;

  CHECK(flsVerifyErase(&EFLD1.fls, TEST_FIRST_SECTOR) == FLASH_ERROR_VERIFY,
        FAIL_VERIFY);
  CHECK(prog(sector_offset(last) + SECTOR - 4U, 4U, zeros) == FLASH_NO_ERROR,
        FAIL_PROGRAM);
  CHECK(flsVerifyErase(&EFLD1.fls, last) == FLASH_ERROR_VERIFY, FAIL_VERIFY);
  CHECK(flsVerifyErase(&EFLD1.fls, last - 1U) == FLASH_NO_ERROR, FAIL_VERIFY);
  efl_log.phases |= PH_VERIFY;
}

/* Unaligned requests and requests across pages in sector 122.*/
static const struct {
  uint16_t offset;
  uint16_t size;
} unaligned_req[] = {
  {3U,                 5U},             /* Inside page 0.*/
  {PAGE + 230U,        60U},            /* Pages 1 and 2.*/
  {(3U * PAGE) + 100U, (2U * PAGE) + 150U}, /* Pages 3 to 5, 4 whole.*/
  {(6U * PAGE) + 255U, 1U}              /* Last byte of page 6.*/
};

#define UNALIGNED_REQS  (sizeof unaligned_req / sizeof unaligned_req[0])

/* The data of the requests in data, the image of sector 122 after them in
   img: the requested bytes, all others erased.*/
static void unaligned_image(uint8_t *img, uint8_t *data) {
  unsigned i;

  fill(data, SECTOR, 3U);
  memset(img, 0xFF, SECTOR);
  for (i = 0U; i < UNALIGNED_REQS; i++) {
    memcpy(img + unaligned_req[i].offset, data + unaligned_req[i].offset,
           unaligned_req[i].size);
  }
}

/* Unaligned requests and requests across pages, the rest of each page is
   left erased.*/
static void test_unaligned(void) {
  flash_offset_t base = sector_offset(TEST_FIRST_SECTOR + 2U);
  unsigned i;

  unaligned_image(snap, buf);
  for (i = 0U; i < UNALIGNED_REQS; i++) {
    CHECK(prog(base + unaligned_req[i].offset, unaligned_req[i].size,
               buf + unaligned_req[i].offset) == FLASH_NO_ERROR,
          FAIL_PROGRAM);
  }

  /* The image of the whole sector: programmed bytes where requested, all
     the others erased, page 7 untouched.*/
  CHECK(views_match(base, snap, SECTOR), FAIL_NEIGHBOURS);
  CHECK(is_blank(base + (7U * PAGE), PAGE), FAIL_NEIGHBOURS);
  CHECK(is_blank(sector_offset(TEST_FIRST_SECTOR + 3U), SECTOR),
        FAIL_NEIGHBOURS);
  efl_log.phases |= PH_UNALIGNED;
}

/* A request of erased bytes only does not program the page: it stays
   erased, quickly, and can be programmed afterwards.*/
static void test_blank_request(void) {
  flash_offset_t page = sector_offset(TEST_FIRST_SECTOR + 3U) + (2U * PAGE);
  uint32_t dt;

  memset(snap, 0xFF, PAGE);
  CHECK(prog_timed(page + 16U, 32U, snap, &dt) == FLASH_NO_ERROR,
        FAIL_BLANK_REQUEST);
  efl_log.blank_call = dt;
  CHECK(dt < BLANK_CALL_MAX, FAIL_BLANK_REQUEST);
  CHECK(is_blank(page, PAGE), FAIL_BLANK_REQUEST);
  fill(buf, PAGE, 6U);
  CHECK(prog(page, PAGE, buf) == FLASH_NO_ERROR, FAIL_BLANK_REQUEST);
  CHECK(views_match(page, buf, PAGE), FAIL_READBACK);
  efl_log.phases |= PH_BLANK_REQUEST;
}

#if (CH32_EFL_REWRITABLE) == FALSE
/* A request that meets a page which is not erased is refused and leaves
   the memory unchanged, also when its first page is erased. The requests
   are zeros: programmed by mistake, they would change the page.*/
static void test_refusal(void) {
  flash_offset_t base = sector_offset(TEST_FIRST_SECTOR + 2U);
  flash_offset_t next = sector_offset(TEST_FIRST_SECTOR + 3U);

  memcpy(snap, flash_at(base), PAGE);
  CHECK(prog(base + 10U, 4U, zeros) == FLASH_ERROR_PROGRAM, FAIL_REFUSAL);
  CHECK(memcmp(flash_at(base), snap, PAGE) == 0, FAIL_REFUSAL);

  /* Page 1 of the next sector programmed, then a request from page 0.*/
  fill(buf, SECTOR, 4U);
  CHECK(prog(next + PAGE, PAGE, buf + PAGE) == FLASH_NO_ERROR, FAIL_PROGRAM);
  memcpy(snap, flash_at(next + PAGE), PAGE);
  CHECK(prog(next + 200U, 100U, zeros) == FLASH_ERROR_PROGRAM, FAIL_REFUSAL);
  CHECK(is_blank(next, PAGE), FAIL_REFUSAL);
  CHECK(memcmp(flash_at(next + PAGE), snap, PAGE) == 0, FAIL_REFUSAL);
  efl_log.phases |= PH_REFUSAL;
}
#else
/* A page programmed again keeps the bytes programmed before, a byte
   programmed twice reads as the AND of both values (research/33, T12) and
   its read-back fails. A request of erased bytes issues no program: over
   programmed bytes it fails its read-back and changes nothing, over erased
   ones it succeeds. The page is programmed four times.*/
static void test_rewrite(void) {
  flash_offset_t page = sector_offset(TEST_FIRST_SECTOR + 3U) + (3U * PAGE);
  static const uint8_t ones[4] = {0xFFU, 0xFFU, 0xFFU, 0xFFU};
  static const uint8_t first = 0xCCU, second = 0xAAU;
  uint32_t dt;

  fill(buf, PAGE, 7U);
  CHECK(prog(page + 8U, 4U, zeros) == FLASH_NO_ERROR, FAIL_PROGRAM);
  CHECK(prog(page + 100U, 16U, buf + 100U) == FLASH_NO_ERROR, FAIL_PROGRAM);
  CHECK(prog(page + 50U, 1U, &first) == FLASH_NO_ERROR, FAIL_PROGRAM);
  CHECK(prog(page + 50U, 1U, &second) == FLASH_ERROR_PROGRAM, FAIL_REFUSAL);
  CHECK(*flash_at(page + 50U) == (uint8_t)(first & second), FAIL_REWRITE);
  CHECK(prog_timed(page + 8U, 4U, ones, &dt) == FLASH_ERROR_PROGRAM,
        FAIL_REFUSAL);
  CHECK(dt < BLANK_CALL_MAX, FAIL_BLANK_REQUEST);
  CHECK(prog_timed(page + 200U, 4U, ones, &dt) == FLASH_NO_ERROR,
        FAIL_PROGRAM);
  CHECK(dt < BLANK_CALL_MAX, FAIL_BLANK_REQUEST);
  memset(snap, 0xFF, PAGE);
  memset(snap + 8U, 0x00, 4U);
  memcpy(snap + 100U, buf + 100U, 16U);
  snap[50] = (uint8_t)(first & second);
  CHECK(views_match(page, snap, PAGE), FAIL_READBACK);
  efl_log.phases |= PH_REWRITE;
}
#endif

#if EFL_TEST_UNMASKED == TRUE
/* Negative control: a page programmed with the fast timer interrupt open,
   the kernel lock leaves it open in the advanced mode.*/
static void test_unmasked(void) {
  flash_offset_t base = sector_offset(CYCLE_FIRST_SECTOR);
  uint32_t page[PAGE / 4U];
  uint32_t before, bsy_before;

  CHECK(erase(CYCLE_FIRST_SECTOR), FAIL_ERASE);
  fill((uint8_t *)page, PAGE, 5U);
  before = efl_log.isr_count;
  bsy_before = efl_log.isr_bsy;
  chSysLock();
  unmasked_program_page((volatile uint32_t *)flash_at(base), page);
  chSysUnlock();
  efl_log.isr_in_unmasked = efl_log.isr_count - before;
  efl_log.isr_bsy_unmasked = efl_log.isr_bsy - bsy_before;
  CHECK(memcmp(flash_at(base), page, PAGE) == 0, FAIL_READBACK);
  CHECK(memcmp(flash_at(sector_offset(CYCLE_FIRST_SECTOR - 1U)), ref,
               SECTOR) == 0, FAIL_NEIGHBOURS);
  efl_log.phases |= PH_UNMASKED;
}
#endif

/* Sector 123 below the cycle sectors keeps its content.*/
static bool below_ok(void) {

  return CHECK(memcmp(flash_at(sector_offset(CYCLE_FIRST_SECTOR - 1U)), ref,
                      SECTOR) == 0, FAIL_NEIGHBOURS);
}

/* A cycle sector before the seeding: erased, sector 127 with its last word
   programmed to zeros (test_verify()).*/
static bool unseeded_ok(flash_sector_t s) {
  flash_offset_t base = sector_offset(s);

  if (s == CYCLE_FIRST_SECTOR + CYCLE_SECTORS - 1U) {
    return CHECK(is_blank(base, SECTOR - 4U) &&
                 (memcmp(flash_at(base + SECTOR - 4U), zeros, 4U) == 0),
                 FAIL_NEIGHBOURS);
  }

  return CHECK(is_blank(base, SECTOR), FAIL_NEIGHBOURS);
}

/* The cycle sectors other than the one of cycle c hold the data of the
   three cycles before c, sector 123 its own.*/
static bool peers_ok(unsigned c) {
  bool ok = true;
  unsigned k;

  for (k = 1U; k < CYCLE_SECTORS; k++) {
    ok = CHECK(sector_holds(CYCLE_FIRST_SECTOR +
                            ((c + CYCLE_SECTORS - k) % CYCLE_SECTORS),
                            CYCLE_SEED + c - k), FAIL_NEIGHBOURS) && ok;
  }

  return below_ok() && ok;
}

/* Erase, program and verify cycles over four sectors. First each cycle
   sector is seeded with the data of one of the four cycles before the
   first, all four are checked before each seeding. In
   every cycle the other sectors are checked after the erase and after the
   program, the whole region before the clean-up.*/
static void test_cycles(void) {
  bool observed;
  unsigned c, k, j;

  for (k = 0U; k < CYCLE_SECTORS; k++) {
    flash_sector_t s = CYCLE_FIRST_SECTOR + k;

    /* Sector 124 holds the negative control's page, it is not checked
       before its seeding.*/
    for (j = 0U; j < CYCLE_SECTORS; j++) {
      if (j < k) {
        CHECK(sector_holds(CYCLE_FIRST_SECTOR + j,
                           CYCLE_SEED - CYCLE_SECTORS + j), FAIL_NEIGHBOURS);
      }
      else if (j > 0U) {
        (void)unseeded_ok(CYCLE_FIRST_SECTOR + j);
      }
      else {
        /* Nothing to check.*/
      }
    }
    (void)below_ok();
    CHECK(erase(s), FAIL_ERASE);
    fill(buf, SECTOR, CYCLE_SEED - CYCLE_SECTORS + k);
    CHECK(prog_gap(sector_offset(s), SECTOR, buf, &observed) ==
          FLASH_NO_ERROR, FAIL_PROGRAM);
  }
  for (k = 0U; k < CYCLE_SECTORS; k++) {
    CHECK(sector_holds(CYCLE_FIRST_SECTOR + k,
                       CYCLE_SEED - CYCLE_SECTORS + k), FAIL_NEIGHBOURS);
  }
  (void)below_ok();
  ticks_sample(false);

  for (c = 0U; c < CYCLES; c++) {
    flash_sector_t s = CYCLE_FIRST_SECTOR + (c % CYCLE_SECTORS);
    flash_offset_t base = sector_offset(s);
    bool ok;

    ok = CHECK(erase(s), FAIL_ERASE);
    ok = peers_ok(c) && ok;
    fill(buf, SECTOR, CYCLE_SEED + c);
    if (ok) {
      ok = CHECK(prog_gap(base, SECTOR, buf, &observed) == FLASH_NO_ERROR,
                 FAIL_PROGRAM) && observed;
    }
    if (ok) {
      ok = CHECK(views_match(base, buf, SECTOR), FAIL_READBACK);
    }
    if (ok) {
      ok = peers_ok(c);
    }
    if (ok) {
      efl_log.cycles++;
    }
    ticks_sample(false);
  }

  /* The whole region: the sectors programmed at the start were never
     touched since, the cycle sectors hold the last four cycles.*/
  CHECK(sector_holds(TEST_FIRST_SECTOR, 1U), FAIL_NEIGHBOURS);
  CHECK(sector_holds(TEST_FIRST_SECTOR + 1U, 2U), FAIL_NEIGHBOURS);
  unaligned_image(buf, rdbuf);
  CHECK(views_match(sector_offset(TEST_FIRST_SECTOR + 2U), buf, SECTOR),
        FAIL_NEIGHBOURS);
  (void)peers_ok(CYCLES);
  CHECK(sector_holds(CYCLE_FIRST_SECTOR + (CYCLES % CYCLE_SECTORS),
                     CYCLE_SEED + CYCLES - CYCLE_SECTORS), FAIL_NEIGHBOURS);
  efl_log.phases |= PH_CYCLES;
}

/* The region is left erased.*/
static void test_cleanup(void) {
  flash_sector_t s;

  for (s = TEST_FIRST_SECTOR; s < TEST_FIRST_SECTOR + TEST_SECTORS; s++) {
    CHECK(erase(s), FAIL_ERASE);
  }
  CHECK(is_blank(sector_offset(TEST_FIRST_SECTOR), TEST_SECTORS * SECTOR),
        FAIL_ERASE);
  efl_log.phases |= PH_CLEANUP;
}

__attribute__((noreturn))
static void park(void) {

  /* Parked with interrupts disabled: the probe can read the record.*/
  chSysDisable();
  efl_log.status = 1U;
  while (true) {
  }
}

/*===========================================================================*/
/* Application entry point.                                                  */
/*===========================================================================*/

int main(void) {
  uint32_t expected, op;

  halInit();
  chSysInit();

  memset((void *)&efl_log, 0, sizeof efl_log);
  efl_log.magic = EFL_LOG_MAGIC;
  efl_log.hclk  = CH32_HCLK;
  efl_log.mode  = (ADVANCED_MODE ? 1U : 0U) |
                  ((CH32_EFL_REWRITABLE) == TRUE ? 2U : 0U) |
                  (EFL_TEST_UNMASKED == TRUE ? 4U : 0U);

  /* The image must end below the sectors that the test erases.*/
  efl_log.image_end = (uint32_t)(uintptr_t)__textdata_base__ +
                      (uint32_t)(__data_end__ - __data_base__);
  if (!CHECK(efl_log.image_end <= sector_offset(TEST_FIRST_SECTOR),
             FAIL_IMAGE)) {
    park();
  }

  test_descriptor();
  test_lock();
  test_hsi();
  test_erase();

  ticks_sample(true);
  storm_start();
  test_program();
  test_verify();
  ticks_sample(false);
  test_unaligned();
  test_blank_request();
#if (CH32_EFL_REWRITABLE) == FALSE
  test_refusal();
#else
  test_rewrite();
#endif

  /* Sector 123 is not written again, later erases must leave it so.*/
  memcpy(ref, flash_at(sector_offset(CYCLE_FIRST_SECTOR - 1U)), SECTOR);
#if EFL_TEST_UNMASKED == TRUE
  test_unmasked();
#endif
  ticks_sample(false);
  test_cycles();
  test_cleanup();
  ticks_sample(false);
  storm_stop();

  drvStop(&EFLD1);
  CHECK(locked(), FAIL_LOCK);

  /* Judged once the timer is stopped. No interrupt waited longer than the
     longest single page program or sector erase, nor longer than a sector
     erase may take; during the multi-page program calls, no longer than
     one page program, measured and at most.*/
  op = efl_log.prog_max > efl_log.erase_max ? efl_log.prog_max :
                                              efl_log.erase_max;
  CHECK(efl_log.isr_count > 1000U, FAIL_STORM);
  CHECK(efl_log.isr_bsy == 0U, FAIL_MASK);
  CHECK(efl_log.isr_max_gap <= op + LATENCY_SLACK, FAIL_LATENCY);
  CHECK(efl_log.isr_max_gap <= LATENCY_CAP + LATENCY_SLACK, FAIL_LATENCY);
  CHECK(efl_log.multi_gap > 0U, FAIL_STORM);
  CHECK(efl_log.gap_windows == 1U + CYCLE_SECTORS + CYCLES, FAIL_STORM);
  CHECK(efl_log.multi_gap <= efl_log.prog_max + LATENCY_SLACK, FAIL_LATENCY);
  CHECK(efl_log.multi_gap <= PAGE_CAP + LATENCY_SLACK, FAIL_LATENCY);
  CHECK(efl_log.irq_state_bad == 0U, FAIL_IRQ_STATE);
  expected = (uint32_t)(tk_counts / TICK_COUNTS);
  efl_log.ticks_expected = expected;
  CHECK((efl_log.ticks_counted + 2U >= expected) &&
        (efl_log.ticks_counted <= expected + 2U), FAIL_TICKS);
  CHECK(efl_log.cycles == CYCLES, FAIL_PROGRAM);
  efl_log.phases |= PH_FINAL;

  park();
}
