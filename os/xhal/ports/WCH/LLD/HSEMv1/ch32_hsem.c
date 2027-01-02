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
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* Longest single wait: the system time must not wrap in the meanwhile.*/
#define HSEM_MAX_WAIT                   ((sysinterval_t)(TIME_MAX_SYSTIME / 2U))

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/* Threads waiting for each of the semaphores.*/
static threads_queue_t hsem_waiting[HSEM_SEMAPHORES];

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   Semaphore released by the other core.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_HSEM_HANDLER) {
  uint32_t released, n;

  CH_IRQ_PROLOGUE();

  /* These registers are private to each core.*/
  released  = HSEM->ISM;
  HSEM->ISR = released;
  (void)HSEM->ISR;

  chSysLockFromISR();

  /* A thread that does not get the semaphore enables the flag again.*/
  HSEM->IER &= ~released;
  for (n = 0U; released != 0U; n++, released >>= 1) {
    if ((released & 1U) != 0U) {
      chThdDequeueAllI(&hsem_waiting[n], MSG_OK);
    }
  }
  chSysUnlockFromISR();

  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Initializes the driver on this core.
 * @note    The semaphores still held by this core are released, it could have
 *          been started again alone. Those of the other core are not touched.
 *
 * @init
 */
void hsemInit(void) {
  uint32_t n;

  for (n = 0U; n < HSEM_SEMAPHORES; n++) {
    chThdQueueObjectInit(&hsem_waiting[n]);
  }
  hsemReleaseAllX();

  HSEM->IER = 0U;
  HSEM->ISR = 0xFFFFFFFFU;
  qingke_irq_set_priority(CH32_HSEM_NUMBER,
                          RISCV_QINGKE_PRIORITY_BYTE(CH32_HSEM_IRQ_PRIORITY));
  qingke_irq_force_clear(CH32_HSEM_NUMBER);
  qingke_irq_enable(CH32_HSEM_NUMBER);
}

/**
 * @brief   Waits in a queue for an event of the other core.
 * @details The elapsed time is moved from the timeout to the start time, so
 *          that the system time can wrap during the operation. The caller
 *          checks its condition again after each wait.
 * @note    @p MSG_OK can also be returned without a wakeup, a long timeout is
 *          split in more than one wait.
 *
 * @param[in] tqp       pointer to the threads queue
 * @param[in,out] startp pointer to the start time of the operation
 * @param[in,out] timeoutp pointer to the timeout of the operation, counted
 *                      from the start time
 * @return              The wait status.
 * @retval MSG_OK       if the condition has to be checked again.
 * @retval MSG_TIMEOUT  if there is no time left.
 *
 * @sclass
 */
msg_t hsemWaitS(threads_queue_t *tqp, systime_t *startp,
                sysinterval_t *timeoutp) {
  sysinterval_t timeout = *timeoutp;
  sysinterval_t wait = timeout;
  sysinterval_t elapsed;

  if (timeout == TIME_IMMEDIATE) {
    return MSG_TIMEOUT;
  }
  if ((timeout != TIME_INFINITE) && (timeout > HSEM_MAX_WAIT)) {
    wait = HSEM_MAX_WAIT;
  }

  (void)chThdEnqueueTimeoutS(tqp, wait);

  if (timeout != TIME_INFINITE) {
    elapsed = chTimeDiffX(*startp, chVTGetSystemTimeX());
    if (elapsed >= timeout) {
      *timeoutp = TIME_IMMEDIATE;
    }
    else {
      *startp   = chTimeAddX(*startp, elapsed);
      *timeoutp = timeout - elapsed;
    }
  }

  return MSG_OK;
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
  threads_queue_t *tqp = &hsem_waiting[n];
  systime_t start;
  msg_t msg = MSG_OK;

  chDbgCheck(n < HSEM_SEMAPHORES);

  /* Usually it is free.*/
  if (hsemTryLockX(n)) {
    return MSG_OK;
  }

  chSysLock();
  start = chVTGetSystemTimeX();

  while (true) {
    /* The flag is enabled before the attempt: a release that comes after a
       failed one raises the interrupt. An old flag is discarded.*/
    HSEM->ISR  = 1U << n;
    HSEM->IER |= 1U << n;
    if (hsemTryLockX(n)) {
      break;
    }
    msg = hsemWaitS(tqp, &start, &timeout);
    if (msg != MSG_OK) {
      break;
    }
  }

  /* No interrupts from a semaphore nobody is waiting for.*/
  if (chThdQueueIsEmptyI(tqp)) {
    HSEM->IER &= ~(1U << n);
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
  chThdDequeueAllI(&hsem_waiting[n], MSG_OK);
  chSchRescheduleS();
  chSysUnlock();
}

/** @} */
