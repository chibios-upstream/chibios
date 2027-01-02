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
 * @file    test_channel.c
 * @brief   Channel selection algorithms #1 and #2.
 */

#include <string.h>

#include "support.h"

#define ALL_CHANNELS                {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0x1FU}
#define NINE_CHANNELS               {0x00U, 0x06U, 0xE0U, 0x00U, 0x1EU}

typedef struct {
  const char                *name;
  uint8_t                   map[BLE_LL_CHANNEL_MAP_SIZE];
  uint32_t                  event;
  uint8_t                   channels[8];
} vector_row_t;

/* Access address 0x8E89BED6. The specification has events 0 to 3 with 37
   channels and events 6 to 8 with nine channels, Vol 6, Part C, section 3.*/
static const vector_row_t vectors[] = {
  {"algorithm #2, 37 channels", ALL_CHANNELS, 0U,
   {25U, 20U, 6U, 21U, 34U, 36U, 23U, 14U}},
  {"algorithm #2, 9 channels", NINE_CHANNELS, 6U,
   {23U, 9U, 34U, 21U, 21U, 10U, 23U, 22U}}
};

static const uint8_t maps[][BLE_LL_CHANNEL_MAP_SIZE] = {
  ALL_CHANNELS,
  NINE_CHANNELS,
  {0x01U, 0x00U, 0x00U, 0x00U, 0x10U},
  {0x00U, 0x18U, 0x00U, 0x00U, 0x00U},
  {0x55U, 0x55U, 0x55U, 0x55U, 0xF5U},
  {0xFEU, 0xFFU, 0xFFU, 0xFFU, 0x0FU}
};

/**
 * @brief   Begins a connection.
 *
 * @param[out] conn     parameters of the connection
 * @param[out] link     state of the link
 * @param[in] map       channel map
 * @param[in] csa2      true for algorithm #2
 * @param[in] hop       hop increment
 */
static void begin(ble_ll_connection_t *conn, ble_ll_link_t *link,
                  const uint8_t *map, bool csa2, uint8_t hop) {
  uint8_t frame[REQUEST_SIZE];

  make_request(frame);
  frame[0] = csa2 ? 0xE5U : 0xC5U;
  memcpy(&frame[30], map, BLE_LL_CHANNEL_MAP_SIZE);
  frame[35] = hop;
  begin_connection(conn, link, frame, 0U);
}

/**
 * @brief   Runs an event without a packet.
 *
 * @param[in,out] conn  parameters of the connection
 * @param[in,out] link  state of the link
 * @return              The channel of the event.
 */
static unsigned next(ble_ll_connection_t *conn, ble_ll_link_t *link) {
  ble_ll_window_t window = bleLlNext(conn, link);

  miss(conn, link);

  return window.channel;
}

/**
 * @brief   Channels of consecutive events.
 */
void test_channel(void) {
  static const uint32_t access[] = {0x5A3C964BU, 0xA9492B69U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint32_t event;
  unsigned i, j;
  uint8_t hop;

  for (i = 0U; i < ELEMENTS(vectors); i++) {
    test_name(vectors[i].name);
    begin(&conn, &link, vectors[i].map, true, 5U);
    link.access = 0x8E89BED6U;
    link.events = vectors[i].event;
    for (j = 0U; j < ELEMENTS(vectors[i].channels); j++) {
      CHECK(next(&conn, &link) == vectors[i].channels[j]);
    }
  }

  test_name("algorithm #2, all events");
  for (i = 0U; i < ELEMENTS(maps); i++) {
    for (j = 0U; j < ELEMENTS(access); j++) {
      begin(&conn, &link, maps[i], true, 5U);
      link.access = access[j];
      /* The counter of the events has 16 bits, the last ones are after it has
         wrapped.*/
      for (event = 0U; event < 65536U + 8U; event++) {
        CHECK(next(&conn, &link) ==
              csa2_channel(maps[i], access[j], event % 65536U));
      }
    }
  }

  test_name("algorithm #1, hop increment 7");
  begin(&conn, &link, maps[0], false, 7U);
  CHECK(next(&conn, &link) == 7U);
  CHECK(next(&conn, &link) == 14U);
  CHECK(next(&conn, &link) == 21U);
  CHECK(next(&conn, &link) == 28U);
  CHECK(next(&conn, &link) == 35U);
  CHECK(next(&conn, &link) == 5U);

  test_name("algorithm #1, all hop increments");
  for (i = 0U; i < ELEMENTS(maps); i++) {
    for (hop = 5U; hop <= 16U; hop++) {
      begin(&conn, &link, maps[i], false, hop);
      for (event = 0U; event < 80U; event++) {
        CHECK(next(&conn, &link) == csa1_channel(maps[i], hop, event));
      }
    }
  }
}
