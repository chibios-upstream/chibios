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
 * @file    test_connect.c
 * @brief   Connection requests, valid ones and ones with a single error.
 */

#include <string.h>

#include "support.h"

typedef struct {
  const char                *name;
  bool                      valid;
  unsigned                  offset;
  uint8_t                   value;
} octet_row_t;

/* One octet of a valid request is replaced.*/
static const octet_row_t octet_rows[] = {
  {"no change",                        true,   0U, 0xC5U},
  {"channel selection algorithm #2",   true,   0U, 0xE5U},
  {"public address of the central",    true,   0U, 0x85U},
  {"reserved bit of the header",       true,   0U, 0xD5U},
  {"public local address",             false,  0U, 0x45U},
  {"another packet type, bit 0",       false,  0U, 0xC4U},
  {"another packet type, bit 1",       false,  0U, 0xC7U},
  {"another packet type, bit 2",       false,  0U, 0xC1U},
  {"another packet type, bit 3",       false,  0U, 0xCDU},
  {"length 33",                        false,  1U, 33U},
  {"length 35",                        false,  1U, 35U},
  {"local address, octet 0",           false,  8U, 0x30U},
  {"local address, octet 1",           false,  9U, 0x40U},
  {"local address, octet 2",           false, 10U, 0x57U},
  {"local address, octet 3",           false, 11U, 0x6CU},
  {"local address, octet 4",           false, 12U, 0x65U},
  {"local address, octet 5",           false, 13U, 0x46U},
  {"hop increment 0",                  false, 35U, 0U},
  {"hop increment 4, accuracy 7",      false, 35U, 0xE4U},
  {"hop increment 5, accuracy 7",      true,  35U, 0xE5U},
  {"hop increment 16",                 true,  35U, 16U},
  {"hop increment 17",                 false, 35U, 17U},
  {"hop increment 31",                 false, 35U, 31U}
};

/**
 * @brief   Sends a request that must be refused.
 *
 * @param[in] frame     connection request or NULL
 * @param[in] size      size of the request
 * @param[in] local     local address or NULL
 * @return              True if it was refused and has changed nothing.
 */
static bool refused(const uint8_t *frame, size_t size, const uint8_t *local) {
  ble_ll_connection_t conn, conn_before;
  ble_ll_link_t link, link_before;

  memset(&conn, 0x5A, sizeof conn);
  memset(&link, 0x5A, sizeof link);
  memcpy(&conn_before, &conn, sizeof conn);
  memcpy(&link_before, &link, sizeof link);

  return !bleLlConnect(&conn, &link, frame, size, local, 0U) &&
         (memcmp(&conn_before, &conn, sizeof conn) == 0) &&
         (memcmp(&link_before, &link, sizeof link) == 0);
}

/**
 * @brief   Sends a request that must be accepted.
 *
 * @param[in] frame     connection request
 * @return              True if it was accepted.
 */
static bool accepted(const uint8_t *frame) {
  ble_ll_connection_t conn;
  ble_ll_link_t link;

  return bleLlConnect(&conn, &link, frame, REQUEST_SIZE, local_address, 0U);
}

/**
 * @brief   Sends a request and checks if it is accepted.
 *
 * @param[in] frame     connection request
 * @param[in] valid     true if the request is valid
 */
static void check_request(const uint8_t *frame, bool valid) {

  if (valid) {
    CHECK(accepted(frame));
  }
  else {
    CHECK(refused(frame, REQUEST_SIZE, local_address));
  }
}

/**
 * @brief   Checks the complete state after a valid request.
 */
static void check_result(void) {
  static const uint8_t zeros[sizeof (ble_ll_slot_t)];
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint8_t frame[REQUEST_SIZE];
  unsigned i;

  make_request(frame);
  test_name("result, algorithm #1");
  begin_connection(&conn, &link, frame, 0xFFFFF000U);
  CHECK(link.access == 0x5A3C964BU);
  CHECK(link.crc == 0x563412U);
  CHECK(link.hop == 7U);
  CHECK(link.channel == 0U);
  CHECK(link.last_rx == 0xFFFFF000U + REQUEST_US);
  CHECK(link.supervision == 0xFFFFF000U + REQUEST_US);
  /* The clock wraps, 7 units of 1.25 ms after the request.*/
  CHECK(link.anchor == 0xFFFFF000U + REQUEST_US + 8750U);
  CHECK(link.window_us == 2500U);
  CHECK(link.events == 0U);
  CHECK((link.expected == 0U) && (link.current == 0U) && !link.pending &&
        !link.busy);
  for (i = 0U; i < 2U; i++) {
    CHECK(!link.slot[i].prepared);
    CHECK(memcmp(link.slot[i].frame, zeros, sizeof link.slot[i].frame) == 0);
  }
  CHECK((conn.timing.size == 2U) && (conn.timing.offset == 6U) &&
        (conn.timing.interval == 24U) && (conn.timing.latency == 0U) &&
        (conn.timing.timeout == 100U));
  CHECK(memcmp(conn.map, &frame[30], sizeof conn.map) == 0);
  CHECK(conn.used == 37U);
  for (i = 0U; i < 37U; i++) {
    CHECK(conn.remap[i] == i);
  }
  CHECK(!conn.csa2 && !conn.version && !conn.new_map && !conn.new_time &&
        (conn.queued == 0U));

  test_name("result, clock accuracy");
  for (i = 0U; i < 8U; i++) {
    static const uint16_t drift[8] = {
      600U, 350U, 250U, 200U, 175U, 150U, 130U, 120U
    };

    frame[35] = (uint8_t)((i << 5) | 7U);
    begin_connection(&conn, &link, frame, 0U);
    CHECK((link.drift_ppm == drift[i]) && (link.hop == 7U));
  }

  test_name("result, reserved bit beside the one of algorithm #2");
  frame[0] = 0xD5U;
  begin_connection(&conn, &link, frame, 0U);
  CHECK(!conn.csa2);

  test_name("result, no offset");
  put_timing(&frame[21], &timing_rows[1]);
  begin_connection(&conn, &link, frame, 0U);
  CHECK(link.anchor == REQUEST_US + 1250U);
  make_request(frame);

  test_name("result, algorithm #2");
  frame[0] = 0xE5U;
  memcpy(&frame[30], map_rows[1].map, BLE_LL_CHANNEL_MAP_SIZE);
  begin_connection(&conn, &link, frame, 0U);
  CHECK(conn.csa2);
  CHECK((conn.used == 2U) && (conn.remap[0] == 0U) && (conn.remap[1] == 36U));
}

/**
 * @brief   Connection requests.
 */
void test_connect(void) {
  uint8_t frame[REQUEST_SIZE + 1U] = {0U};
  unsigned i;

  check_result();

  for (i = 0U; i < ELEMENTS(octet_rows); i++) {
    test_name(octet_rows[i].name);
    make_request(frame);
    frame[octet_rows[i].offset] = octet_rows[i].value;
    check_request(frame, octet_rows[i].valid);
  }
  for (i = 0U; i < timing_rows_number; i++) {
    test_name(timing_rows[i].name);
    make_request(frame);
    put_timing(&frame[21], &timing_rows[i]);
    check_request(frame, timing_rows[i].valid);
  }
  for (i = 0U; i < map_rows_number; i++) {
    test_name(map_rows[i].name);
    make_request(frame);
    memcpy(&frame[30], map_rows[i].map, BLE_LL_CHANNEL_MAP_SIZE);
    check_request(frame, map_rows[i].valid);
  }

  test_name("arguments of a request");
  make_request(frame);
  CHECK(refused(NULL, REQUEST_SIZE, local_address));
  CHECK(refused(frame, REQUEST_SIZE, NULL));
  CHECK(refused(frame, REQUEST_SIZE - 1U, local_address));
  CHECK(refused(frame, REQUEST_SIZE + 1U, local_address));
}
