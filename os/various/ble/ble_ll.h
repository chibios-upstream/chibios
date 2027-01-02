/*
    ChibiOS - Copyright (C) 2026 Eric Molitor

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
 * @file    ble_ll.h
 * @brief   BLE link layer core header.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_LL_H
#define BLE_LL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of data channels.
 */
#define BLE_LL_CHANNELS             37U

/**
 * @brief   Size of a channel map in octets, one bit for each channel.
 */
#define BLE_LL_CHANNEL_MAP_SIZE     5U

/**
 * @brief   Size of a device address in octets.
 */
#define BLE_LL_ADDRESS_SIZE         6U

/**
 * @brief   Size of the header of a packet in octets.
 */
#define BLE_LL_HEADER_SIZE          2U

/**
 * @brief   Longest payload of a data channel packet in octets, without the
 *          Data Length Extension.
 */
#define BLE_LL_PAYLOAD_SIZE         27U

/**
 * @brief   Number of control responses that can wait for a transmit slot.
 */
#define BLE_LL_CONTROL_QUEUE_SIZE   2U

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of a transmit slot.
 */
typedef struct {
  /**
   * @brief   The frame is ready to be sent and not acknowledged yet.
   * @details Set by the owner of the link when it has written the frame. It
   *          must not change the frame until this flag is cleared.
   */
  bool                      prepared;
  /**
   * @brief   Header and payload.
   * @details The sequence bits of the header are not used, bleLlHeaders()
   *          replaces them.
   */
  uint8_t                   frame[BLE_LL_HEADER_SIZE + BLE_LL_PAYLOAD_SIZE];
} ble_ll_slot_t;

/**
 * @brief   Type of the state of a link, from one connection event to the next.
 * @details Times are microseconds of a free running 32-bit clock.
 */
typedef struct {
  /**
   * @brief   Transmit slots, one for each value of the sequence number.
   */
  ble_ll_slot_t             slot[2];
  /**
   * @brief   Access address.
   */
  uint32_t                  access;
  /**
   * @brief   Initial value of the CRC, 24 bits.
   */
  uint32_t                  crc;
  /**
   * @brief   Anchor point of the next connection event, the time at which the
   *          packet of the central starts.
   */
  uint32_t                  anchor;
  /**
   * @brief   End of the last packet that was answered, or of the connection
   *          request. The clocks drift apart from here.
   */
  uint32_t                  last_rx;
  /**
   * @brief   Start of the supervision time, the end of the last packet that
   *          was answered or the transmit window of a later connection update.
   */
  uint32_t                  supervision;
  /**
   * @brief   Length of the transmit window of the central in microseconds.
   * @details The first packet of a connection, or after a connection update,
   *          starts within this time after the anchor point. Zero once it has
   *          been answered.
   */
  uint32_t                  window_us;
  /**
   * @brief   Number of past connection events. The low 16 bits are the event
   *          counter of the next one.
   */
  uint32_t                  events;
  /**
   * @brief   Largest drift between the clocks of both devices in ppm, from the
   *          clock accuracy in the connection request.
   */
  uint16_t                  drift_ppm;
  /**
   * @brief   Hop increment of channel selection algorithm #1, 5 to 16.
   */
  uint8_t                   hop;
  /**
   * @brief   Last unmapped channel of channel selection algorithm #1, 0 to 36.
   */
  uint8_t                   channel;
  /**
   * @brief   Sequence number of the next new packet of the central, 0 or 1.
   */
  uint8_t                   expected;
  /**
   * @brief   Transmit slot that was sent last, 0 or 1.
   */
  uint8_t                   current;
  /**
   * @brief   A packet has been answered. The slot sent last can still wait for
   *          its acknowledgment.
   */
  bool                      pending;
  /**
   * @brief   The owner of the link has no room for a packet.
   * @details Set and cleared by the owner before bleLlHeaders(). A new packet
   *          of the next event, also an empty one, is then answered but not
   *          acknowledged, and the central sends it again. bleLlTrack() needs
   *          the value that belongs to the header of the answer, or a packet
   *          that has been acknowledged can be lost.
   * @note    An owner that has no room for data can still take the control
   *          packets. It gets the headers for both values before the event and
   *          selects between them when it knows the type of the packet.
   */
  bool                      busy;
} ble_ll_link_t;

/**
 * @brief   Type of the timing parameters of a connection.
 */
typedef struct {
  /**
   * @brief   Start of the transmit window in units of 1.25 ms, 0 to
   *          @p interval.
   */
  uint16_t                  offset;
  /**
   * @brief   Connection interval in units of 1.25 ms, 6 to 3200.
   */
  uint16_t                  interval;
  /**
   * @brief   Number of events that the peripheral can skip, 0 to 499.
   */
  uint16_t                  latency;
  /**
   * @brief   Supervision timeout in units of 10 ms, 10 to 3200.
   */
  uint16_t                  timeout;
  /**
   * @brief   Length of the transmit window in units of 1.25 ms, 1 to 8 and
   *          less than @p interval.
   */
  uint8_t                   size;
} ble_ll_timing_t;

/**
 * @brief   Type of the parameters of a connection and of its control
 *          procedures.
 */
typedef struct {
  /**
   * @brief   Timing parameters in use.
   */
  ble_ll_timing_t           timing;
  /**
   * @brief   Timing parameters from @p time_instant on.
   */
  ble_ll_timing_t           update;
  /**
   * @brief   Event counter at which @p update takes effect.
   */
  uint16_t                  time_instant;
  /**
   * @brief   Event counter at which @p next_map takes effect.
   */
  uint16_t                  map_instant;
  /**
   * @brief   Channel map in use, channel 0 is the lowest bit of the first
   *          octet.
   */
  uint8_t                   map[BLE_LL_CHANNEL_MAP_SIZE];
  /**
   * @brief   Used channels in ascending order.
   */
  uint8_t                   remap[BLE_LL_CHANNELS];
  /**
   * @brief   Number of used channels, 2 to 37.
   */
  uint8_t                   used;
  /**
   * @brief   Channel map from @p map_instant on.
   */
  uint8_t                   next_map[BLE_LL_CHANNEL_MAP_SIZE];
  /**
   * @brief   Channel selection algorithm #2 is used instead of #1.
   */
  bool                      csa2;
  /**
   * @brief   The version has been sent, that is done once in a connection.
   */
  bool                      version;
  /**
   * @brief   The channel map changes at @p map_instant.
   */
  bool                      new_map;
  /**
   * @brief   The timing parameters change at @p time_instant.
   */
  bool                      new_time;
  /**
   * @brief   Control responses that wait for a transmit slot, each with its
   *          header. The first one is the oldest.
   */
  uint8_t                   control[BLE_LL_CONTROL_QUEUE_SIZE]
                                   [BLE_LL_HEADER_SIZE + BLE_LL_PAYLOAD_SIZE];
  /**
   * @brief   Number of control responses that wait.
   */
  uint8_t                   queued;
} ble_ll_connection_t;

/**
 * @brief   Type of the receive window of a connection event.
 * @details Times are microseconds.
 */
typedef struct {
  /**
   * @brief   Start of the window.
   */
  uint32_t                  start;
  /**
   * @brief   Length of the window, a packet must start in it.
   */
  uint32_t                  window_us;
  /**
   * @brief   Data channel, 0 to 36.
   */
  uint8_t                   channel;
} ble_ll_window_t;

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  bool bleLlConnect(ble_ll_connection_t *conn, ble_ll_link_t *link,
                    const uint8_t *frame, size_t size,
                    const uint8_t local[BLE_LL_ADDRESS_SIZE],
                    uint32_t start);
  bool bleLlExpired(const ble_ll_connection_t *conn,
                    const ble_ll_link_t *link, uint32_t now);
  ble_ll_window_t bleLlNext(ble_ll_connection_t *conn, ble_ll_link_t *link);
  int bleLlControl(ble_ll_connection_t *conn, uint16_t event,
                   const uint8_t *data, size_t size);
  bool bleLlTakeControl(ble_ll_connection_t *conn, ble_ll_slot_t *slot);
  unsigned bleLlCandidate(const ble_ll_link_t *link);
  void bleLlHeaders(const ble_ll_link_t *link, uint8_t headers[4]);
  int bleLlTrack(ble_ll_link_t *link, const uint8_t *frame, uint32_t start,
                 uint32_t interval_us);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

#endif /* BLE_LL_H */

/** @} */
