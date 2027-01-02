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
 * @file    ble_ll.c
 * @brief   BLE link layer core code.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#include <string.h>

#include "ble_ll.h"
#include "ble_bytes.h"

/*===========================================================================*/
/* Module local definitions.                                                 */
/*===========================================================================*/

/**
 * @name    Header of an advertising channel packet
 * @{
 */
#define ADV_PDU_TYPE_MASK           0x0FU
#define ADV_PDU_CONNECT_IND         0x05U
#define ADV_PDU_CHSEL               0x20U
#define ADV_PDU_RXADD               0x80U
/** @} */

/**
 * @name    Fields of a CONNECT_IND, offsets from its header
 * @{
 */
#define CONNECT_IND_ADVA            8U
#define CONNECT_IND_AA              14U
#define CONNECT_IND_CRCINIT         18U
#define CONNECT_IND_TIMING          21U
#define CONNECT_IND_CHM             30U
#define CONNECT_IND_HOP_SCA         35U
#define CONNECT_IND_SIZE            36U
/** @} */

/**
 * @name    Timing parameters in a packet, offsets from the first field
 * @details A CONNECT_IND and an LL_CONNECTION_UPDATE_IND have the same order.
 * @{
 */
#define TIMING_WINSIZE              0U
#define TIMING_WINOFFSET            1U
#define TIMING_INTERVAL             3U
#define TIMING_LATENCY              5U
#define TIMING_TIMEOUT              7U
/** @} */

/**
 * @name    Limits of the connection parameters
 * @{
 */
#define HOP_MASK                    0x1FU
#define HOP_MIN                     5U
#define HOP_MAX                     16U
#define WINSIZE_MIN                 1U
#define WINSIZE_MAX                 8U
#define INTERVAL_MIN                6U
#define INTERVAL_MAX                3200U
#define LATENCY_MAX                 499U
#define TIMEOUT_MIN                 10U
#define TIMEOUT_MAX                 3200U
#define USED_CHANNELS_MIN           2U
/** @} */

/**
 * @name    Rules for the access address of a connection
 * @{
 */
#define ADV_ACCESS_ADDRESS          0x8E89BED6U
#define ACCESS_RUN_MAX              6U
#define ACCESS_TRANSITIONS_MAX      24U
#define ACCESS_HIGH_TRANSITIONS_MIN 2U
/** @} */

/**
 * @name    Header of a data channel packet
 * @{
 */
#define DATA_PDU_LLID_CONTINUATION  0x01U
#define DATA_PDU_LLID_CONTROL       0x03U
#define DATA_PDU_NESN               0x04U
#define DATA_PDU_SN                 0x08U
/** @} */

/**
 * @name    Opcodes of the link layer control packets
 * @{
 */
#define LL_CONNECTION_UPDATE_IND    0x00U
#define LL_CHANNEL_MAP_IND          0x01U
#define LL_TERMINATE_IND            0x02U
#define LL_ENC_REQ                  0x03U
#define LL_UNKNOWN_RSP              0x07U
#define LL_FEATURE_REQ              0x08U
#define LL_FEATURE_RSP              0x09U
#define LL_VERSION_IND              0x0CU
#define LL_REJECT_IND               0x0DU
#define LL_REJECT_EXT_IND           0x11U
#define LL_PING_RSP                 0x13U
/** @} */

/**
 * @name    Sizes of the link layer control packets, with the opcode
 * @{
 */
#define LL_CONNECTION_UPDATE_IND_SIZE 12U
#define LL_CHANNEL_MAP_IND_SIZE     8U
#define LL_UNKNOWN_RSP_SIZE         2U
#define LL_FEATURE_RSP_SIZE         9U
#define LL_VERSION_IND_SIZE         6U
#define LL_REJECT_IND_SIZE          2U
/** @} */

/**
 * @name    Offsets of the instants from the opcode
 * @{
 */
#define LL_CONNECTION_UPDATE_IND_INSTANT 10U
#define LL_CHANNEL_MAP_IND_INSTANT  6U
/** @} */

/**
 * @brief   Feature "LE Channel Selection Algorithm #2", in the second octet.
 */
#define FEATURE_1_CSA2              0x40U

/**
 * @name    Content of the version packet
 * @{
 */
#define VERSNR_CORE_5_0             9U      /**< @brief Core version 5.0.   */
#define COMPID_NONE                 0xFFU   /**< @brief Both octets.        */
#define SUBVERSNR                   1U
/** @} */

/**
 * @brief   Error code "Unsupported Remote Feature".
 */
#define UNSUPPORTED_REMOTE_FEATURE  0x1AU

/**
 * @brief   Smallest distance to an instant that is in the past.
 * @details The distance is taken modulo 65536.
 */
#define INSTANT_PASSED              32767U

/**
 * @brief   Number of events within which the first packet must arrive.
 */
#define ESTABLISHMENT_EVENTS        6U

/**
 * @brief   Unit of the connection interval and of the transmit window in
 *          microseconds.
 * @details Products with it need 32 bits, also if an int has only 16.
 */
#define UNIT_US                     ((uint32_t)1250U)

/**
 * @brief   Unit of the supervision timeout in microseconds.
 */
#define TIMEOUT_UNIT_US             ((uint32_t)10000U)

/**
 * @brief   Time between two packets in microseconds.
 */
#define T_IFS_US                    150U

/**
 * @brief   Time of an octet on air at LE 1M in microseconds.
 */
#define OCTET_US                    8U

/**
 * @brief   Octets of a packet on air besides its payload: preamble, access
 *          address, header and CRC.
 */
#define AIR_OVERHEAD                (1U + 4U + BLE_LL_HEADER_SIZE + 3U)

/**
 * @brief   Time of a packet on air at LE 1M in microseconds.
 *
 * @param[in] n         size of the payload in octets
 */
#define AIR_TIME_US(n)              ((AIR_OVERHEAD + (n)) * OCTET_US)

/**
 * @brief   Time from the start of a receive window to the anchor point in
 *          microseconds, without the allowance for the drift of the clocks.
 * @details It is for the time error of the radio and for a central that is not
 *          on time.
 */
#define WINDOW_LEAD_US              700U

/**
 * @brief   Allowance for the clock of the peripheral in ppm.
 * @details The clock stays on during a connection.
 */
#define LOCAL_PPM                   100U

/**
 * @brief   Allowance for the jitter of the clock of the central in
 *          microseconds.
 */
#define JITTER_US                   16U

/*===========================================================================*/
/* Module exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module local types.                                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module local variables.                                                   */
/*===========================================================================*/

/**
 * @brief   Worst clock of the central in ppm for each value of the field SCA.
 */
static const uint16_t ll_sca_ppm[8] = {
  500U, 250U, 150U, 100U, 75U, 50U, 30U, 20U
};

/**
 * @brief   Response to a request for encryption.
 */
static const uint8_t ll_reject_ind[LL_REJECT_IND_SIZE] = {
  LL_REJECT_IND, UNSUPPORTED_REMOTE_FEATURE
};

/**
 * @brief   Response with the features of the link layer.
 */
static const uint8_t ll_feature_rsp[LL_FEATURE_RSP_SIZE] = {
  LL_FEATURE_RSP, 0U, FEATURE_1_CSA2
};

/**
 * @brief   Response with the version of the link layer.
 */
static const uint8_t ll_version_ind[LL_VERSION_IND_SIZE] = {
  LL_VERSION_IND, VERSNR_CORE_5_0, COMPID_NONE, COMPID_NONE, SUBVERSNR, 0U
};

/*===========================================================================*/
/* Module local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Checks the access address of a new connection.
 * @details The rules are those of a device without LE Coded PHY.
 *
 * @param[in] access    access address
 * @return              The result of the check.
 * @retval true         if the access address is allowed.
 * @retval false        if the access address is not allowed.
 *
 * @notapi
 */
static bool ll_access_valid(uint32_t access) {
  uint32_t diff = access ^ ADV_ACCESS_ADDRESS;
  unsigned i, run = 1U, transitions = 0U, high = 0U;

  /* Not the address of the advertising channels, also not with one different
     bit, and not four equal octets.*/
  if (((diff & (diff - 1U)) == 0U) ||
      (access == ((access & 0xFFU) * 0x01010101U))) {
    return false;
  }

  for (i = 1U; i < 32U; i++) {
    if ((((access >> i) ^ (access >> (i - 1U))) & 1U) != 0U) {
      run = 1U;
      transitions++;
      /* Both bits are among the six most significant ones.*/
      if (i > 26U) {
        high++;
      }
    }
    else {
      run++;
      if (run > ACCESS_RUN_MAX) {
        return false;
      }
    }
  }

  return (transitions <= ACCESS_TRANSITIONS_MAX) &&
         (high >= ACCESS_HIGH_TRANSITIONS_MIN);
}

/**
 * @brief   Reads and checks the timing parameters of a packet.
 *
 * @param[out] timing   timing parameters, not changed if they are not valid
 * @param[in] fields    first of the five fields
 * @return              The result of the check.
 * @retval true         if all the parameters are valid.
 * @retval false        if a parameter is not valid.
 *
 * @notapi
 */
static bool ll_get_timing(ble_ll_timing_t *timing, const uint8_t *fields) {
  uint32_t size     = fields[TIMING_WINSIZE];
  uint32_t offset   = bleGet16(&fields[TIMING_WINOFFSET]);
  uint32_t interval = bleGet16(&fields[TIMING_INTERVAL]);
  uint32_t latency  = bleGet16(&fields[TIMING_LATENCY]);
  uint32_t timeout  = bleGet16(&fields[TIMING_TIMEOUT]);

  /* The last condition is a timeout longer than two effective intervals, 10 ms
     are eight times 1.25 ms.*/
  if ((interval < INTERVAL_MIN) || (interval > INTERVAL_MAX) ||
      (size < WINSIZE_MIN) || (size > WINSIZE_MAX) || (size >= interval) ||
      (offset > interval) || (latency > LATENCY_MAX) ||
      (timeout < TIMEOUT_MIN) || (timeout > TIMEOUT_MAX) ||
      ((8U * timeout) <= (2U * (1U + latency) * interval))) {
    return false;
  }

  timing->offset   = (uint16_t)offset;
  timing->interval = (uint16_t)interval;
  timing->latency  = (uint16_t)latency;
  timing->timeout  = (uint16_t)timeout;
  timing->size     = (uint8_t)size;

  return true;
}

/**
 * @brief   Checks if a channel map uses a channel.
 *
 * @param[in] map       channel map
 * @param[in] channel   channel, 0 to 36
 * @return              The state of the channel.
 * @retval true         if the channel is used.
 * @retval false        if the channel is not used.
 *
 * @notapi
 */
static bool ll_channel_used(const uint8_t *map, unsigned channel) {

  return (map[channel / 8U] & (1U << (channel % 8U))) != 0U;
}

/**
 * @brief   Checks a channel map.
 * @details The bits after the last channel are reserved and ignored.
 *
 * @param[in] map       channel map
 * @return              The result of the check.
 * @retval true         if the channel map has enough used channels.
 * @retval false        if the channel map has too few used channels.
 *
 * @notapi
 */
static bool ll_map_valid(const uint8_t *map) {
  unsigned i, count = 0U;

  for (i = 0U; i < BLE_LL_CHANNELS; i++) {
    if (ll_channel_used(map, i)) {
      count++;
    }
  }

  return count >= USED_CHANNELS_MIN;
}

/**
 * @brief   Makes a channel map the one in use.
 *
 * @param[in,out] conn  connection
 * @param[in] map       valid channel map
 *
 * @notapi
 */
static void ll_set_map(ble_ll_connection_t *conn, const uint8_t *map) {
  unsigned i;

  memcpy(conn->map, map, sizeof conn->map);
  conn->used = 0U;
  for (i = 0U; i < BLE_LL_CHANNELS; i++) {
    if (ll_channel_used(map, i)) {
      conn->remap[conn->used] = (uint8_t)i;
      conn->used++;
    }
  }
}

/**
 * @brief   Computes the pseudo random number of an event.
 * @details It is the one of channel selection algorithm #2.
 *
 * @param[in] access    access address
 * @param[in] event     event counter
 * @return              The pseudo random number.
 *
 * @notapi
 */
static uint32_t ll_event_random(uint32_t access, uint16_t event) {
  uint32_t id = (access ^ (access >> 16)) & 0xFFFFU;
  uint32_t prn = event ^ id;
  unsigned i;

  for (i = 0U; i < 3U; i++) {
    /* Reverses the order of the bits in each of the two octets.*/
    prn = ((prn & 0xAAAAU) >> 1) | ((prn & 0x5555U) << 1);
    prn = ((prn & 0xCCCCU) >> 2) | ((prn & 0x3333U) << 2);
    prn = ((prn & 0xF0F0U) >> 4) | ((prn & 0x0F0FU) << 4);
    /* Multiply, add and modulo.*/
    prn = ((17U * prn) + id) & 0xFFFFU;
  }

  return prn ^ id;
}

/**
 * @brief   Selects the data channel of the next event.
 *
 * @param[in] conn      connection
 * @param[in,out] link  link, its last unmapped channel is updated
 * @return              The channel, 0 to 36.
 *
 * @notapi
 */
static uint8_t ll_next_channel(const ble_ll_connection_t *conn,
                               ble_ll_link_t *link) {
  uint32_t channel, index;

  if (conn->csa2) {
    uint32_t prn = ll_event_random(link->access, (uint16_t)link->events);

    channel = prn % BLE_LL_CHANNELS;
    index   = (conn->used * prn) >> 16;
  }
  else {
    channel = ((uint32_t)link->channel + link->hop) % BLE_LL_CHANNELS;
    index   = channel % conn->used;
    link->channel = (uint8_t)channel;
  }

  if (!ll_channel_used(conn->map, channel)) {
    channel = conn->remap[index];
  }

  return (uint8_t)channel;
}

/**
 * @brief   Computes the largest drift of the clocks until the next event.
 *
 * @param[in] link      link
 * @return              The drift in microseconds.
 *
 * @notapi
 */
static uint32_t ll_drift(const ble_ll_link_t *link) {

  return (link->anchor - link->last_rx) / (1000000U / link->drift_ppm);
}

/**
 * @brief   Computes the largest time from the start of a receive window to the
 *          anchor point.
 * @details Beyond it the windows of two events would overlap.
 *
 * @param[in] interval  connection interval in units of 1.25 ms
 * @return              The time in microseconds.
 *
 * @notapi
 */
static uint32_t ll_lead_limit(uint16_t interval) {

  return (interval * (UNIT_US / 2U)) - T_IFS_US;
}

/**
 * @brief   Checks if an instant has passed.
 *
 * @param[in] event     current event counter
 * @param[in] instant   event counter of the instant
 * @return              The result of the check.
 * @retval true         if the instant is in the past.
 * @retval false        if the instant is now or in the future.
 *
 * @notapi
 */
static bool ll_instant_passed(uint16_t event, uint16_t instant) {

  return (uint16_t)(instant - event) >= INSTANT_PASSED;
}

/**
 * @brief   Queues a control response.
 *
 * @param[in,out] conn  connection
 * @param[in] data      opcode and parameters
 * @param[in] size      size of the opcode and of the parameters
 * @return              The operation status.
 * @retval 0            if the response has been queued.
 * @retval -1           if the queue is full.
 *
 * @notapi
 */
static int ll_respond(ble_ll_connection_t *conn, const uint8_t *data,
                      size_t size) {
  uint8_t *frame;

  if (conn->queued >= BLE_LL_CONTROL_QUEUE_SIZE) {
    return -1;
  }

  frame = conn->control[conn->queued];
  frame[0] = DATA_PDU_LLID_CONTROL;
  frame[1] = (uint8_t)size;
  memcpy(&frame[BLE_LL_HEADER_SIZE], data, size);
  conn->queued++;

  return 0;
}

/*===========================================================================*/
/* Module exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Accepts a connection request.
 * @details The request is refused if it is not a CONNECT_IND for the local
 *          address, or if a parameter is outside of the range that the
 *          specification allows. The caller decides which central may connect,
 *          the address of the central is not checked.
 * @note    The local address must be a random address, and the advertising
 *          packet must have had the ChSel bit set. Otherwise both sides could
 *          use different channel selection algorithms.
 *
 * @param[out] conn     parameters of the connection, not changed if the
 *                      request is refused
 * @param[out] link     state of the link, not changed if the request is
 *                      refused
 * @param[in] frame     header and payload of a packet with a correct CRC
 * @param[in] size      size of the header and of the payload
 * @param[in] local     local address, in the order of the packet
 * @param[in] start     time of the start of the packet
 * @return              The result of the request.
 * @retval true         if the connection has begun.
 * @retval false        if the request is refused.
 *
 * @xclass
 */
bool bleLlConnect(ble_ll_connection_t *conn, ble_ll_link_t *link,
                  const uint8_t *frame, size_t size,
                  const uint8_t local[BLE_LL_ADDRESS_SIZE],
                  uint32_t start) {
  ble_ll_timing_t timing;
  uint32_t access, end;
  unsigned hop;

  if ((frame == NULL) || (local == NULL) || (size != CONNECT_IND_SIZE) ||
      ((frame[0] & (ADV_PDU_TYPE_MASK | ADV_PDU_RXADD)) !=
       (ADV_PDU_CONNECT_IND | ADV_PDU_RXADD)) ||
      (frame[1] != (CONNECT_IND_SIZE - BLE_LL_HEADER_SIZE)) ||
      (memcmp(&frame[CONNECT_IND_ADVA], local, BLE_LL_ADDRESS_SIZE) != 0)) {
    return false;
  }

  access = bleGet16(&frame[CONNECT_IND_AA]) |
           ((uint32_t)bleGet16(&frame[CONNECT_IND_AA + 2U]) << 16);
  hop    = frame[CONNECT_IND_HOP_SCA] & HOP_MASK;
  if (!ll_access_valid(access) || (hop < HOP_MIN) || (hop > HOP_MAX) ||
      !ll_map_valid(&frame[CONNECT_IND_CHM]) ||
      !ll_get_timing(&timing, &frame[CONNECT_IND_TIMING])) {
    return false;
  }

  end = start + AIR_TIME_US(CONNECT_IND_SIZE - BLE_LL_HEADER_SIZE);

  memset(conn, 0, sizeof *conn);
  memset(link, 0, sizeof *link);
  conn->timing      = timing;
  conn->csa2        = (frame[0] & ADV_PDU_CHSEL) != 0U;
  ll_set_map(conn, &frame[CONNECT_IND_CHM]);
  link->access      = access;
  link->crc         = bleGet16(&frame[CONNECT_IND_CRCINIT]) |
                      ((uint32_t)frame[CONNECT_IND_CRCINIT + 2U] << 16);
  link->drift_ppm   = (uint16_t)(ll_sca_ppm[frame[CONNECT_IND_HOP_SCA] >> 5] +
                                 LOCAL_PPM);
  link->hop         = (uint8_t)hop;
  link->last_rx     = end;
  link->supervision = end;
  /* The transmit window begins one unit after the request, plus its offset.*/
  link->anchor      = end + ((1U + timing.offset) * UNIT_US);
  link->window_us   = timing.size * UNIT_US;

  return true;
}

/**
 * @brief   Checks if the connection is lost.
 * @details It is lost if no packet arrived in its first six events. Later it is
 *          lost if no packet arrived within the supervision timeout, or if the
 *          clocks can have drifted apart by nearly half of the interval. A
 *          packet of the next event could then be taken for the one of this
 *          event.
 * @note    It has to be called before each connection event.
 *
 * @param[in] conn      parameters of the connection
 * @param[in] link      state of the link
 * @param[in] now       current time
 * @return              The state of the connection.
 * @retval true         if the connection is lost.
 * @retval false        if the connection continues.
 *
 * @xclass
 */
bool bleLlExpired(const ble_ll_connection_t *conn, const ble_ll_link_t *link,
                  uint32_t now) {
  uint16_t interval = conn->timing.interval;

  if (!link->pending) {
    return link->events >= ESTABLISHMENT_EVENTS;
  }
  /* An update is applied later, by bleLlNext(). In the event of its instant a
     shorter interval is already the limit.*/
  if (conn->new_time && (conn->time_instant == (uint16_t)link->events) &&
      (conn->update.interval < interval)) {
    interval = conn->update.interval;
  }
  if ((ll_drift(link) + JITTER_US) >= ll_lead_limit(interval)) {
    return true;
  }

  /* The difference is signed because the supervision time can begin in the
     future. It does after a connection update if the event of its instant has
     been given up early. With a check in each event the difference is up to 36
     seconds, half a turn of the clock is more than 35 minutes.*/
  return (int32_t)(now - link->supervision) >=
         (int32_t)(conn->timing.timeout * TIMEOUT_UNIT_US);
}

/**
 * @brief   Begins the next connection event.
 * @details Parameters whose instant is this event take effect first.
 * @note    It has to be called once for each event, bleLlTrack() ends the
 *          event. An event that does not take place needs both calls too.
 *
 * @param[in,out] conn  parameters of the connection
 * @param[in,out] link  state of the link
 * @return              The channel and the receive window of the event.
 *
 * @xclass
 */
ble_ll_window_t bleLlNext(ble_ll_connection_t *conn, ble_ll_link_t *link) {
  uint16_t event = (uint16_t)link->events;
  ble_ll_window_t window;
  uint32_t lead, limit;

  if (conn->new_map && (conn->map_instant == event)) {
    ll_set_map(conn, conn->next_map);
    conn->new_map = false;
  }
  if (conn->new_time && (conn->time_instant == event)) {
    conn->timing      = conn->update;
    conn->new_time    = false;
    /* The supervision begins again with the transmit window.*/
    link->anchor     += conn->timing.offset * UNIT_US;
    link->supervision = link->anchor;
    link->window_us   = conn->timing.size * UNIT_US;
  }
  else if (conn->new_time &&
           (conn->time_instant == (uint16_t)(event - 1U))) {
    /* The update arrived in the event of its instant. Its packet is the new
       anchor point and there is no transmit window, only the interval to this
       event has to be corrected.*/
    link->anchor     -= conn->timing.interval * UNIT_US;
    link->anchor     += conn->update.interval * UNIT_US;
    conn->timing      = conn->update;
    conn->new_time    = false;
  }

  window.channel = ll_next_channel(conn, link);

  /* With a lead beyond half of the interval less T_IFS the windows of two
     events would overlap, each would lose its beginning to the one before.*/
  lead  = WINDOW_LEAD_US + ll_drift(link);
  limit = ll_lead_limit(conn->timing.interval);
  if (lead > limit) {
    lead = limit;
  }
  window.start     = link->anchor - lead;
  window.window_us = link->window_us + (2U * lead);

  /* Together with a long transmit window it can still reach into the next one.
     Every second window ends before that, so that the others are complete and
     a packet at any place of the transmit window is received.*/
  if (((event & 1U) != 0U) && (window.window_us > (2U * limit))) {
    window.window_us = 2U * limit;
  }

  return window;
}

/**
 * @brief   Processes a control packet of the central.
 * @details The parameters of LL_CONNECTION_UPDATE_IND and LL_CHANNEL_MAP_IND
 *          are kept until their instant, requests are answered through the
 *          queue of bleLlTakeControl(). A packet that is not supported or that
 *          has parameters that are not valid is answered with LL_UNKNOWN_RSP,
 *          a request for encryption is rejected.
 * @note    It must be called once for each fresh packet and before the next
 *          event begins, or an instant can be missed.
 *
 * @param[in,out] conn  parameters of the connection
 * @param[in] event     counter of the event in which the packet was received
 * @param[in] data      opcode and parameters
 * @param[in] size      size of the opcode and of the parameters
 * @return              The operation status.
 * @retval 0            if the connection continues.
 * @retval -1           if the connection must be closed. The central has
 *                      terminated it, it has sent an update whose instant has
 *                      passed or a second one of the same kind before the
 *                      instant of the first, or the queue of the responses is
 *                      full.
 *
 * @xclass
 */
int bleLlControl(ble_ll_connection_t *conn, uint16_t event,
                 const uint8_t *data, size_t size) {
  uint8_t response[LL_UNKNOWN_RSP_SIZE];
  uint16_t instant;

  if (data == NULL) {
    return -1;
  }
  if (size == 0U) {
    /* Without an opcode there is nothing that an answer could name.*/
    return 0;
  }

  switch (data[0]) {
  case LL_CONNECTION_UPDATE_IND:
    if (size != LL_CONNECTION_UPDATE_IND_SIZE) {
      break;
    }
    instant = bleGet16(&data[LL_CONNECTION_UPDATE_IND_INSTANT]);
    if (conn->new_time || ll_instant_passed(event, instant)) {
      return -1;
    }
    if (!ll_get_timing(&conn->update, &data[1])) {
      break;
    }
    conn->time_instant = instant;
    conn->new_time     = true;
    return 0;

  case LL_CHANNEL_MAP_IND:
    if (size != LL_CHANNEL_MAP_IND_SIZE) {
      break;
    }
    instant = bleGet16(&data[LL_CHANNEL_MAP_IND_INSTANT]);
    if (conn->new_map || ll_instant_passed(event, instant)) {
      return -1;
    }
    if (!ll_map_valid(&data[1])) {
      break;
    }
    if (instant == event) {
      ll_set_map(conn, &data[1]);
      return 0;
    }
    memcpy(conn->next_map, &data[1], sizeof conn->next_map);
    conn->map_instant = instant;
    conn->new_map     = true;
    return 0;

  case LL_TERMINATE_IND:
    return -1;

  case LL_ENC_REQ:
    return ll_respond(conn, ll_reject_ind, LL_REJECT_IND_SIZE);

  case LL_FEATURE_REQ:
    return ll_respond(conn, ll_feature_rsp, LL_FEATURE_RSP_SIZE);

  case LL_VERSION_IND:
    if (conn->version) {
      return 0;
    }
    conn->version = true;
    return ll_respond(conn, ll_version_ind, LL_VERSION_IND_SIZE);

  case LL_UNKNOWN_RSP:
  case LL_FEATURE_RSP:
  case LL_REJECT_IND:
  case LL_REJECT_EXT_IND:
  case LL_PING_RSP:
    /* The peripheral has not sent a request, there is nothing to do. An answer
       to LL_UNKNOWN_RSP could start an endless exchange.*/
    return 0;

  default:
    break;
  }

  response[0] = LL_UNKNOWN_RSP;
  response[1] = data[0];

  return ll_respond(conn, response, LL_UNKNOWN_RSP_SIZE);
}

/**
 * @brief   Moves the oldest control response to a transmit slot.
 *
 * @param[in,out] conn  parameters of the connection
 * @param[in,out] slot  slot returned by bleLlCandidate()
 * @return              The operation status.
 * @retval true         if the slot has been filled with a control response.
 * @retval false        if no response waits or if the slot is not free.
 *
 * @xclass
 */
bool bleLlTakeControl(ble_ll_connection_t *conn, ble_ll_slot_t *slot) {

  if (slot->prepared || (conn->queued == 0U)) {
    return false;
  }

  memcpy(slot->frame, conn->control[0], sizeof conn->control[0]);
  slot->prepared = true;
  conn->queued--;
  memmove(conn->control[0], conn->control[1],
          conn->queued * sizeof conn->control[0]);

  return true;
}

/**
 * @brief   Returns the transmit slot for new data.
 * @details The slot is free if its @p prepared flag is @p false. It must be
 *          filled before the event, an empty packet has the length zero.
 *
 * @param[in] link      state of the link
 * @return              The index of the slot, 0 or 1.
 *
 * @xclass
 */
unsigned bleLlCandidate(const ble_ll_link_t *link) {

  /* The slot sent last has to be sent again until it is acknowledged, new data
     goes to the other one. Before the first answer nothing has been sent.*/
  return link->pending ? link->current ^ 1U : link->current;
}

/**
 * @brief   Computes the headers of the possible answers to the next packet.
 * @details There are 150 microseconds between the packet and its answer. With
 *          this table the receiver only has to select an entry with bits 2 and
 *          3 of the received header, that is NESN and SN. The frame to send is
 *          the one of slot NESN.
 * @note    If the link is busy the headers acknowledge no new packet.
 *
 * @param[in] link      state of the link with both slots filled, before the
 *                      first answer only the first one
 * @param[out] headers  first octet of the header for each combination
 *
 * @xclass
 */
void bleLlHeaders(const ble_ll_link_t *link, uint8_t headers[4]) {
  unsigned i;

  for (i = 0U; i < 4U; i++) {
    unsigned nesn = i & 1U, sn = i >> 1;
    const ble_ll_slot_t *slot = &link->slot[nesn];
    unsigned header = slot->frame[0] & ~(DATA_PDU_NESN | DATA_PDU_SN);

    if (slot->frame[1] == 0U) {
      header = DATA_PDU_LLID_CONTINUATION;
    }
    /* NESN of the central is the sequence number that it wants to receive, and
       the packet is acknowledged by asking for the other one. A busy link asks
       for the one that it still expects, only a repeated packet is
       acknowledged then.*/
    if (nesn != 0U) {
      header |= DATA_PDU_SN;
    }
    if ((link->busy ? link->expected : (sn ^ 1U)) != 0U) {
      header |= DATA_PDU_NESN;
    }
    headers[i] = (uint8_t)header;
  }
}

/**
 * @brief   Ends a connection event.
 * @details The sequence numbers and the anchor point of the next event are
 *          updated.
 * @note    It has to be called once for each event. After the result -1 the
 *          event has not ended, a second call with @p NULL ends it. If such a
 *          packet has been answered the connection must be closed.
 *
 * @param[in,out] link  state of the link, not changed if the packet is not
 *                      valid
 * @param[in] frame     header and payload of the packet that was answered, or
 *                      @p NULL if the event had no packet, one with a wrong CRC
 *                      or one that was not answered in time
 * @param[in] start     time of the start of the packet, not used without a
 *                      packet
 * @param[in] interval_us interval of the timing parameters in use, in
 *                      microseconds
 * @return              The kind of the packet.
 * @retval 1            if the packet is fresh, also if it is empty.
 * @retval 0            if there is no packet, if the central has sent it again,
 *                      or if it is new but the link is busy.
 * @retval -1           if the packet is not valid: it is longer than
 *                      @p BLE_LL_PAYLOAD_SIZE, or the slot that it selects is
 *                      empty.
 *
 * @xclass
 */
int bleLlTrack(ble_ll_link_t *link, const uint8_t *frame, uint32_t start,
               uint32_t interval_us) {
  uint32_t end;
  unsigned nesn, sn;

  if (frame == NULL) {
    link->events++;
    link->anchor += interval_us;
    return 0;
  }

  nesn = (frame[0] & DATA_PDU_NESN) != 0U ? 1U : 0U;
  sn   = (frame[0] & DATA_PDU_SN) != 0U ? 1U : 0U;
  if ((frame[1] > BLE_LL_PAYLOAD_SIZE) || !link->slot[nesn].prepared) {
    return -1;
  }

  end = start + AIR_TIME_US(frame[1]);

  link->events++;
  link->last_rx     = end;
  link->supervision = end;
  link->window_us   = 0U;
  /* The start of the packet is the anchor point.*/
  link->anchor      = start + interval_us;

  /* Asking for the other slot acknowledges the one that was sent last.*/
  if (link->pending && (nesn != link->current)) {
    link->slot[link->current].prepared = false;
  }
  link->current = (uint8_t)nesn;
  link->pending = true;

  /* A new packet that is not acknowledged comes again.*/
  if (link->busy || (sn != link->expected)) {
    return 0;
  }
  link->expected ^= 1U;

  return 1;
}

/** @} */
