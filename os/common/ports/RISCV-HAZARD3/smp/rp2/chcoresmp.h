/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.

    This file is part of ChibiOS.

    ChibiOS is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation version 3 of the License.

    ChibiOS is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/**
 * @file    RISCV-HAZARD3/smp/rp2/chcoresmp.h
 * @brief   RISC-V Hazard3 RP2 SMP macros and structures.
 *
 * @addtogroup RISCV_HAZARD3_CORE_SMP_RP2
 * @{
 */

#ifndef CHCORESMP_H
#define CHCORESMP_H

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of SMP cores.
 */
#define PORT_CORES_NUMBER               2

/**
 * @name    IPC FIFO messages
 * @{
 */
#define PORT_FIFO_RESCHEDULE_MESSAGE    0xFFFFFFFFU
#define PORT_FIFO_PANIC_MESSAGE         0xFFFFFFFEU
/** @} */

/**
 * @brief   Status word flag, interrupts were masked without the kernel lock.
 * @note    The bit is always zero in mstatus.
 */
#define PORT_LOCK_STATUS_MASKED         1U

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Spinlock to be used by the port layer.
 * @details RP2350-E2 permits unrelated SIO writes to release certain
 *          spinlocks on A2, A3, and A4 silicon. The default selects an
 *          unconditionally safe lock number.
 */
#if !defined(PORT_SPINLOCK_NUMBER)
#define PORT_SPINLOCK_NUMBER            31
#endif

/**
 * @brief   Raw Xh3irq priority level for the SIO FIFO inter-core IRQ.
 * @details Raw Hazard3 external interrupt priorities are 0-3 (higher = more
 *          urgent), unlike the ChibiOS/NVIC public ordering. Setting this to
 *          the maximum gives cross-core reschedule notifications the highest
 *          available urgency (tied with any maximum-urgency peripheral IRQ).
 */
#if !defined(PORT_FIFO_IRQ_PRIORITY)
#define PORT_FIFO_IRQ_PRIORITY          3
#endif

/* Note: the ram4/ram5 scratch banks used by the following sections also
   hold the per-core default stacks, annotated data competes with stack
   space and an overflow surfaces as a link-time region error.*/

/**
 * @brief   Marker enabling suffixed @p PORT_MEM_LOCAL_COHERENT_BSSn
 *          selection in chmem.h.
 */
#if !defined(PORT_MEM_LOCAL_COHERENT_BSS)
#define PORT_MEM_LOCAL_COHERENT_BSS     /* Enables suffixed PORT_MEM_LOCAL_COHERENT_BSSn selection in chmem.h.*/
#endif

/**
 * @brief   Preferential local and coherent BSS section for core zero.
 */
#if !defined(PORT_MEM_LOCAL_COHERENT_BSS0)
#define PORT_MEM_LOCAL_COHERENT_BSS0    CC_SECTION(".ram4_clear.core0")
#endif

/**
 * @brief   Preferential local and coherent BSS section for core one.
 */
#if !defined(PORT_MEM_LOCAL_COHERENT_BSS1)
#define PORT_MEM_LOCAL_COHERENT_BSS1    CC_SECTION(".ram5_clear.core1")
#endif

/**
 * @brief   Marker enabling suffixed @p PORT_MEM_LOCAL_BSSn selection
 *          in chmem.h.
 */
#if !defined(PORT_MEM_LOCAL_BSS)
#define PORT_MEM_LOCAL_BSS              /* Enables suffixed PORT_MEM_LOCAL_BSSn selection in chmem.h.*/
#endif

/**
 * @brief   Preferential local BSS section for core zero.
 */
#if !defined(PORT_MEM_LOCAL_BSS0)
#define PORT_MEM_LOCAL_BSS0             CC_SECTION(".ram4_clear.core0")
#endif

/**
 * @brief   Preferential local BSS section for core one.
 */
#if !defined(PORT_MEM_LOCAL_BSS1)
#define PORT_MEM_LOCAL_BSS1             CC_SECTION(".ram5_clear.core1")
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if (PORT_SPINLOCK_NUMBER < 0) || (PORT_SPINLOCK_NUMBER > 31)
  #error "invalid PORT_SPINLOCK_NUMBER value"
#endif

/* RP2350-E2: only these spinlocks are immune to false releases caused by
   unrelated SIO writes on all affected mask revisions.*/
#if (PORT_SPINLOCK_NUMBER != 5)  && (PORT_SPINLOCK_NUMBER != 6)  &&       \
    (PORT_SPINLOCK_NUMBER != 7)  && (PORT_SPINLOCK_NUMBER != 10) &&       \
    (PORT_SPINLOCK_NUMBER != 11) && (PORT_SPINLOCK_NUMBER < 18)
  #error "PORT_SPINLOCK_NUMBER is unsafe on RP2350 A2/A3/A4 (RP2350-E2)"
#endif

#if (PORT_FIFO_IRQ_PRIORITY < 0) || (PORT_FIFO_IRQ_PRIORITY > 3)
  #error "invalid PORT_FIFO_IRQ_PRIORITY value"
#endif

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of the masked state of the cores.
 */
typedef union {
  /**
   * @brief   Masked state of each core, only written by the core itself.
   */
  uint8_t                       core[PORT_CORES_NUMBER];
  /**
   * @brief   Zero if no core is in the masked state.
   */
  uint16_t                      any;
} port_irq_masked_t;

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Panic notification.
 * @note    The notification is durable even if the FIFO is full. It never
 *          polls because the other side could be unable to empty the FIFO
 *          after a catastrophic error.
 */
#define PORT_SYSTEM_HALT_HOOK() __port_smp_notify_panic()

/**
 * @brief   SMP-related port initialization.
 * @note    The port checks on presence of this macro so this
 *          must be a macro.
 * @post    The global kernel lock is acquired and is released by the final
 *          @p chSysUnlock() in the instance startup path.
 *
 * @param[in, out] oip  pointer to the @p os_instance_t structure
 */
#define port_smp_init(oip) __port_smp_init(oip)

/**
 * @brief   Checks if this core masked its interrupts without taking the
 *          kernel lock.
 * @details True after @p port_disable() or @p port_suspend(), false within
 *          a critical section. It is only meaningful while interrupts are
 *          masked.
 * @note    The kernel checks on presence of this macro so this must be a
 *          macro.
 */
#define port_is_masked() (__port_irq_masked.core[port_get_core_id()])

/**
 * @brief   Checks if any core is in the masked state.
 * @details Faster than @p port_is_masked(), meant for ruling out the masked
 *          state in the common case.
 */
#define port_is_any_masked() (__port_irq_masked.any != 0U)

/**
 * @brief   Forgets that interrupts are masked, for a halting core.
 * @details Function @p chSysGetStatusAndLockX() called by the halt hook must
 *          not start to wait for a kernel lock because of the masked state,
 *          the lock could be owned by another halted core.
 */
#define port_clear_masked()                                                 \
  (__port_irq_masked.core[port_get_core_id()] = (uint8_t)false)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern uint32_t __port_panic_pending[PORT_CORES_NUMBER];
extern volatile port_irq_masked_t __port_irq_masked;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void __port_smp_init(os_instance_t *oip);
  void __port_smp_pend_reschedule(void);
  void __port_smp_notify_panic(void);
  CC_NO_RETURN void __port_smp_halt_from_ram(void);
  void __port_spinlock_take(void);
  void __port_spinlock_release(void);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Triggers an inter-core notification.
 *
 * @param[in] oip       pointer to the @p os_instance_t structure
 */
static inline void port_notify_instance(os_instance_t *oip) {

  (void)oip;

  /* Sending a reschedule order to the other core if there is space in the FIFO. */
  if ((SIO->FIFO_ST & SIO_FIFO_ST_RDY) != 0U) {
    SIO->FIFO_WR = PORT_FIFO_RESCHEDULE_MESSAGE;
  }
}

/**
 * @brief   Checks for a durable panic notification for this core.
 * @note    This is kept inline because callers can be executing with
 *          interrupts masked.
 *
 * @return              @p true if a remote panic is pending.
 */
__STATIC_FORCEINLINE bool port_is_panic_pending(void) {

  return __atomic_load_n(&__port_panic_pending[SIO->CPUID],
                         __ATOMIC_ACQUIRE) != 0U;
}

/**
 * @brief   Takes the kernel spinlock.
 */
static inline void port_spinlock_take(void) {

  while (unlikely(SIO->SPINLOCK[PORT_SPINLOCK_NUMBER] == 0U)) {
    if (port_is_panic_pending()) {
      /* The owner can have halted while holding the lock. Interrupts are
         masked here, therefore the FIFO handler cannot consume the panic
         notification.*/
      __port_smp_halt_from_ram();
    }
  }
  __DMB();
}

/**
 * @brief   Releases the kernel spinlock.
 */
static inline void port_spinlock_release(void) {

  __DMB();
  SIO->SPINLOCK[PORT_SPINLOCK_NUMBER] = (uint32_t)SIO;
}

/**
 * @brief   Returns a core index.
 * @note    The compiler is allowed to merge multiple reads into one, the
 *          value cannot change within a function because threads do not
 *          migrate between cores.
 * @return  The core identifier from 0 to @p PORT_CORES_NUMBER - 1.
 */
static inline core_id_t port_get_core_id(void) {
  uint32_t id;

  /* Same value as SIO->CPUID. Not volatile, see the note above.*/
  __asm__ ("csrr %0, mhartid" : "=r"(id));

  return (core_id_t)id;
}

/**
 * @brief   Returns the current value of the realtime counter.
 * @note    In this port the realtime counter is MTIME, shared by both
 *          cores, it counts at @p RISCV_MTIME_FREQUENCY. The @p mcycle
 *          counter is local to each core.
 *
 * @return              The realtime counter value.
 */
#define port_rt_get_counter_value port_rt_get_counter_value
static inline rtcnt_t port_rt_get_counter_value(void) {

  return *((volatile uint32_t *)(RISCV_SIO_BASE + RISCV_SIO_MTIME_OFFSET));
}

/**
 * @brief   Kernel-lock action with interrupts already masked.
 * @details The interrupts mask is not changed.
 * @pre     @p port_is_masked() returned @p true.
 *
 * @param[in] sts       status word returned by @p port_get_lock_status()
 * @return              The status word for @p chSysRestoreStatusX().
 */
static inline syssts_t port_lock_masked(syssts_t sts) {

  __port_irq_masked.core[port_get_core_id()] = false;
  port_spinlock_take();

  return sts | (syssts_t)PORT_LOCK_STATUS_MASKED;
}

/**
 * @brief   Kernel-unlock action leaving interrupts masked.
 *
 * @param[in] resched   a reschedule is required on this core, it is performed
 *                      after interrupts are enabled again
 */
static inline void port_unlock_masked(bool resched) {

  if (resched) {
    __port_smp_pend_reschedule();
  }
  port_spinlock_release();
  __port_irq_masked.core[port_get_core_id()] = true;
}

/*===========================================================================*/
/* Module late inclusions.                                                   */
/*===========================================================================*/

#endif /* CHCORESMP_H */

/** @} */
