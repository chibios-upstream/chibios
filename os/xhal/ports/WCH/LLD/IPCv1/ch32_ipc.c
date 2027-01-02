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
 * @file    IPCv1/ch32_ipc.c
 * @brief   Inter-processor channels helper driver code.
 *
 * @addtogroup IPCv1
 * @{
 */

#include "ch.h"
#include "ch32h417.h"
#include "ch32_isr.h"
#include "ch32_hsem.h"
#include "ch32_ipc.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* Fields of the control register, for channel zero.*/
#define IPC_CTLR_RX_CID_Pos             2U
#define IPC_CTLR_RX_IER                 (1U << 5)
#define IPC_CTLR_CHANNEL_Msk            0xFFU

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

static ipccallback_t ipc_callbacks[IPC_CHANNELS];

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Takes the flags of a channel and calls its callback.
 *
 * @param[in] ch        channel number
 */
static void ipc_serve_interrupt(uint32_t ch) {
  uint32_t flags = (IPC->STS >> (ch * 8U)) & 0xFFU;

  /* Cleared before they are served: a flag set from now on gives another
     interrupt.*/
  IPC->CLR = flags << (ch * 8U);
  (void)IPC->STS;
  __asm__ volatile ("fence iorw, iorw" : : : "memory");

  if ((flags != 0U) && (ipc_callbacks[ch] != NULL)) {
    ipc_callbacks[ch](flags);
  }
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/**
 * @brief   Channel 0 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_IPC_CH0_HANDLER) {

  CH_IRQ_PROLOGUE();

  ipc_serve_interrupt(0U);

  CH_IRQ_EPILOGUE();
}

/**
 * @brief   Channel 1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_IPC_CH1_HANDLER) {

  CH_IRQ_PROLOGUE();

  ipc_serve_interrupt(1U);

  CH_IRQ_EPILOGUE();
}

/**
 * @brief   Channel 2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_IPC_CH2_HANDLER) {

  CH_IRQ_PROLOGUE();

  ipc_serve_interrupt(2U);

  CH_IRQ_EPILOGUE();
}

/**
 * @brief   Channel 3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_IPC_CH3_HANDLER) {

  CH_IRQ_PROLOGUE();

  ipc_serve_interrupt(3U);

  CH_IRQ_EPILOGUE();
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Brings the unit to a known state.
 * @details The flags are undefined after a reset.
 * @note    To be called by the core that starts first, before it starts the
 *          other one.
 *
 * @init
 */
void ipcReset(void) {

  IPC->CTLR = 0U;
  IPC->ENA  = 0U;
  IPC->CLR  = 0xFFFFFFFFU;
}

/**
 * @brief   Starts receiving from a channel on this core.
 * @note    Flags set by the other core before this call are received.
 * @note    @p ipcStart() and @p ipcStop() of a channel must not be called by
 *          two threads at the same time.
 *
 * @param[in] ch        channel number
 * @param[in] cb        callback, called with the flags received
 *
 * @api
 */
void ipcStart(uint32_t ch, ipccallback_t cb) {
  uint32_t n = CH32_IPC_CH0_NUMBER + ch;

  chDbgCheck((ch < IPC_CHANNELS) && (cb != NULL));

  ipc_callbacks[ch] = cb;
  qingke_irq_set_priority(n,
                          RISCV_QINGKE_PRIORITY_BYTE(CH32_IPC_IRQ_PRIORITY));
  qingke_irq_force_clear(n);
  qingke_irq_enable(n);

  /* All the flags are enabled here, the automatic update is not used: it
     only enables a flag when it is set.*/
  hsemSharedModify(&IPC->ENA, 0U, 0xFFU << (ch * 8U));
  hsemSharedModify(&IPC->CTLR, IPC_CTLR_CHANNEL_Msk << (ch * 8U),
                   ((IPC_THIS_CORE << IPC_CTLR_RX_CID_Pos) |
                    IPC_CTLR_RX_IER) << (ch * 8U));
}

/**
 * @brief   Stops receiving from a channel.
 * @note    The threads waiting on the queues are not woken up if the channel
 *          is the one of the queues.
 *
 * @param[in] ch        channel number
 *
 * @api
 */
void ipcStop(uint32_t ch) {
  uint32_t n = CH32_IPC_CH0_NUMBER + ch;

  chDbgCheck(ch < IPC_CHANNELS);

  hsemSharedModify(&IPC->CTLR, IPC_CTLR_CHANNEL_Msk << (ch * 8U), 0U);
  hsemSharedModify(&IPC->ENA, 0xFFU << (ch * 8U), 0U);
  qingke_irq_disable(n);
  qingke_irq_force_clear(n);
  ipc_callbacks[ch] = NULL;
}

/** @} */
