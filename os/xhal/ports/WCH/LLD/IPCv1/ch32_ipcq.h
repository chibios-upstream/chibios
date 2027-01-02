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
 * @file    IPCv1/ch32_ipcq.h
 * @brief   Message queues between the two cores, header.
 * @details A queue carries messages of a fixed size in one direction. Its
 *          buffer is in a memory both the cores can access, the shared SRAM.
 *          Each core has its own object for its end of the queue. Any number
 *          of threads can use an end.
 *
 *          There are four queues in each direction, numbered from zero.
 *
 *          Order of the operations:
 *          -# The core that starts first calls @p ipcReset(), then
 *             @p ipcqFormat() for each buffer, then it starts the other
 *             core.
 *          -# Each core calls @p ipcqInit(), then the functions initializing
 *             its ends of the queues.
 *          .
 *
 * @addtogroup IPCv1
 * @{
 */

#ifndef CH32_IPCQ_H
#define CH32_IPCQ_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of queues in each direction.
 */
#define IPCQ_QUEUES                     4U

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Header of a queue buffer, in the shared memory.
 * @note    Each counter is written by one core only.
 */
typedef struct {
  volatile uint32_t         wr;         /**< Messages written, free running.*/
  volatile uint32_t         rd;         /**< Messages read, free running.   */
  uint32_t                  size;       /**< Size of a message, in bytes.   */
  uint32_t                  depth;      /**< Messages, a power of two.      */
} ipcq_header_t;

/**
 * @brief   One end of a queue, private to its core.
 */
typedef struct {
  ipcq_header_t             *hp;        /**< Buffer in the shared memory.   */
  uint32_t                  flag;       /**< Flag signaling the other end.  */
  threads_queue_t           waiting;    /**< Threads waiting on this end.   */
} ipcq_end_t;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Size in words of the buffer of a queue.
 *
 * @param[in] type      type of the messages
 * @param[in] depth     number of messages, a power of two
 */
#define IPCQ_BUFFER_WORDS(type, depth)                                      \
  ((sizeof (ipcq_header_t) / 4U) + (((sizeof (type) + 3U) / 4U) * (depth)))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void ipcqFormat(void *buf, size_t size, uint32_t depth);
  void ipcqInit(void);
  void ipcqSenderObjectInit(ipcq_end_t *ep, uint32_t q, void *buf);
  void ipcqReceiverObjectInit(ipcq_end_t *ep, uint32_t q, void *buf);
  msg_t ipcqSendTimeout(ipcq_end_t *ep, const void *mp,
                        sysinterval_t timeout);
  msg_t ipcqReceiveTimeout(ipcq_end_t *ep, void *mp, sysinterval_t timeout);
#ifdef __cplusplus
}
#endif

#endif /* CH32_IPCQ_H */

/** @} */
