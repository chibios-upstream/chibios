/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio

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
 * @file    CH32V205/rvparams.h
 * @brief   RISC-V QingKe parameters for the CH32V205.
 *
 * @defgroup RISCV_QINGKE_CH32V205 CH32V205 RISC-V QingKe Specific Parameters
 * @ingroup RISCV_QINGKE_SPECIFIC
 * @details This file contains the RISC-V QingKe specific parameters for the
 *          CH32V205 platform.
 * @{
 */

#ifndef RVPARAMS_H
#define RVPARAMS_H

/* Standard RISC-V CSR definitions shared across all RISC-V ports.*/
#include "riscv_csr.h"

/**
 * @brief   RISC-V architecture identifier.
 * @note    The QingKe V3B of the CH32V205 implements RV32IMCB, the port is
 *          built for the RV32IMC subset. There are no atomics and there is
 *          no FPU.
 */
#define RISCV_ARCH                  rv32imc

/**
 * @brief   QingKe core identifier.
 */
#define RISCV_QINGKE                1

/**
 * @brief   QingKe core model.
 */
#define RISCV_QINGKE_MODEL          "V3B"

/**
 * @brief   Number of interrupt vectors.
 * @note    The CH32V205 has interrupt numbers 0-84, the numbers below 16
 *          belong to the core: 12 is the SysTick, 14 is the software
 *          interrupt.
 */
#define RISCV_NUM_INTERRUPTS        85

/**
 * @brief   Number of implemented PFIC priority bits, from bit 7 down.
 */
#define RISCV_PFIC_PRIORITY_BITS    2

/**
 * @brief   Number of hardware interrupt nesting levels.
 */
#define RISCV_PFIC_NESTING_LEVELS   2

/**
 * @brief   The QingKe V3B has no PMP support.
 */
#define RISCV_PMP_PRESENT           0

/**
 * @brief   QingKe custom CSR addresses.
 * @note    The reference manual (9.5.4.4) gives @p GINTENR as writable only
 *          when @p CORECFGR_IE_REMAP_EN is set, and as a read only copy of
 *          @p mstatus otherwise.
 */
#define CSR_GINTENR                 0x800   /* Mirror of MIE and MPIE       */
#define CSR_INTSYSCR                0x804   /* Interrupt system control     */
#define CSR_CORECFGR                0xBC0   /* Core configuration           */
#define CSR_INESTCR                 0xBC1   /* Interrupt nesting control    */

/**
 * @brief   INTSYSCR bit definitions.
 */
#define INTSYSCR_HWSTKEN            (1U << 0)   /* Hardware stacking        */
#define INTSYSCR_INESTEN            (1U << 1)   /* Interrupt nesting        */
#define INTSYSCR_PREEMPT_1BIT       (1U << 2)   /* One preemption bit       */
#define INTSYSCR_PREEMPT_2BIT       (1U << 3)   /* Two preemption bits      */

/**
 * @brief   CORECFGR bit definitions.
 */
#define CORECFGR_FETCH_MODE1        (1U << 0)   /* Instruction prefetch     */
#define CORECFGR_IE_REMAP_EN        (1U << 5)   /* GINTENR writable         */

/* Standard RISC-V CSR addresses, MSTATUS/MIE/MCAUSE bit definitions are
   provided by riscv_csr.h (included above).*/

#endif /* RVPARAMS_H */

/** @} */
