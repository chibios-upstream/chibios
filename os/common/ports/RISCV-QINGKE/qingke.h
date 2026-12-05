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
 * @file    RISCV-QINGKE/qingke.h
 * @brief   QingKe core peripherals support.
 * @details Provides the register definitions of the two peripherals that
 *          belong to the QingKe core, the PFIC interrupt controller and the
 *          SysTick, and the functions for controlling interrupt sources.
 *
 * @note    The definitions come from the CH32V205 reference manual and from
 *          the QingKe V3 processor manual. The register definitions are
 *          usable from assembly modules too.
 *
 * @addtogroup RISCV_QINGKE_IRQ
 * @{
 */

#ifndef QINGKE_H
#define QINGKE_H

#if !defined(_FROM_ASM_)
#include <stdint.h>
#endif

#include "rvparams.h"

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/* QingKe CSR addresses (CSR_INTSYSCR, CSR_CORECFGR, etc.) are defined in
   rvparams.h which is included above. */

/**
 * @name    PFIC registers
 * @{
 */
#define QINGKE_PFIC_BASE            0xE000E000  /**< PFIC base address      */
#define QINGKE_PFIC_ISR             0x000       /**< Enable status          */
#define QINGKE_PFIC_IPR             0x020       /**< Pending status         */
#define QINGKE_PFIC_ITHRESDR        0x040       /**< Priority threshold     */
#define QINGKE_PFIC_GISR            0x04C       /**< Global status          */
#define QINGKE_PFIC_VTFIDR          0x050       /**< VTF interrupt numbers  */
#define QINGKE_PFIC_VTFADDRR        0x060       /**< VTF addresses          */
#define QINGKE_PFIC_IENR            0x100       /**< Enable set             */
#define QINGKE_PFIC_IRER            0x180       /**< Enable clear           */
#define QINGKE_PFIC_IPSR            0x200       /**< Pending set            */
#define QINGKE_PFIC_IPRR            0x280       /**< Pending clear          */
#define QINGKE_PFIC_IACTR           0x300       /**< Active status          */
#define QINGKE_PFIC_IPRIOR          0x400       /**< Priorities, one byte   */
#define QINGKE_PFIC_SCTLR           0xD10       /**< System control         */
/** @} */

/**
 * @name    PFIC registers fields
 * @{
 */
#define QINGKE_PFIC_GISR_NESTSTA_MASK   0x000000FF  /**< Nesting status     */
#define QINGKE_PFIC_SCTLR_SYSRST        0x80000000  /**< System reset       */
/** @} */

/**
 * @name    SysTick registers
 * @{
 */
#define QINGKE_STK_BASE             0xE000F000  /**< SysTick base address   */
#define QINGKE_STK_CTLR             0x00        /**< Control                */
#define QINGKE_STK_SR               0x04        /**< Status                 */
#define QINGKE_STK_CNT              0x08        /**< Counter                */
#define QINGKE_STK_CMP              0x10        /**< Compare value          */
/** @} */

/**
 * @name    SysTick registers fields
 * @{
 */
#define QINGKE_STK_CTLR_STE         0x01        /**< Counter enable         */
#define QINGKE_STK_CTLR_STIE        0x02        /**< Interrupt enable       */
#define QINGKE_STK_CTLR_STCLK       0x04        /**< 1 = HCLK, 0 = HCLK/8   */
#define QINGKE_STK_CTLR_STRE        0x08        /**< Auto reload            */
#define QINGKE_STK_CTLR_MODE        0x10        /**< 1 = down counting      */
/** @} */

/**
 * @name    Core interrupt numbers
 * @{
 */
#define QINGKE_IRQ_SYSTICK          12          /**< SysTick interrupt      */
#define QINGKE_IRQ_SOFTWARE         14          /**< Software interrupt     */
/** @} */

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/* The following code is not processed when the file is included from an
   asm module.*/
#if !defined(_FROM_ASM_)

/**
 * @name    Registers access macros
 * @{
 */
/**
 * @brief   Accesses a 32 bits register.
 *
 * @param[in] base      base address of the peripheral
 * @param[in] offset    offset of the register
 */
#define QINGKE_REG32(base, offset)                                          \
  (*(volatile uint32_t *)((uint32_t)(base) + (uint32_t)(offset)))

/**
 * @brief   Accesses an 8 bits register.
 *
 * @param[in] base      base address of the peripheral
 * @param[in] offset    offset of the register
 */
#define QINGKE_REG8(base, offset)                                           \
  (*(volatile uint8_t *)((uint32_t)(base) + (uint32_t)(offset)))

/**
 * @brief   Accesses a PFIC register.
 *
 * @param[in] offset    offset of the register
 */
#define QINGKE_PFIC(offset)         QINGKE_REG32(QINGKE_PFIC_BASE, offset)

/**
 * @brief   Accesses a SysTick register.
 *
 * @param[in] offset    offset of the register
 */
#define QINGKE_STK(offset)          QINGKE_REG32(QINGKE_STK_BASE, offset)
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Enable an interrupt.
 *
 * @param[in] irq       IRQ number
 */
static inline void qingke_irq_enable(uint32_t irq) {

  QINGKE_PFIC(QINGKE_PFIC_IENR + ((irq >> 5) * 4U)) = 1U << (irq & 31U);
}

/**
 * @brief   Disable an interrupt.
 * @note    The reference manual asks for a @p fence.i after masking an
 *          interrupt through the PFIC.
 *
 * @param[in] irq       IRQ number
 */
static inline void qingke_irq_disable(uint32_t irq) {

  QINGKE_PFIC(QINGKE_PFIC_IRER + ((irq >> 5) * 4U)) = 1U << (irq & 31U);
  __asm__ volatile ("fence.i");
}

/**
 * @brief   Set the priority of an interrupt.
 * @note    Only the bits from bit 7 down to bit
 *          8 - @p RISCV_PFIC_PRIORITY_BITS are implemented, lower values
 *          are more urgent.
 * @note    In the advanced kernel mode a priority of the fast class must
 *          only be given to an interrupt routed to its handler with
 *          @p qingke_irq_set_fast_vector().
 *
 * @param[in] irq       IRQ number
 * @param[in] priority  priority byte
 */
static inline void qingke_irq_set_priority(uint32_t irq, uint8_t priority) {

  QINGKE_REG8(QINGKE_PFIC_BASE, QINGKE_PFIC_IPRIOR + irq) = priority;
}

/**
 * @brief   Force an interrupt.
 *
 * @param[in] irq       IRQ number
 */
static inline void qingke_irq_force(uint32_t irq) {

  QINGKE_PFIC(QINGKE_PFIC_IPSR + ((irq >> 5) * 4U)) = 1U << (irq & 31U);
}

/**
 * @brief   Routes an interrupt to a handler through a vector-table-free
 *          (VTF) channel.
 * @details The core jumps to the handler without reading the vector table.
 *          This is how handlers of the fast class are installed: they must
 *          never go through the common kernel interrupt entry.
 * @note    This is a configuration time operation: the interrupt must be
 *          disabled in the PFIC and the channel must not be serving another
 *          enabled interrupt. The channel is switched off while it is
 *          updated and all interrupts are masked for the duration, the four
 *          channels share one register.
 * @note    An interrupt routed this way must be given a priority of the fast
 *          class before being enabled, and an interrupt with a priority of
 *          the fast class must be routed this way: the kernel interrupt
 *          entry does not support being preempted by itself.
 *
 * @param[in] channel   VTF channel, 0..3
 * @param[in] irq       interrupt number
 * @param[in] handler   handler declared with @p PORT_FAST_IRQ_HANDLER()
 */
static inline void qingke_irq_set_fast_vector(uint32_t channel, uint32_t irq,
                                              void (*handler)(void)) {
  uint32_t idr, sts;

  channel &= 3U;
  __asm__ volatile ("csrrci %0, mstatus, 8" : "=r" (sts) : : "memory");
  QINGKE_PFIC(QINGKE_PFIC_VTFADDRR + (channel * 4U)) = 0U;
  idr  = QINGKE_PFIC(QINGKE_PFIC_VTFIDR);
  idr &= ~(0xFFU << (channel * 8U));
  idr |= (irq & 0xFFU) << (channel * 8U);
  QINGKE_PFIC(QINGKE_PFIC_VTFIDR) = idr;
  QINGKE_PFIC(QINGKE_PFIC_VTFADDRR + (channel * 4U)) = (uint32_t)handler | 1U;
  __asm__ volatile ("csrs mstatus, %0" : : "r" (sts & 8U) : "memory");
}

/**
 * @brief   Switches a vector-table-free (VTF) channel off.
 * @note    The interrupt it was serving must have been disabled first, it
 *          would otherwise reach the common kernel interrupt entry.
 *
 * @param[in] channel   VTF channel, 0..3
 */
static inline void qingke_irq_clear_fast_vector(uint32_t channel) {

  QINGKE_PFIC(QINGKE_PFIC_VTFADDRR + ((channel & 3U) * 4U)) = 0U;
}

/**
 * @brief   Clears a pending interrupt.
 *
 * @param[in] irq       interrupt number
 */
static inline void qingke_irq_force_clear(uint32_t irq) {

  QINGKE_PFIC(QINGKE_PFIC_IPRR + ((irq >> 5) * 4U)) = 1U << (irq & 31U);
}

#endif /* !defined(_FROM_ASM_) */

#endif /* QINGKE_H */

/** @} */
