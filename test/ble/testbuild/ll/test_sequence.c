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
 * @file    test_sequence.c
 * @brief   Sequence numbers, transmit slots and headers of the answers.
 */

#include <string.h>

#include "support.h"

/* First octet of the header of the packets of the central.*/
#define DATA                        0x02U
#define CONTROL                     0x03U
#define NESN                        0x04U
#define SN                          0x08U

typedef struct {
  const char                *name;
  bool                      packet;
  bool                      busy;
  uint8_t                   header;
  uint8_t                   length;
  int                       result;
  unsigned                  candidate;
  bool                      prepared[2];
} step_t;

/* Events of one connection. The free slot is filled before each of them, the
   last three columns are the state after the event.*/
static const step_t steps[] = {
  {"no packet yet",         false, false, 0U,                0U, 0, 0U,
   {true, false}},
  {"first packet",          true,  false, DATA,              5U, 1, 1U,
   {true, false}},
  {"first packet again",    true,  false, DATA,              5U, 0, 1U,
   {true, true}},
  {"fresh, slot 0 lost",    true,  false, DATA | SN,        27U, 1, 1U,
   {true, true}},
  {"fresh, slot 0 arrived", true,  false, DATA | NESN,       0U, 1, 0U,
   {false, true}},
  {"again, slot 1 lost",    true,  false, DATA | NESN,       0U, 0, 0U,
   {true, true}},
  {"again, slot 1 arrived", true,  false, DATA,              0U, 0, 1U,
   {true, false}},
  {"no packet",             false, false, 0U,                0U, 0, 1U,
   {true, true}},
  {"no packet again",       false, false, 0U,                0U, 0, 1U,
   {true, true}},
  {"fresh, slot 0 arrived", true,  false, DATA | SN | NESN, 27U, 1, 0U,
   {false, true}},
  {"fresh, slot 1 arrived", true,  false, DATA,              1U, 1, 1U,
   {true, false}}
};

/* The same for a link that is busy in some of the events.*/
static const step_t busy_steps[] = {
  {"first packet, busy",    true,  true,  DATA,              5U, 0, 1U,
   {true, false}},
  {"first packet, taken",   true,  false, DATA,              5U, 1, 1U,
   {true, true}},
  {"repeated, busy",        true,  true,  DATA,              5U, 0, 1U,
   {true, true}},
  {"empty, busy",           true,  true,  DATA | SN | NESN,  0U, 0, 0U,
   {false, true}},
  {"no packet, busy",       false, true,  0U,                0U, 0, 0U,
   {true, true}},
  {"empty, taken",          true,  false, DATA | SN | NESN,  0U, 1, 0U,
   {true, true}},
  {"control, busy",         true,  true,  CONTROL,          27U, 0, 1U,
   {true, false}},
  {"control, taken",        true,  false, CONTROL | NESN,   27U, 1, 0U,
   {false, true}}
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
 * @brief   Checks the state after each of the steps.
 *
 * @param[in] table     steps of a new connection
 * @param[in] number    number of the steps
 */
static void check_steps(const step_t *table, unsigned number) {
  uint8_t frame[BLE_LL_HEADER_SIZE + BLE_LL_PAYLOAD_SIZE] = {0U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint32_t anchor, last_rx = REQUEST_US, window_us = 2500U;
  unsigned i;

  test_name("before the first event");
  begin(&conn, &link);
  CHECK(bleLlCandidate(&link) == 0U);

  for (i = 0U; i < number; i++) {
    const step_t *step = &table[i];
    uint32_t start = 1000000U * (i + 1U);

    test_name(step->name);
    link.slot[bleLlCandidate(&link)].prepared = true;
    link.busy = step->busy;
    frame[0] = step->header;
    frame[1] = step->length;
    anchor   = link.anchor + 30000U;
    if (step->packet) {
      anchor    = start + 30000U;
      last_rx   = start + EMPTY_US + (8U * step->length);
      window_us = 0U;
    }
    CHECK(bleLlTrack(&link, step->packet ? frame : NULL, start, 30000U) ==
          step->result);
    CHECK(bleLlCandidate(&link) == step->candidate);
    CHECK(link.slot[0].prepared == step->prepared[0]);
    CHECK(link.slot[1].prepared == step->prepared[1]);
    CHECK(link.anchor == anchor);
    CHECK(link.last_rx == last_rx);
    CHECK(link.supervision == last_rx);
    CHECK(link.window_us == window_us);
    CHECK(link.events == i + 1U);
    CHECK(link.busy == step->busy);
  }
}

/**
 * @brief   Checks that a packet that is not valid changes nothing.
 */
static void check_invalid(void) {
  static const uint8_t lengths[] = {28U, 32U, 37U, 128U, 255U};
  uint8_t frame[BLE_LL_HEADER_SIZE + 255U] = {DATA};
  ble_ll_connection_t conn;
  ble_ll_link_t link, before;
  unsigned i;

  test_name("packets that are not valid");
  begin(&conn, &link);
  link.slot[0].prepared = true;
  memcpy(&before, &link, sizeof link);

  for (i = 0U; i < ELEMENTS(lengths); i++) {
    frame[1] = lengths[i];
    CHECK(bleLlTrack(&link, frame, 5000U, 30000U) == -1);
  }
  /* An acknowledgment for a slot that has never been filled.*/
  frame[0] = DATA | NESN;
  frame[1] = 5U;
  CHECK(bleLlTrack(&link, frame, 5000U, 30000U) == -1);
  CHECK(memcmp(&before, &link, sizeof link) == 0);

  test_name("end of an event after a packet that is not valid");
  CHECK(bleLlTrack(&link, NULL, 5000U, 30000U) == 0);
  before.events++;
  before.anchor += 30000U;
  CHECK(memcmp(&before, &link, sizeof link) == 0);

  test_name("packets that are not valid, busy, after the first answer");
  frame[0] = DATA;
  CHECK(bleLlTrack(&link, frame, 5000U, 30000U) == 1);
  link.busy = true;
  memcpy(&before, &link, sizeof link);
  frame[0] = DATA | NESN;
  CHECK(bleLlTrack(&link, frame, 9000U, 30000U) == -1);
  frame[0] = DATA;
  frame[1] = 28U;
  CHECK(bleLlTrack(&link, frame, 9000U, 30000U) == -1);
  CHECK(memcmp(&before, &link, sizeof link) == 0);
}

/**
 * @brief   Exchanges packets with a central that follows the answers.
 * @details Both sides send a packet again until it is acknowledged. Each packet
 *          must arrive once and in order.
 *
 * @param[in] pattern   two bits for each event: the link is busy, and the
 *                      answer is lost
 */
static void check_exchange(unsigned pattern) {
  uint8_t frame[BLE_LL_HEADER_SIZE + 1U] = {0U, 1U, 0U};
  uint8_t headers[4];
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  /* Sequence bits of the central, then the numbers of the packets.*/
  unsigned sn = 0U, nesn = 0U;
  uint8_t sent = 0U, taken = 0U, filled = 0U, received = 0U;
  unsigned i;

  begin(&conn, &link);
  for (i = 0U; i < 6U; i++) {
    ble_ll_slot_t *slot = &link.slot[bleLlCandidate(&link)];
    unsigned header;
    bool fresh;

    if (!slot->prepared) {
      slot->frame[0] = DATA;
      slot->frame[1] = 1U;
      slot->frame[2] = filled;
      slot->prepared = true;
      filled++;
    }
    link.busy = (pattern & 1U) != 0U;
    bleLlHeaders(&link, headers);

    frame[0] = (uint8_t)(DATA | (nesn * NESN) | (sn * SN));
    frame[2] = sent;
    header   = headers[nesn + (2U * sn)];
    fresh    = !link.busy && (sent == taken);
    CHECK(bleLlTrack(&link, frame, 0U, 30000U) == (fresh ? 1 : 0));
    if (fresh) {
      taken++;
    }

    if ((pattern & 2U) == 0U) {
      if ((header & SN) == (nesn * SN)) {
        CHECK(link.slot[nesn].frame[2] == received);
        received++;
        nesn ^= 1U;
      }
      if ((header & NESN) != (sn * NESN)) {
        sent++;
        sn ^= 1U;
      }
      /* What was taken is acknowledged, and nothing else.*/
      CHECK(sent == taken);
    }
    pattern >>= 2;
  }
}

typedef struct {
  const char                *name;
  uint8_t                   slots[2][2];
  uint8_t                   headers[4];
} header_row_t;

/* The first two octets of both slots and the headers for the bits SN and NESN
   of the central: 00, 01, 10 and 11.*/
static const header_row_t header_rows[] = {
  {"headers, data and control",  {{0x02U, 5U}, {0x03U, 2U}},
   {0x06U, 0x0FU, 0x02U, 0x0BU}},
  {"headers, continuation, data", {{0x01U, 1U}, {0x02U, 27U}},
   {0x05U, 0x0EU, 0x01U, 0x0AU}},
  {"headers, empty packets",     {{0x02U, 0U}, {0x00U, 0U}},
   {0x05U, 0x0DU, 0x01U, 0x09U}},
  {"headers, empty control",     {{0x03U, 0U}, {0x03U, 0U}},
   {0x05U, 0x0DU, 0x01U, 0x09U}},
  {"headers, all bits set",      {{0x1EU, 5U}, {0x0FU, 2U}},
   {0x16U, 0x0FU, 0x12U, 0x0BU}}
};

/**
 * @brief   Checks the headers of the answers.
 */
static void check_headers(void) {
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint8_t headers[5], expected;
  unsigned i, j;

  for (i = 0U; i < ELEMENTS(header_rows); i++) {
    test_name(header_rows[i].name);
    begin(&conn, &link);
    memcpy(link.slot[0].frame, header_rows[i].slots[0], 2U);
    memcpy(link.slot[1].frame, header_rows[i].slots[1], 2U);
    memset(headers, 0xFF, sizeof headers);
    for (expected = 0U; expected < 2U; expected++) {
      link.expected = expected;
      link.busy     = false;
      bleLlHeaders(&link, headers);
      CHECK(memcmp(headers, header_rows[i].headers, 4U) == 0);
      /* A busy link always asks for the packet that it expects.*/
      link.busy     = true;
      bleLlHeaders(&link, headers);
      for (j = 0U; j < 4U; j++) {
        CHECK((headers[j] & ~NESN) == (header_rows[i].headers[j] & ~NESN));
        CHECK((headers[j] & NESN) == (expected * NESN));
      }
    }
    CHECK(headers[4] == 0xFFU);
  }
}

/**
 * @brief   Packets of the central and the answers to them.
 */
void test_sequence(void) {
  unsigned pattern;

  check_steps(steps, ELEMENTS(steps));
  check_steps(busy_steps, ELEMENTS(busy_steps));
  check_invalid();
  check_headers();
  test_name("busy link and lost answers");
  for (pattern = 0U; pattern < 4096U; pattern++) {
    check_exchange(pattern);
  }
}
