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
 * @file    test_control.c
 * @brief   Control packets of the central and the queue of the responses.
 */

#include <string.h>

#include "support.h"

typedef struct {
  const char                *name;
  uint8_t                   size;
  uint8_t                   data[12];
  int                       result;
  uint8_t                   response_size;
  uint8_t                   response[9];
} control_row_t;

/* Control packets, the first octet is the opcode. A row without a response has
   the response size zero. The updates have the instant 100.*/
static const control_row_t rows[] = {
  {"LL_CONNECTION_UPDATE_IND", 12U,
   {0x00U, 2U, 0U, 0U, 24U, 0U, 0U, 0U, 100U, 0U, 100U, 0U}, 0,
   0U, {0U}},
  {"LL_CONNECTION_UPDATE_IND, short", 11U,
   {0x00U, 2U, 0U, 0U, 24U, 0U, 0U, 0U, 100U, 0U, 100U, 0U}, 0,
   2U, {0x07U, 0x00U}},
  {"LL_CONNECTION_UPDATE_IND, long", 13U,
   {0x00U, 2U, 0U, 0U, 24U, 0U, 0U, 0U, 100U, 0U, 100U, 0U}, 0,
   2U, {0x07U, 0x00U}},
  {"LL_CHANNEL_MAP_IND", 8U,
   {0x01U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U, 100U, 0U}, 0,
   0U, {0U}},
  {"LL_CHANNEL_MAP_IND, short", 7U,
   {0x01U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U, 100U, 0U}, 0,
   2U, {0x07U, 0x01U}},
  {"LL_CHANNEL_MAP_IND, long", 9U,
   {0x01U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U, 100U, 0U}, 0,
   2U, {0x07U, 0x01U}},
  {"LL_TERMINATE_IND", 2U, {0x02U, 0x13U}, -1, 0U, {0U}},
  {"LL_TERMINATE_IND, long", 3U, {0x02U, 0x13U}, -1, 0U, {0U}},
  {"LL_ENC_REQ", 23U, {0x03U}, 0, 2U, {0x0DU, 0x1AU}},
  {"LL_UNKNOWN_RSP", 2U, {0x07U, 0x08U}, 0, 0U, {0U}},
  {"LL_FEATURE_REQ", 9U,
   {0x08U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU}, 0,
   9U, {0x09U, 0x00U, 0x40U, 0U, 0U, 0U, 0U, 0U, 0U}},
  {"LL_FEATURE_REQ, short", 8U, {0x08U}, 0, 9U, {0x09U, 0x00U, 0x40U}},
  {"LL_FEATURE_REQ, long", 10U, {0x08U}, 0, 9U, {0x09U, 0x00U, 0x40U}},
  {"LL_FEATURE_RSP", 9U, {0x09U}, 0, 0U, {0U}},
  {"LL_VERSION_IND", 6U, {0x0CU, 0x0DU, 0x0FU, 0U, 1U, 2U}, 0,
   6U, {0x0CU, 0x09U, 0xFFU, 0xFFU, 0x01U, 0x00U}},
  {"LL_VERSION_IND, short", 5U, {0x0CU}, 0,
   6U, {0x0CU, 0x09U, 0xFFU, 0xFFU, 0x01U, 0x00U}},
  {"LL_REJECT_IND", 2U, {0x0DU, 0x06U}, 0, 0U, {0U}},
  {"LL_REJECT_EXT_IND", 3U, {0x11U, 0x0FU, 0x1AU}, 0, 0U, {0U}},
  {"LL_PING_RSP", 1U, {0x13U}, 0, 0U, {0U}},
  {"LL_PING_RSP, long", 27U, {0x13U}, 0, 0U, {0U}},
  {"no opcode", 0U, {0x02U}, 0, 0U, {0U}}
};

/**
 * @brief   Begins a connection.
 *
 * @param[out] conn     parameters of the connection
 * @param[out] link     state of the link
 */
static void begin(ble_ll_connection_t *conn, ble_ll_link_t *link) {
  uint8_t frame[REQUEST_SIZE];

  make_request(frame);
  begin_connection(conn, link, frame, 0U);
}

/**
 * @brief   Takes the oldest response out of the queue and compares it.
 *
 * @param[in,out] conn  parameters of the connection
 * @param[in] data      expected opcode and parameters
 * @param[in] size      expected size
 * @return              True if the response is the expected one.
 */
static bool response_is(ble_ll_connection_t *conn, const uint8_t *data,
                        uint8_t size) {
  ble_ll_slot_t slot = {false, {0U}};

  return bleLlTakeControl(conn, &slot) && slot.prepared &&
         (slot.frame[0] == 0x03U) && (slot.frame[1] == size) &&
         (memcmp(&slot.frame[2], data, size) == 0);
}

/**
 * @brief   Checks that there is no response.
 *
 * @param[in,out] conn  parameters of the connection
 * @return              True if the queue is empty.
 */
static bool queue_is_empty(ble_ll_connection_t *conn) {
  ble_ll_slot_t slot = {false, {0U}};

  return !bleLlTakeControl(conn, &slot) && !slot.prepared &&
         (conn->queued == 0U);
}

/**
 * @brief   Checks each opcode in a new connection.
 */
static void check_rows(void) {
  bool known[256] = {false};
  uint8_t data[27];
  uint8_t unknown[2] = {0x07U, 0U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  unsigned i;

  for (i = 0U; i < ELEMENTS(rows); i++) {
    test_name(rows[i].name);
    known[rows[i].data[0]] = true;
    begin(&conn, &link);
    memset(data, 0, sizeof data);
    memcpy(data, rows[i].data, sizeof rows[i].data);
    CHECK(bleLlControl(&conn, 10U, data, rows[i].size) == rows[i].result);
    if (rows[i].response_size > 0U) {
      CHECK(response_is(&conn, rows[i].response, rows[i].response_size));
    }
    CHECK(queue_is_empty(&conn));
    CHECK((conn.new_time || conn.new_map) ==
          ((rows[i].data[0] <= 0x01U) && (rows[i].response_size == 0U)));
  }

  test_name("other opcodes");
  begin(&conn, &link);
  for (i = 0U; i < 256U; i++) {
    if (!known[i]) {
      memset(data, 0, sizeof data);
      data[0]    = (uint8_t)i;
      unknown[1] = (uint8_t)i;
      CHECK(bleLlControl(&conn, 10U, data, 1U) == 0);
      CHECK(response_is(&conn, unknown, 2U));
      CHECK(bleLlControl(&conn, 10U, data, sizeof data) == 0);
      CHECK(response_is(&conn, unknown, 2U));
      CHECK(queue_is_empty(&conn));
    }
  }

  test_name("no packet");
  CHECK(bleLlControl(&conn, 10U, NULL, 1U) == -1);
}

/**
 * @brief   Checks that the version is sent once.
 */
static void check_version(void) {
  static const uint8_t request[7] = {0x0CU, 0x0DU, 0x0FU, 0U, 1U, 2U, 0U};
  static const uint8_t response[6] = {
    0x0CU, 0x09U, 0xFFU, 0xFFU, 0x01U, 0x00U
  };
  ble_ll_connection_t conn;
  ble_ll_link_t link;

  test_name("version, once in a connection");
  begin(&conn, &link);
  /* The size does not matter, the content is not used.*/
  CHECK(bleLlControl(&conn, 0U, request, 7U) == 0);
  CHECK(response_is(&conn, response, 6U));
  CHECK(queue_is_empty(&conn));
  CHECK(bleLlControl(&conn, 1U, request, 6U) == 0);
  CHECK(queue_is_empty(&conn));
}

/**
 * @brief   Checks the order and the limit of the responses.
 */
static void check_queue(void) {
  static const uint8_t requests[3][1] = {{0x12U}, {0x14U}, {0x16U}};
  static const uint8_t responses[3][2] = {
    {0x07U, 0x12U}, {0x07U, 0x14U}, {0x07U, 0x16U}
  };
  ble_ll_slot_t slot = {true, {0xAAU, 0xBBU, 0xCCU}};
  ble_ll_connection_t conn;
  ble_ll_link_t link;

  test_name("control queue");
  begin(&conn, &link);
  CHECK(bleLlControl(&conn, 0U, requests[0], 1U) == 0);
  CHECK(bleLlControl(&conn, 0U, requests[1], 1U) == 0);
  CHECK(conn.queued == 2U);
  CHECK(bleLlControl(&conn, 0U, requests[2], 1U) == -1);
  CHECK(conn.queued == 2U);
  /* A slot that is still in use is not touched.*/
  CHECK(!bleLlTakeControl(&conn, &slot));
  CHECK((slot.frame[0] == 0xAAU) && (slot.frame[1] == 0xBBU) &&
        (slot.frame[2] == 0xCCU));
  slot.prepared = false;
  CHECK(bleLlTakeControl(&conn, &slot) && (slot.frame[0] == 0x03U));
  CHECK(bleLlControl(&conn, 0U, requests[0], 1U) == 0);
  CHECK(response_is(&conn, responses[1], 2U));
  CHECK(bleLlControl(&conn, 0U, requests[1], 1U) == 0);
  /* The responses leave in the order of the requests, a free place is used
     again.*/
  CHECK(response_is(&conn, responses[0], 2U));
  CHECK(bleLlControl(&conn, 0U, requests[2], 1U) == 0);
  CHECK(response_is(&conn, responses[1], 2U));
  CHECK(response_is(&conn, responses[2], 2U));
  CHECK(queue_is_empty(&conn));
}

/**
 * @brief   Checks the parameters of the updates.
 * @details They have the same limits as in a connection request. An update that
 *          is not valid changes nothing, its opcode is sent back.
 */
static void check_updates(void) {
  static const uint8_t no_timing[2] = {0x07U, 0x00U};
  static const uint8_t no_map[2] = {0x07U, 0x01U};
  uint8_t timing[12] = {0x00U}, map[8] = {0x01U};
  ble_ll_connection_t conn, before;
  ble_ll_link_t link;
  unsigned i;

  timing[10] = 7U;
  map[6]     = 7U;
  for (i = 0U; i < timing_rows_number; i++) {
    test_name(timing_rows[i].name);
    begin(&conn, &link);
    memcpy(&before, &conn, sizeof conn);
    put_timing(&timing[1], &timing_rows[i]);
    CHECK(bleLlControl(&conn, 1U, timing, sizeof timing) == 0);
    if (timing_rows[i].valid) {
      CHECK(conn.new_time && (conn.time_instant == 7U));
      CHECK((conn.update.size == timing_rows[i].size) &&
            (conn.update.offset == timing_rows[i].offset) &&
            (conn.update.interval == timing_rows[i].interval) &&
            (conn.update.latency == timing_rows[i].latency) &&
            (conn.update.timeout == timing_rows[i].timeout));
      CHECK(queue_is_empty(&conn));
    }
    else {
      CHECK(response_is(&conn, no_timing, sizeof no_timing));
      memcpy(before.control, conn.control, sizeof conn.control);
      CHECK(memcmp(&before, &conn, sizeof conn) == 0);
    }
  }
  for (i = 0U; i < map_rows_number; i++) {
    test_name(map_rows[i].name);
    begin(&conn, &link);
    memcpy(&before, &conn, sizeof conn);
    memcpy(&map[1], map_rows[i].map, BLE_LL_CHANNEL_MAP_SIZE);
    CHECK(bleLlControl(&conn, 1U, map, sizeof map) == 0);
    if (map_rows[i].valid) {
      CHECK(conn.new_map && (conn.map_instant == 7U));
      CHECK(queue_is_empty(&conn));
    }
    else {
      CHECK(response_is(&conn, no_map, sizeof no_map));
      memcpy(before.control, conn.control, sizeof conn.control);
      CHECK(memcmp(&before, &conn, sizeof conn) == 0);
    }
  }

  test_name("not valid and in the past");
  begin(&conn, &link);
  memset(&timing[1], 0, 9U);
  memset(&map[1], 0, BLE_LL_CHANNEL_MAP_SIZE);
  CHECK(bleLlControl(&conn, 8U, timing, sizeof timing) == -1);
  CHECK(bleLlControl(&conn, 8U, map, sizeof map) == -1);

  test_name("two updates at the same instant");
  begin(&conn, &link);
  put_timing(&timing[1], &timing_rows[0]);
  timing[4] = 40U;
  memcpy(&map[1], map_rows[2].map, BLE_LL_CHANNEL_MAP_SIZE);
  CHECK(bleLlControl(&conn, 1U, timing, sizeof timing) == 0);
  CHECK(bleLlControl(&conn, 1U, map, sizeof map) == 0);
  /* A second one of the same kind has to wait for the instant.*/
  timing[10] = 8U;
  map[6]     = 8U;
  CHECK(bleLlControl(&conn, 2U, timing, sizeof timing) == -1);
  CHECK(bleLlControl(&conn, 2U, map, sizeof map) == -1);
  link.events = 7U;
  (void)bleLlNext(&conn, &link);
  CHECK((conn.timing.interval == 40U) && (conn.used == 2U));
  /* Now in the other order.*/
  CHECK(bleLlControl(&conn, 7U, map, sizeof map) == 0);
  CHECK(bleLlControl(&conn, 7U, timing, sizeof timing) == 0);
  CHECK(conn.new_map && conn.new_time);
}

/**
 * @brief   Control packets.
 */
void test_control(void) {

  check_rows();
  check_version();
  check_queue();
  check_updates();
}
