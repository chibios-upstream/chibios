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
 * @file    main.c
 * @brief   STM32U5A5 Smart Run Domain and SYSTICKv3 demonstration.
 */

#include "ch.h"
#include "hal.h"

#include "chprintf.h"
#include "portab.h"

/*===========================================================================*/
/* Demo configuration.                                                       */
/*===========================================================================*/

#define DEMO_STOP2_INTERVAL               TIME_MS2I(2000)
#define DEMO_USE_AUTONOMOUS_PROBE         TRUE

#define DEMO_LPDMA_TRIG_LPTIM1_CH1        8U
#define DEMO_PROBE_LPGPIO_PIN             0U
#define DEMO_PROBE_LPTIM_PERIOD          (STM32_LPTIM1CLK / 128U / 2U)
#define DEMO_PROBE_LPTIM_ARR             (DEMO_PROBE_LPTIM_PERIOD - 1U)
#define DEMO_PROBE_LPTIM_CCR1            (DEMO_PROBE_LPTIM_PERIOD / 2U)

#define DEMO_RESTORE_CONFIRMED             (1U << 0)
#define DEMO_RESTORE_FAILED                (1U << 1)

#define DEMO_ST_IRQ_NUMBER                 STM32_LPTIM3_NUMBER
#define DEMO_TIMESTAMP_INTERVAL            (TIME_MAX_SYSTIME / 2U)
#define DEMO_CONSOLE_RX                    PAL_LINE(GPIOA, 10U)

#define DEMO_SRAM4_DATA \
  __attribute__((section(".ram3"), aligned(32)))

#if CH_CFG_ST_RESOLUTION != 16
#error "this demo requires a 16-bit system timer"
#endif

#if CH_CFG_ST_FREQUENCY != 8192
#error "this demo requires an 8192 Hz system timer"
#endif

#if !defined(STM32_ST_LPTIM_BACKEND)
#error "this demo requires the SYSTICKv3 LPTIM backend"
#endif

#if STM32_ST_USE_TIMER != 3
#error "this demo requires the SYSTICKv3 LPTIM3 backend"
#endif

/*===========================================================================*/
/* Demo data structures and variables.                                       */
/*===========================================================================*/

#if DEMO_USE_AUTONOMOUS_PROBE == TRUE
typedef struct __attribute__((aligned(32))) {
  uint32_t CTR1;
  uint32_t CTR2;
  uint32_t CBR1;
  uint32_t CSAR;
  uint32_t CDAR;
  uint32_t CLLR;
  uint32_t RESERVED[2];
} demo_lpdma_node_t;

DEMO_SRAM4_DATA static demo_lpdma_node_t probe_node;
DEMO_SRAM4_DATA static uint32_t probe_words[2];
#endif

static virtual_timer_t stop2_wake_vt;
static binary_semaphore_t stop2_wake_sem;

static volatile bool stop2_armed;
static systime_t timestamp_compare;
static volatile uint32_t timestamp_refreshes;
static volatile uint32_t timestamp_recoveries;
static volatile uint32_t timer_wakes;
static volatile uint32_t stop2_resumes;
static volatile uint32_t restore_failures;
static volatile bool console_wake;

/*===========================================================================*/
/* Local functions.                                                          */
/*===========================================================================*/

/**
 * @brief   Restores the RUN clock tree before an IRQ driver body can execute.
 * @return  A mask describing the observed STOP state and restore result.
 * @note    PRIMASK is required here. A kernel lock only raises BASEPRI and
 *          does not mask priority-zero autonomous interrupts.
 */
static uint32_t restoreRunClocksAtomic(void) {
  uint32_t primask;
  uint32_t result;

  primask = __get_PRIMASK();
  result = 0U;

  __disable_irq();
  __DSB();
  __ISB();

  if ((PWR->SR & PWR_SR_STOPF) != 0U) {
    result |= DEMO_RESTORE_CONFIRMED;
    PWR->SR = PWR_SR_CSSF;
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    PWR->CR1 &= ~PWR_CR1_LPMS_Msk;

    if (halClockResume()) {
      result |= DEMO_RESTORE_FAILED;
      /* A failed resume can leave partially restored clocks. Recover before
         unmasking IRQs; halt with PRIMASK held if the full switch also fails. */
      if (halClockSwitchMode(&hal_clkcfg_default)) {
        restore_failures++;
        chSysHalt("STOP2 clock recovery");
      }
    }
  }

  __DSB();
  __ISB();
  __set_PRIMASK(primask);

  return result;
}

/** @brief Completes the timed STOP2 demonstration. */
static void stop2WakeCallback(virtual_timer_t *vtp, void *p) {

  (void)vtp;
  (void)p;

  timer_wakes++;
  palSetLine(PORTAB_LINE_LED1);
  chSysLockFromISR();
  chBSemSignalI(&stop2_wake_sem);
  chSysUnlockFromISR();
}

/** @brief Uses a disposable console RX edge to return to shallow idle. */
static void consoleWakeCallback(void *p) {

  (void)p;
  chSysLockFromISR();
  if (stop2_armed) {
    console_wake = true;
    stop2_armed = false;
    chVTResetI(&stop2_wake_vt);
    chBSemSignalI(&stop2_wake_sem);
  }
  chSysUnlockFromISR();
}

/** @brief Writes CCR2 after the preceding asynchronous update completes. */
static void timestampSetCompare(systime_t compare) {

  while ((STM32_ST_LPTIM_DEVICE->ISR & LPTIM_ISR_CMP2OK) == 0U) {
  }
  STM32_ST_LPTIM_DEVICE->ICR = LPTIM_ICR_CMP2OKCF;
  STM32_ST_LPTIM_DEVICE->CCR2 = (uint32_t)compare;
}

/** @brief Starts the application-owned timestamp-maintenance compare. */
static void timestampMaintenanceStart(void) {
  uint32_t dier;
  systime_t now;

  chSysLock();
  now = st_lld_get_counter();
  timestamp_compare = (systime_t)(now + DEMO_TIMESTAMP_INTERVAL);
  STM32_ST_LPTIM_DEVICE->CCR2 = (uint32_t)timestamp_compare;
  while ((STM32_ST_LPTIM_DEVICE->ISR & LPTIM_ISR_CMP2OK) == 0U) {
  }
  STM32_ST_LPTIM_DEVICE->ICR = LPTIM_ICR_CC2CF;
  dier = STM32_ST_LPTIM_DEVICE->DIER | LPTIM_DIER_CC2IE;
  st_lld_set_dier(dier);
  chSysUnlock();
}

/** @brief Services an enabled CCR2 match from the common IRQ hook. */
static void timestampServeFromIrq(void) {
  sysinterval_t until_next;
  systime_t next_compare;
  systime_t now;

  STM32_ST_LPTIM_DEVICE->ICR = LPTIM_ICR_CC2CF;
  chSysLockFromISR();
  (void)chVTGetTimeStampI();
  chSysUnlockFromISR();

  next_compare = (systime_t)(timestamp_compare +
                             DEMO_TIMESTAMP_INTERVAL);
  now = st_lld_get_counter();
  until_next = chTimeDiffX(now, next_compare);
  if ((until_next == 0U) ||
      (until_next > (sysinterval_t)DEMO_TIMESTAMP_INTERVAL)) {
    next_compare = (systime_t)(now + DEMO_TIMESTAMP_INTERVAL);
    timestamp_recoveries++;
  }
  timestamp_compare = next_compare;
  timestamp_refreshes++;
  timestampSetCompare(next_compare);
  palToggleLine(PORTAB_LINE_LED3);
}

#if DEMO_USE_AUTONOMOUS_PROBE == TRUE
/**
 * @brief   Starts the LPTIM1/LPDMA/LPGPIO autonomous activity probe.
 * @details PA1 (AF11, LPGPIO1_P0) toggles every 500 ms without CPU service.
 */
static void autonomousProbeStart(void) {
  uint32_t update_mask;

  RCC->AHB3ENR |= RCC_AHB3ENR_LPDMA1EN | RCC_AHB3ENR_SRAM4EN |
                  RCC_AHB3ENR_LPGPIO1EN;
  RCC->AHB3SMENR |= RCC_AHB3SMENR_LPDMA1SMEN |
                    RCC_AHB3SMENR_SRAM4SMEN |
                    RCC_AHB3SMENR_LPGPIO1SMEN;
  RCC->APB3ENR |= RCC_APB3ENR_LPTIM1EN;
  RCC->APB3SMENR |= RCC_APB3SMENR_LPTIM1SMEN;
  RCC->SRDAMR |= RCC_SRDAMR_LPTIM1AMEN | RCC_SRDAMR_LPDMA1AMEN |
                 RCC_SRDAMR_LPGPIO1AMEN | RCC_SRDAMR_SRAM4AMEN;

  palSetPadMode(GPIOA, 1U, PAL_MODE_ALTERNATE(11U));

  probe_words[0] = 1U << DEMO_PROBE_LPGPIO_PIN;
  probe_words[1] = 1U << (DEMO_PROBE_LPGPIO_PIN + 16U);
  LPGPIO1->BSRR = probe_words[1];
  LPGPIO1->MODER |= 1U << DEMO_PROBE_LPGPIO_PIN;

  update_mask = DMA_CLLR_UT1 | DMA_CLLR_UT2 | DMA_CLLR_UB1 |
                DMA_CLLR_USA | DMA_CLLR_UDA | DMA_CLLR_ULL;
  probe_node.CTR1 = (2U << DMA_CTR1_SDW_LOG2_Pos) |
                    (2U << DMA_CTR1_DDW_LOG2_Pos) | DMA_CTR1_SINC;
  /* Gate each memory-to-memory word with a rising LPTIM1_CH1 edge.
     Update DMA requests require acknowledging LPTIM1's UE flag and are
     unsuitable for this list, which writes only LPGPIO1.*/
  probe_node.CTR2 =
      (DEMO_LPDMA_TRIG_LPTIM1_CH1 << DMA_CTR2_TRIGSEL_Pos) |
      DMA_CTR2_SWREQ | DMA_CTR2_TRIGPOL_0 | DMA_CTR2_TRIGM |
      DMA_CTR2_TCEM_Msk;
  probe_node.CBR1 = sizeof probe_words;
  probe_node.CSAR = (uint32_t)&probe_words[0];
  probe_node.CDAR = (uint32_t)&LPGPIO1->BSRR;
  probe_node.CLLR = ((uint32_t)&probe_node & 0xFFFCU) | update_mask;
  probe_node.RESERVED[0] = 0U;
  probe_node.RESERVED[1] = 0U;

  LPDMA1_Channel0_NS->CCR = DMA_CCR_RESET;
  while ((LPDMA1_Channel0_NS->CCR & DMA_CCR_RESET) != 0U) {
  }
  LPDMA1_Channel0_NS->CFCR = DMA_CFCR_TCF | DMA_CFCR_HTF |
                             DMA_CFCR_DTEF | DMA_CFCR_ULEF |
                             DMA_CFCR_USEF | DMA_CFCR_SUSPF;
  LPDMA1_Channel0_NS->CTR1 = probe_node.CTR1;
  LPDMA1_Channel0_NS->CTR2 = probe_node.CTR2;
  LPDMA1_Channel0_NS->CBR1 = probe_node.CBR1;
  LPDMA1_Channel0_NS->CSAR = probe_node.CSAR;
  LPDMA1_Channel0_NS->CDAR = probe_node.CDAR;
  LPDMA1_Channel0_NS->CLBAR = (uint32_t)&probe_node & 0xFFFF0000U;
  LPDMA1_Channel0_NS->CLLR = probe_node.CLLR;
  LPDMA1_Channel0_NS->CCR = DMA_CCR_EN;

  LPTIM1->CR = 0U;
  LPTIM1->CFGR = 7U << LPTIM_CFGR_PRESC_Pos;
  LPTIM1->CCMR1 = LPTIM_CCMR1_CC1E;
  LPTIM1->CR = LPTIM_CR_ENABLE;
  LPTIM1->ICR = LPTIM_ICR_ARROKCF | LPTIM_ICR_CMP1OKCF;
  LPTIM1->ARR = DEMO_PROBE_LPTIM_ARR;
  while ((LPTIM1->ISR & LPTIM_ISR_ARROK) == 0U) {
  }
  LPTIM1->CCR1 = DEMO_PROBE_LPTIM_CCR1;
  while ((LPTIM1->ISR & LPTIM_ISR_CMP1OK) == 0U) {
  }
  LPTIM1->ICR = LPTIM_ICR_ARROKCF | LPTIM_ICR_CMP1OKCF;
  LPTIM1->CR |= LPTIM_CR_CNTSTRT;
}
#endif

/** @brief Runs one timed STOP2 cycle and reports its timestamp duration. */
static void runStop2Cycle(BaseSequentialStream *chp) {
  event_listener_t el;
  systimestamp_t start;
  systimestamp_t end;
  sysinterval_t elapsed;
  uint32_t start_hi;
  uint32_t start_lo;
  uint32_t end_hi;
  uint32_t end_lo;

  chBSemReset(&stop2_wake_sem, true);
  palClearLine(PORTAB_LINE_LED1);

  start = chVTGetTimeStamp();
  start_hi = (uint32_t)(start >> 32);
  start_lo = (uint32_t)start;
  /* Register before printing so a completed transmission cannot be missed.
     USART1 uses PCLK2, which stops in STOP2.*/
  chEvtRegisterMaskWithFlags(chnGetEventSource(&PORTAB_SD1), &el,
                             EVENT_MASK(0), CHN_TRANSMISSION_END);
  chprintf(chp, "\r\nSTOP2: entering for %lu ms, timestamp=%08lX%08lX\r\n",
           (unsigned long)TIME_I2MS(DEMO_STOP2_INTERVAL),
           (unsigned long)start_hi, (unsigned long)start_lo);
  (void)chEvtWaitAny(EVENT_MASK(0));
  chEvtUnregister(chnGetEventSource(&PORTAB_SD1), &el);

  /* USART1 cannot receive on PCLK2 in STOP2. EXTI observes the same PA10
     input, allowing a disposable character to wake and hold shallow idle.*/
  sdStop(&PORTAB_SD1);
  palSetLineCallback(DEMO_CONSOLE_RX, consoleWakeCallback, NULL);
  palEnableLineEvent(DEMO_CONSOLE_RX, PAL_EVENT_MODE_FALLING_EDGE);

  /* Measure the timed interval without the serial transmission delay.*/
  chSysLock();
  start = chVTGetTimeStampI();
  console_wake = false;
  chVTSetI(&stop2_wake_vt, DEMO_STOP2_INTERVAL,
           stop2WakeCallback, NULL);
  stop2_armed = true;
  (void)chBSemWaitS(&stop2_wake_sem);
  stop2_armed = false;
  chSysUnlock();
  palDisableLineEvent(DEMO_CONSOLE_RX);
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
  PWR->CR1 &= ~PWR_CR1_LPMS_Msk;
  sdStart(&PORTAB_SD1, NULL);

  end = chVTGetTimeStamp();
  elapsed = chTimeStampDiffX(start, end);
  end_hi = (uint32_t)(end >> 32);
  end_lo = (uint32_t)end;

  chprintf(chp, "STOP2: resumed, timestamp=%08lX%08lX\r\n",
           (unsigned long)end_hi, (unsigned long)end_lo);
  if (console_wake) {
    chprintf(chp, "Console wake: holding shallow idle for debug.\r\n");
  }
  chprintf(chp, "elapsed=%lu ticks (%lu ms), timer-wakes=%lu, "
                "STOPF=%lu, restore-failures=%lu, timestamp-refreshes=%lu, "
                "timestamp-recoveries=%lu\r\n",
           (unsigned long)elapsed,
           (unsigned long)TIME_I2MS(elapsed),
           (unsigned long)timer_wakes,
           (unsigned long)stop2_resumes,
           (unsigned long)restore_failures,
           (unsigned long)timestamp_refreshes,
           (unsigned long)timestamp_recoveries);
}

/*===========================================================================*/
/* Hook functions.                                                           */
/*===========================================================================*/

/** @brief Configures STOP2 immediately before the idle-thread WFI. */
void demoStop2IdleEnterHook(void) {

  if (stop2_armed) {
    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS_Msk) | PWR_CR1_LPMS_1;
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __ISB();
  }
}

/** @brief Safety restore for wake sources other than the system timer. */
void demoStop2IdleLeaveHook(void) {
  uint32_t result;

  result = restoreRunClocksAtomic();
  if ((result & DEMO_RESTORE_CONFIRMED) != 0U) {
    stop2_resumes++;
  }
  if ((result & DEMO_RESTORE_FAILED) != 0U) {
    restore_failures++;
  }
}

/**
 * @brief   Applies the STOP2 wake policy to every normal ChibiOS IRQ.
 * @details The kernel invokes this after its IRQ statistics, trace and debug
 *          entry, but before the driver body can access a RUN-only peripheral,
 *          wake a thread or dispatch a virtual-timer callback. Priority-zero
 *          fast IRQs bypass the kernel prologue and are unaffected.
 *
 * @note    With a two-channel system timer, a CCR2-only interrupt merely
 *          maintains the timestamp and deliberately stays on the STOP wake
 *          clock. Simultaneous CCR1 and CCR2 flags take the restore path.
 */
void demoStop2KernelIrqPrologueHook(void) {
  bool cc1_pending;
  bool cc2_pending;
  bool stop_confirmed;
  uint32_t active_exception;
  uint32_t dier;
  uint32_t isr;
  uint32_t result;

  stop_confirmed = (PWR->SR & PWR_SR_STOPF) != 0U;
  cc1_pending = false;
  cc2_pending = false;
  active_exception = SCB->ICSR & SCB_ICSR_VECTACTIVE_Msk;
  if (active_exception == (16U + (uint32_t)DEMO_ST_IRQ_NUMBER)) {
    isr = STM32_ST_LPTIM_DEVICE->ISR;
    dier = STM32_ST_LPTIM_DEVICE->DIER;
    cc1_pending = ((isr & LPTIM_ISR_CC1IF) != 0U) &&
                  ((dier & LPTIM_DIER_CC1IE) != 0U);
    cc2_pending = ((isr & LPTIM_ISR_CC2IF) != 0U) &&
                  ((dier & LPTIM_DIER_CC2IE) != 0U);
    if (cc2_pending) {
      timestampServeFromIrq();
    }
  }

  if (!stop_confirmed) {
    return;
  }

  if (cc2_pending && !cc1_pending) {
    return;
  }

  result = restoreRunClocksAtomic();
  if ((result & DEMO_RESTORE_CONFIRMED) != 0U) {
    stop2_resumes++;
  }
  if ((result & DEMO_RESTORE_FAILED) != 0U) {
    restore_failures++;
  }
}

/*===========================================================================*/
/* Application entry point.                                                  */
/*===========================================================================*/

int main(void) {
  BaseSequentialStream *chp;
  systimestamp_t initial;
  msg_t command;
  bool button;

  halInit();
  chSysInit();

  portab_setup();
  sdStart(&PORTAB_SD1, NULL);
  chp = (BaseSequentialStream *)&PORTAB_SD1;

  chVTObjectInit(&stop2_wake_vt);
  chBSemObjectInit(&stop2_wake_sem, true);
  (void)chVTGetTimeStamp();
  timestampMaintenanceStart();

#if DEMO_USE_AUTONOMOUS_PROBE == TRUE
  autonomousProbeStart();
#endif

  initial = chVTGetTimeStamp();
  chprintf(chp, "\r\nSTM32U5A5 SYSTICKv3 Smart Run Domain demo\r\n");
  chprintf(chp, "ST: LPTIM3/LSE/4, 8192 Hz, 16-bit\r\n");
  chprintf(chp, "timestamp=%08lX%08lX; refresh interval=%lu ticks\r\n",
           (unsigned long)(uint32_t)(initial >> 32),
           (unsigned long)(uint32_t)initial,
           (unsigned long)DEMO_TIMESTAMP_INTERVAL);
#if DEMO_USE_AUTONOMOUS_PROBE == TRUE
  chprintf(chp, "PA1: LPTIM1-paced LPDMA/LPGPIO 1 Hz probe active\r\n");
#endif
  chprintf(chp, "Press USER or send t to test STOP2; any key wakes it.\r\n");

  while (true) {
    command = sdGetTimeout(&PORTAB_SD1, TIME_IMMEDIATE);
    button = palReadLine(PORTAB_LINE_BUTTON) == PORTAB_BUTTON_PRESSED;
    if (button || (command == 't')) {
      while (palReadLine(PORTAB_LINE_BUTTON) == PORTAB_BUTTON_PRESSED) {
        chThdSleepMilliseconds(20);
      }

      DBGMCU->CR &= ~DBGMCU_CR_DBG_STOP;
      runStop2Cycle(chp);
      chprintf(chp, "Press USER or send t to run again.\r\n");
    }
    chThdSleepMilliseconds(20);
  }
}
