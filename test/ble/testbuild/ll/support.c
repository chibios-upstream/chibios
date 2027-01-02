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
 * @file    support.c
 * @brief   Helpers shared by the tests of the link layer core.
 * @details The channel selection algorithms are written here a second time,
 *          bit by bit from the text of the specification, to have something
 *          to compare with.
 */

#include <string.h>

#include "support.h"

/* Address of the peripheral in the requests of make_request().*/
const uint8_t local_address[BLE_LL_ADDRESS_SIZE] = {
  0x31U, 0x42U, 0x53U, 0x64U, 0x75U, 0xC6U
};

const timing_row_t timing_rows[] = {
  /* Name                            valid size offs  intv  lat tmout.*/
  {"usual parameters",               true,  2U,    6U,   24U,   0U,  100U},
  {"shortest interval",              true,  1U,    0U,    6U,   0U,   10U},
  {"interval too short",             false, 1U,    0U,    5U,   0U,   10U},
  {"longest interval",               true,  8U, 3200U, 3200U,   0U, 3200U},
  {"interval too long",              false, 8U,    0U, 3201U,   0U, 3200U},
  {"no window",                      false, 0U,    6U,   24U,   0U,  100U},
  {"longest window",                 true,  8U,    0U,    9U,   0U,  100U},
  {"window too long",                false, 9U,    0U,   24U,   0U,  100U},
  {"window shorter than interval",   true,  5U,    0U,    6U,   0U,  100U},
  {"window like interval",           false, 6U,    0U,    6U,   0U,  100U},
  {"window longer than interval",    false, 7U,    0U,    6U,   0U,  100U},
  {"offset like interval",           true,  2U,   24U,   24U,   0U,  100U},
  {"offset longer than interval",    false, 2U,   25U,   24U,   0U,  100U},
  {"offset far too long",            false, 2U,  256U,   24U,   0U,  100U},
  {"highest latency",                true,  1U,    0U,    6U, 499U, 3200U},
  {"latency too high",               false, 1U,    0U,    6U, 500U, 3200U},
  {"timeout too short",              false, 1U,    0U,    6U,   0U,    9U},
  {"longest timeout",                true,  1U,    0U,    6U,   0U, 3200U},
  {"timeout too long",               false, 1U,    0U,    6U,   0U, 3201U},
  {"timeout longer than 2 events",   true,  2U,    0U,   39U,   0U,   10U},
  {"timeout of 2 events",            false, 2U,    0U,   40U,   0U,   10U},
  {"timeout longer with latency",    true,  2U,    0U,   13U,   2U,   10U},
  {"timeout of 2 events, latency 1", false, 2U,    0U,   20U,   1U,   10U},
  {"timeout too short with latency", false, 2U,    0U,   14U,   2U,   10U},
  {"timeout of 2 slow events",       false, 2U,    0U,    8U,   4U,   10U},
  {"timeout far too short",          false, 8U,    0U, 3200U,  10U, 3200U}
};

const unsigned timing_rows_number = ELEMENTS(timing_rows);

const map_row_t map_rows[] = {
  {"all channels",             true,  {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0x1FU}},
  {"first and last channel",   true,  {0x01U, 0x00U, 0x00U, 0x00U, 0x10U}},
  {"two channels",             true,  {0x00U, 0x18U, 0x00U, 0x00U, 0x00U}},
  {"reserved bits set",        true,  {0x03U, 0x00U, 0x00U, 0x00U, 0xE0U}},
  {"one channel",              false, {0x00U, 0x00U, 0x04U, 0x00U, 0x00U}},
  {"one and reserved bits",    false, {0x00U, 0x00U, 0x00U, 0x00U, 0xF0U}},
  {"no channel",               false, {0x00U, 0x00U, 0x00U, 0x00U, 0x00U}}
};

const unsigned map_rows_number = ELEMENTS(map_rows);

/**
 * @brief   Writes a 16-bit value, least significant octet first.
 *
 * @param[out] p        first octet
 * @param[in] value     value
 */
static void put16(uint8_t *p, unsigned value) {

  p[0] = (uint8_t)(value & 0xFFU);
  p[1] = (uint8_t)(value >> 8);
}

/**
 * @brief   Writes timing parameters in the order of the packets.
 *
 * @param[out] fields   first field
 * @param[in] row       timing parameters
 */
void put_timing(uint8_t *fields, const timing_row_t *row) {

  fields[0] = row->size;
  put16(&fields[1], row->offset);
  put16(&fields[3], row->interval);
  put16(&fields[5], row->latency);
  put16(&fields[7], row->timeout);
}

/**
 * @brief   Writes a valid connection request.
 * @details Access address 0x5A3C964B, CRC 0x563412, the first row of both
 *          tables, hop increment 7 and channel selection algorithm #1.
 *
 * @param[out] frame    header and payload
 */
void make_request(uint8_t frame[REQUEST_SIZE]) {
  static const uint8_t begin[] = {
    /* Type CONNECT_IND, both addresses are random, length 34.*/
    0xC5U, 34U,
    /* Address of the central, then the one of the peripheral.*/
    0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0xC0U,
    0x31U, 0x42U, 0x53U, 0x64U, 0x75U, 0xC6U,
    /* Access address and initial value of the CRC.*/
    0x4BU, 0x96U, 0x3CU, 0x5AU, 0x12U, 0x34U, 0x56U
  };

  memcpy(frame, begin, sizeof begin);
  put_timing(&frame[21], &timing_rows[0]);
  memcpy(&frame[30], map_rows[0].map, BLE_LL_CHANNEL_MAP_SIZE);
  /* Hop increment 7, the upper three bits are the clock accuracy, 500 ppm.*/
  frame[35] = 0x07U;
}

/**
 * @brief   Begins a connection with a request that must be valid.
 *
 * @param[out] conn     parameters of the connection
 * @param[out] link     state of the link
 * @param[in] frame     connection request
 * @param[in] start     start of the request
 */
void begin_connection(ble_ll_connection_t *conn, ble_ll_link_t *link,
                      const uint8_t frame[REQUEST_SIZE], uint32_t start) {

  memset(conn, 0x5A, sizeof *conn);
  memset(link, 0x5A, sizeof *link);
  CHECK(bleLlConnect(conn, link, frame, REQUEST_SIZE, local_address, start));
}

/**
 * @brief   Ends an event with a packet that was answered.
 *
 * @param[in] conn      parameters of the connection
 * @param[in,out] link  state of the link
 * @param[in] header    first octet of the header of the packet
 * @param[in] length    length of the packet
 * @param[in] start     start of the packet
 * @return              The result of bleLlTrack().
 */
int answer(const ble_ll_connection_t *conn, ble_ll_link_t *link,
           uint8_t header, uint8_t length, uint32_t start) {
  uint8_t frame[BLE_LL_HEADER_SIZE + BLE_LL_PAYLOAD_SIZE] = {0U};

  frame[0] = header;
  frame[1] = length;

  return bleLlTrack(link, frame, start, conn->timing.interval * 1250U);
}

/**
 * @brief   Ends an event without a packet.
 *
 * @param[in] conn      parameters of the connection
 * @param[in,out] link  state of the link
 */
void miss(const ble_ll_connection_t *conn, ble_ll_link_t *link) {

  CHECK(bleLlTrack(link, NULL, 0U, conn->timing.interval * 1250U) == 0);
}

/**
 * @brief   Checks if a channel map uses a channel.
 *
 * @param[in] map       channel map
 * @param[in] channel   channel, 0 to 36
 * @return              True if the channel is used.
 */
static bool is_used(const uint8_t *map, unsigned channel) {

  return ((map[channel / 8U] >> (channel % 8U)) & 1U) != 0U;
}

/**
 * @brief   Finds a used channel by its index.
 *
 * @param[in] map       channel map
 * @param[in] index     index, zero is the lowest used channel
 * @return              The channel, or 255 if there are not so many.
 */
static unsigned find_used(const uint8_t *map, unsigned index) {
  unsigned channel;

  for (channel = 0U; channel < 37U; channel++) {
    if (is_used(map, channel)) {
      if (index == 0U) {
        return channel;
      }
      index--;
    }
  }

  return 255U;
}

/**
 * @brief   Counts the used channels.
 *
 * @param[in] map       channel map
 * @return              The number of used channels.
 */
static unsigned count_used(const uint8_t *map) {
  unsigned channel, count = 0U;

  for (channel = 0U; channel < 37U; channel++) {
    count += is_used(map, channel) ? 1U : 0U;
  }

  return count;
}

/**
 * @brief   Channel selection algorithm #1.
 *
 * @param[in] map       channel map
 * @param[in] hop       hop increment
 * @param[in] number    number of the event, zero is the first one
 * @return              The channel.
 */
unsigned csa1_channel(const uint8_t *map, unsigned hop, unsigned number) {
  unsigned unmapped = ((number % 37U) + 1U) * hop % 37U;

  if (is_used(map, unmapped)) {
    return unmapped;
  }

  return find_used(map, unmapped % count_used(map));
}

/**
 * @brief   Channel selection algorithm #2.
 *
 * @param[in] map       channel map
 * @param[in] access    access address
 * @param[in] event     event counter
 * @return              The channel.
 */
unsigned csa2_channel(const uint8_t *map, uint32_t access, unsigned event) {
  unsigned identifier = (unsigned)((access >> 16) ^ (access & 0xFFFFU));
  unsigned value = event ^ identifier;
  unsigned round, bit, unmapped;

  for (round = 0U; round < 3U; round++) {
    unsigned permuted = 0U;

    /* Bit 0 changes its place with bit 7, bit 8 with bit 15 and so on.*/
    for (bit = 0U; bit < 16U; bit++) {
      permuted |= ((value >> bit) & 1U) << ((bit & 8U) + 7U - (bit & 7U));
    }
    value = (permuted * 17U + identifier) % 65536U;
  }
  value ^= identifier;
  unmapped = value % 37U;

  if (is_used(map, unmapped)) {
    return unmapped;
  }

  return find_used(map, (count_used(map) * value) / 65536U);
}
