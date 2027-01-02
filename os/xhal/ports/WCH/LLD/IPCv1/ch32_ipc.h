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
 * @file    IPCv1/ch32_ipc.h
 * @brief   Inter-processor channels helper driver header.
 * @details Each of the four channels carries eight flags to one core. The
 *          sender sets flags, the receiver gets an interrupt and a callback
 *          with the flags. Flags set again before they are served are
 *          received once.
 * @note    This driver only needs the kernel, RT or NIL, not the HAL.
 *
 * @addtogroup IPCv1
 * @{
 */

#ifndef CH32_IPC_H
#define CH32_IPC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of channels.
 */
#define IPC_CHANNELS                    4U

/**
 * @brief   Number of this core: 0 is the V3F, 1 is the V5F.
 */
#define IPC_THIS_CORE                   ((uint32_t)RISCV_QINGKE_STK_INDEX)

/**
 * @brief   Number of the other core.
 */
#define IPC_OTHER_CORE                  (1U - IPC_THIS_CORE)

/**
 * @brief   Channel used by the queues to signal a core.
 */
#define IPC_QUEUES_CHANNEL(core)        (core)

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Channels interrupt priority level.
 */
#if !defined(CH32_IPC_IRQ_PRIORITY) || defined(__DOXYGEN__)
#define CH32_IPC_IRQ_PRIORITY           14
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a channel callback.
 * @note    It is called from the interrupt handler, not in a critical zone.
 *
 * @param[in] flags     flags received, one bit each, 0 to 7
 */
typedef void (*ipccallback_t)(uint32_t flags);

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Sets some flags of a channel towards the other core.
 * @details The memory written before this call is visible to the other core
 *          when it receives the flags.
 *
 * @param[in] ch        channel number
 * @param[in] flags     flags to be set, one bit each, 0 to 7
 *
 * @xclass
 */
static inline void ipcSignalX(uint32_t ch, uint32_t flags) {

  __asm__ volatile ("fence iorw, iorw" : : : "memory");
  IPC->SET = (flags & 0xFFU) << (ch * 8U);
}

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void ipcReset(void);
  void ipcStart(uint32_t ch, ipccallback_t cb);
  void ipcStop(uint32_t ch);
#ifdef __cplusplus
}
#endif

#endif /* CH32_IPC_H */

/** @} */
