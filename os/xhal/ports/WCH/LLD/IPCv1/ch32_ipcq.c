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
 * @file    IPCv1/ch32_ipcq.c
 * @brief   Message queues between the two cores, code.
 *
 * @addtogroup IPCv1
 * @{
 */

#include "ch.h"
#include "ch32h417.h"
#include "ch32_isr.h"
#include "ch32_hsem.h"
#include "ch32_ipc.h"
#include "ch32_ipcq.h"

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* Flags of the channel towards a core: bits 0 to 3, there are messages in the
   queue it receives from, bits 4 to 7, there is space in the queue it sends
   to.*/
#define IPCQ_DATA_FLAG(q)               (1U << (q))
#define IPCQ_SPACE_FLAG(q)              (1U << ((q) + IPCQ_QUEUES))

#define IPCQ_FENCE()                                                        \
  __asm__ volatile ("fence iorw, iorw" : : : "memory")

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/* Ends of this core, indexed by the flag that wakes them up.*/
static ipcq_end_t *ipcq_ends[IPCQ_QUEUES * 2U];

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Wakes up the threads of the ends signaled by the other core.
 *
 * @param[in] flags     flags received
 */
static void ipcq_callback(uint32_t flags) {
  uint32_t i;

  chSysLockFromISR();
  for (i = 0U; i < (IPCQ_QUEUES * 2U); i++) {
    if (((flags & (1U << i)) != 0U) && (ipcq_ends[i] != NULL)) {
      chThdDequeueAllI(&ipcq_ends[i]->waiting, MSG_OK);
    }
  }
  chSysUnlockFromISR();
}

/**
 * @brief   Address of a message in the shared memory.
 * @note    Each message starts at a word.
 */
static inline uint32_t *ipcq_slot(ipcq_header_t *hp, uint32_t n) {

  return (uint32_t *)(hp + 1) + ((n & (hp->depth - 1U)) *
                                 ((hp->size + 3U) / 4U));
}

/**
 * @brief   Copies a message, four words at a time, then the words and the
 *          bytes left.
 * @note    Nothing is read or written past the size of the message.
 */
static inline void ipcq_copy(uint32_t *dp, const uint32_t *sp, uint32_t size) {
  uint8_t *dbp;
  const uint8_t *sbp;

  while (size >= 16U) {
    uint32_t w0 = sp[0], w1 = sp[1], w2 = sp[2], w3 = sp[3];

    dp[0] = w0;
    dp[1] = w1;
    dp[2] = w2;
    dp[3] = w3;
    dp   += 4;
    sp   += 4;
    size -= 16U;
  }
  while (size >= 4U) {
    *dp++ = *sp++;
    size -= 4U;
  }

  dbp = (uint8_t *)dp;
  sbp = (const uint8_t *)sp;
  while (size > 0U) {
    *dbp++ = *sbp++;
    size--;
  }
}

/**
 * @brief   Common part of the initialization of an end.
 */
static void ipcq_end_init(ipcq_end_t *ep, void *buf, uint32_t tx, uint32_t rx) {

  chDbgCheck((ep != NULL) && (buf != NULL));

  ep->hp   = (ipcq_header_t *)buf;
  ep->flag = tx;
  chThdQueueObjectInit(&ep->waiting);

  /* The interrupt handler of this core finds a complete object. There is no
     critical zone: the kernel could not be running yet.*/
  __asm__ volatile ("" : : : "memory");
  ipcq_ends[rx] = ep;

  /* If this core has been started again alone it could have been stopped
     before signaling a change: the other one checks the queue again.*/
  ipcSignalX(IPC_QUEUES_CHANNEL(IPC_OTHER_CORE), tx);
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Prepares the buffer of a queue.
 * @note    To be called by the core that starts first, before it starts the
 *          other one.
 *
 * @param[out] buf      buffer in the shared memory, aligned to a word, of
 *                      @p IPCQ_BUFFER_WORDS() words
 * @param[in] size      size of a message, in bytes
 * @param[in] depth     number of messages, a power of two
 *
 * @init
 */
void ipcqFormat(void *buf, size_t size, uint32_t depth) {
  ipcq_header_t *hp = (ipcq_header_t *)buf;

  chDbgCheck((buf != NULL) && (((uint32_t)buf & 3U) == 0U) && (size > 0U) &&
             (depth > 0U) && ((depth & (depth - 1U)) == 0U));

  hp->wr    = 0U;
  hp->rd    = 0U;
  hp->size  = (uint32_t)size;
  hp->depth = depth;
  IPCQ_FENCE();
}

/**
 * @brief   Starts receiving the signals of the queues on this core.
 *
 * @init
 */
void ipcqInit(void) {

  ipcStart(IPC_QUEUES_CHANNEL(IPC_THIS_CORE), ipcq_callback);
}

/**
 * @brief   Initializes the sending end of a queue.
 *
 * @param[out] ep       pointer to the @p ipcq_end_t object
 * @param[in] q         queue number, among those from this core to the other
 * @param[in] buf       buffer prepared by @p ipcqFormat()
 *
 * @init
 */
void ipcqSenderObjectInit(ipcq_end_t *ep, uint32_t q, void *buf) {

  chDbgCheck(q < IPCQ_QUEUES);

  ipcq_end_init(ep, buf, IPCQ_DATA_FLAG(q), q + IPCQ_QUEUES);
}

/**
 * @brief   Initializes the receiving end of a queue.
 *
 * @param[out] ep       pointer to the @p ipcq_end_t object
 * @param[in] q         queue number, among those from the other core to this
 * @param[in] buf       buffer prepared by @p ipcqFormat()
 *
 * @init
 */
void ipcqReceiverObjectInit(ipcq_end_t *ep, uint32_t q, void *buf) {

  chDbgCheck(q < IPCQ_QUEUES);

  ipcq_end_init(ep, buf, IPCQ_SPACE_FLAG(q), q);
}

/**
 * @brief   Sends a message to the other core.
 * @details The message is copied, in a critical zone. The other core is
 *          interrupted when the queue was empty.
 * @note    When the time has expired a last attempt is made: the operation can
 *          still succeed, a little after its time.
 *
 * @param[in] ep        pointer to the sending end
 * @param[in] mp        pointer to the message, aligned to a word
 * @param[in] timeout   the number of ticks before the operation timeouts, or
 *                      @p TIME_IMMEDIATE or @p TIME_INFINITE
 * @return              The operation status.
 * @retval MSG_OK       if the message is in the queue.
 * @retval MSG_TIMEOUT  if the queue has been full for the specified time.
 *
 * @api
 */
msg_t ipcqSendTimeout(ipcq_end_t *ep, const void *mp, sysinterval_t timeout) {
  ipcq_header_t *hp = ep->hp;
  systime_t start;
  uint32_t wr;

  chSysLock();
  start = chVTGetSystemTimeX();

  /* Other threads can have sent something during a wait.*/
  while (true) {
    wr = hp->wr;
    if ((wr - hp->rd) < hp->depth) {
      break;
    }
    if (hsemWaitS(&ep->waiting, &start, &timeout) != MSG_OK) {
      chSysUnlock();
      return MSG_TIMEOUT;
    }
  }

  ipcq_copy(ipcq_slot(hp, wr), (const uint32_t *)mp, hp->size);

  /* The message before the counter, and the counter before the check. The
     receiver does the same with its counter: at least one of the two sees
     the change of the other, no wake up is lost.*/
  IPCQ_FENCE();
  hp->wr = wr + 1U;
  IPCQ_FENCE();
  if (hp->rd == wr) {
    ipcSignalX(IPC_QUEUES_CHANNEL(IPC_OTHER_CORE), ep->flag);
  }
  chSysUnlock();

  return MSG_OK;
}

/**
 * @brief   Receives a message from the other core.
 * @details The message is copied, in a critical zone. The other core is
 *          interrupted when the queue was full.
 * @note    When the time has expired a last attempt is made: the operation can
 *          still succeed, a little after its time.
 *
 * @param[in] ep        pointer to the receiving end
 * @param[out] mp       pointer to the message, aligned to a word
 * @param[in] timeout   the number of ticks before the operation timeouts, or
 *                      @p TIME_IMMEDIATE or @p TIME_INFINITE
 * @return              The operation status.
 * @retval MSG_OK       if a message has been received.
 * @retval MSG_TIMEOUT  if the queue has been empty for the specified time.
 *
 * @api
 */
msg_t ipcqReceiveTimeout(ipcq_end_t *ep, void *mp, sysinterval_t timeout) {
  ipcq_header_t *hp = ep->hp;
  systime_t start;
  uint32_t rd;

  chSysLock();
  start = chVTGetSystemTimeX();

  /* Other threads can have received something during a wait.*/
  while (true) {
    rd = hp->rd;
    if (hp->wr != rd) {
      break;
    }
    if (hsemWaitS(&ep->waiting, &start, &timeout) != MSG_OK) {
      chSysUnlock();
      return MSG_TIMEOUT;
    }
  }

  IPCQ_FENCE();
  ipcq_copy((uint32_t *)mp, ipcq_slot(hp, rd), hp->size);

  /* See the sender.*/
  IPCQ_FENCE();
  hp->rd = rd + 1U;
  IPCQ_FENCE();
  if ((hp->wr - rd) >= hp->depth) {
    ipcSignalX(IPC_QUEUES_CHANNEL(IPC_OTHER_CORE), ep->flag);
  }
  chSysUnlock();

  return MSG_OK;
}

/** @} */
