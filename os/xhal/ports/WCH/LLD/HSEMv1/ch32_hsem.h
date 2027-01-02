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
 * @file    HSEMv1/ch32_hsem.h
 * @brief   Hardware semaphores helper driver header.
 * @details Locks shared by the two cores of a device. A semaphore belongs to
 *          the core that has locked it, not to a thread.
 * @note    The images of both the cores must agree on the use of each
 *          semaphore.
 * @note    This driver only needs the kernel, RT or NIL, not the HAL.
 *
 * @addtogroup HSEMv1
 * @{
 */

#ifndef CH32_HSEM_H
#define CH32_HSEM_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of hardware semaphores.
 */
#define HSEM_SEMAPHORES                 32U

/**
 * @brief   Semaphore reserved for @p hsemSharedModify().
 */
#define HSEM_SHARED_REGISTERS           31U

/**
 * @brief   Number of this core in the lock registers: 0 is the V3F, 1 is the
 *          V5F.
 */
#define HSEM_THIS_CORE                  ((uint32_t)RISCV_QINGKE_STK_INDEX)

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Hardware semaphores interrupt priority level.
 */
#if !defined(CH32_HSEM_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define CH32_HSEM_IRQ_PRIORITY          14
#endif

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Tries to lock a semaphore, without waiting.
 * @note    It fails when the semaphore is already locked, by this core too.
 *
 * @param[in] n         semaphore number
 * @return              The operation result.
 * @retval true         if the semaphore has been locked.
 *
 * @special
 */
static inline bool hsemTryLockX(uint32_t n) {
  bool locked;

  /* A read returning zero has locked the semaphore.*/
  locked = (bool)(HSEM->RLRX[n] == 0U);
  __asm__ volatile ("fence iorw, iorw" : : : "memory");

  return locked;
}

/**
 * @brief   Releases a semaphore locked by this core.
 * @note    The threads of this core waiting for it are not woken up, see
 *          @p hsemUnlock().
 *
 * @param[in] n         semaphore number
 *
 * @special
 */
static inline void hsemUnlockX(uint32_t n) {

  __asm__ volatile ("fence iorw, iorw" : : : "memory");

  /* The word releasing it must carry the core number and the process number,
     which is zero after a lock by a read.*/
  HSEM->RX[n] = HSEM_THIS_CORE << 8;
}

/**
 * @brief   Releases all the semaphores locked by this core.
 * @details A core that is started again alone could have been stopped while
 *          it was holding some of them. Those of the other core are not
 *          touched.
 * @note    @p hsemInit() does it. To be called before, if a semaphore is used
 *          earlier than that, also by @p hsemSharedModify().
 *
 * @special
 */
static inline void hsemReleaseAllX(void) {

  __asm__ volatile ("fence iorw, iorw" : : : "memory");

  /* Key, any process number, the number of this core.*/
  HSEM->CLR = (0x5AA5U << 16) | (1U << 12) | (HSEM_THIS_CORE << 8);
}

/**
 * @brief   Changes some bits of a register used by both the cores.
 * @details The interrupts are masked and a hardware semaphore is held for
 *          the time of the read-modify-write. The state of the interrupts
 *          is restored between two attempts to lock it: the other core could
 *          win many of them.
 * @note    It can be called from any context, including before the
 *          initialization of the kernel.
 * @note    The wait has no limit: a core must not be stopped or reset alone
 *          while it holds the semaphore.
 *
 * @param[in] regp      pointer to the register
 * @param[in] clear     bits to be cleared
 * @param[in] set       bits to be set, after the others have been cleared
 *
 * @special
 */
static inline void hsemSharedModify(volatile uint32_t *regp,
                                    uint32_t clear, uint32_t set) {
  uint32_t mstatus;

  __asm__ volatile ("csrrci %0, mstatus, 8" : "=r" (mstatus) : : "memory");
  __asm__ volatile ("fence.i" : : : "memory");

  while (!hsemTryLockX(HSEM_SHARED_REGISTERS)) {
    __asm__ volatile ("csrs mstatus, %0" : : "r" (mstatus & 8U) : "memory");
    __asm__ volatile ("csrci mstatus, 8" : : : "memory");
    __asm__ volatile ("fence.i" : : : "memory");
  }
  *regp = (*regp & ~clear) | set;

  /* Read back: the write has reached the peripheral when this function
     returns.*/
  (void)*regp;
  hsemUnlockX(HSEM_SHARED_REGISTERS);

  __asm__ volatile ("csrs mstatus, %0" : : "r" (mstatus & 8U) : "memory");
}

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void hsemInit(void);
  msg_t hsemWaitS(threads_queue_t *tqp, systime_t *startp,
                  sysinterval_t *timeoutp);
  msg_t hsemLockTimeout(uint32_t n, sysinterval_t timeout);
  void hsemUnlock(uint32_t n);
#ifdef __cplusplus
}
#endif

#endif /* CH32_HSEM_H */

/** @} */
