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
 * @file    HSEMv1/ch32_hsem.c
 * @brief   Hardware semaphores helper driver code.
 *
 * @addtogroup HSEMv1
 * @details Waiting for a semaphore suspends the thread, the release by the
 *          other core raises an interrupt.
 * @{
 */

#include "ch.h"
#include "ch32h417.h"
#include "ch32_isr.h"
#include "ch32_hsem.h"

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/* Threads waiting for any of the semaphores.*/
static threads_queue_t hsem_waiting;

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   Semaphore released by the other core.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_HSEM_HANDLER) {
  uint32_t released;

  CH_IRQ_PROLOGUE();

  /* These registers are private to each core.*/
  released  = HSEM->ISM;
  HSEM->ISR = released;
  (void)HSEM->ISR;

  chSysLockFromISR();
  chThdDequeueAllI(&hsem_waiting, MSG_OK);
  chSysUnlockFromISR();

  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Initializes the driver on this core.
 * @note    The semaphores are not touched, the other core can be using them.
 *
 * @init
 */
void hsemInit(void) {

  chThdQueueObjectInit(&hsem_waiting);

  HSEM->IER = 0U;
  HSEM->ISR = 0xFFFFFFFFU;
  qingke_irq_set_priority(CH32_HSEM_NUMBER,
                          RISCV_QINGKE_PRIORITY_BYTE(CH32_HSEM_IRQ_PRIORITY));
  qingke_irq_force_clear(CH32_HSEM_NUMBER);
  qingke_irq_enable(CH32_HSEM_NUMBER);
}

/**
 * @brief   Locks a semaphore, waiting for it if necessary.
 * @note    When the time has expired a last attempt is made: the operation can
 *          still succeed, a little after its time.
 *
 * @param[in] n         semaphore number
 * @param[in] timeout   the number of ticks before the operation timeouts, or
 *                      @p TIME_IMMEDIATE or @p TIME_INFINITE
 * @return              The operation status.
 * @retval MSG_OK       if the semaphore has been locked.
 * @retval MSG_TIMEOUT  if it has not within the specified time.
 *
 * @api
 */
msg_t hsemLockTimeout(uint32_t n, sysinterval_t timeout) {
  systime_t start;
  sysinterval_t left = timeout;
  msg_t msg = MSG_OK;

  chDbgCheck(n < HSEM_SEMAPHORES);

  chSysLock();
  start = chVTGetSystemTimeX();

  /* The flag is enabled first: a release that comes after a failed attempt
     raises the interrupt.*/
  HSEM->IER |= 1U << n;
  while (!hsemTryLockX(n)) {
    if ((timeout != TIME_IMMEDIATE) && (timeout != TIME_INFINITE)) {
      sysinterval_t elapsed = chTimeDiffX(start, chVTGetSystemTimeX());

      left = (elapsed < timeout) ? (timeout - elapsed) : TIME_IMMEDIATE;
    }
    if (left == TIME_IMMEDIATE) {
      msg = MSG_TIMEOUT;
      break;
    }
    (void)chThdEnqueueTimeoutS(&hsem_waiting, left);
  }
  chSysUnlock();

  return msg;
}

/**
 * @brief   Releases a semaphore locked by this core.
 *
 * @param[in] n         semaphore number
 *
 * @api
 */
void hsemUnlock(uint32_t n) {

  chDbgCheck(n < HSEM_SEMAPHORES);

  chSysLock();
  hsemUnlockX(n);

  /* The other core gets an interrupt, this one does not.*/
  chThdDequeueAllI(&hsem_waiting, MSG_OK);
  chSchRescheduleS();
  chSysUnlock();
}

/** @} */
