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
 * @file    support.h
 * @brief   Checks and helpers shared by the tests of the link layer core.
 */

#ifndef SUPPORT_H
#define SUPPORT_H

#include "ble_ll.h"

/**
 * @brief   Size of a CONNECT_IND with its header.
 */
#define REQUEST_SIZE                36U

/**
 * @brief   Time of a CONNECT_IND on air in microseconds.
 */
#define REQUEST_US                  352U

/**
 * @brief   Time of an empty packet on air in microseconds.
 * @details Preamble, access address, header and CRC have ten octets of 8 us.
 */
#define EMPTY_US                    80U

/**
 * @brief   Counts a check. The first one that fails ends the test.
 */
#define CHECK(c)                                                            \
  test_check((c), #c, __FILE__, __LINE__)

/**
 * @brief   Number of elements of an array.
 */
#define ELEMENTS(a)                                                         \
  (sizeof (a) / sizeof (a)[0])

/**
 * @brief   Type of a row with timing parameters.
 */
typedef struct {
  const char                *name;
  bool                      valid;
  uint8_t                   size;
  uint16_t                  offset;
  uint16_t                  interval;
  uint16_t                  latency;
  uint16_t                  timeout;
} timing_row_t;

/**
 * @brief   Timing parameters, valid ones and ones with a single error.
 */
extern const timing_row_t timing_rows[];
extern const unsigned timing_rows_number;

/**
 * @brief   Type of a row with a channel map.
 */
typedef struct {
  const char                *name;
  bool                      valid;
  uint8_t                   map[BLE_LL_CHANNEL_MAP_SIZE];
} map_row_t;

/**
 * @brief   Channel maps, valid ones and ones with too few channels.
 */
extern const map_row_t map_rows[];
extern const unsigned map_rows_number;

/**
 * @brief   Local address of the peripheral, in the order of the packets.
 */
extern const uint8_t local_address[BLE_LL_ADDRESS_SIZE];

void test_name(const char *name);
void test_check(bool ok, const char *text, const char *file, int line);
void put_timing(uint8_t *fields, const timing_row_t *row);
void make_request(uint8_t frame[REQUEST_SIZE]);
void begin_connection(ble_ll_connection_t *conn, ble_ll_link_t *link,
                      const uint8_t frame[REQUEST_SIZE], uint32_t start);
int answer(const ble_ll_connection_t *conn, ble_ll_link_t *link,
           uint8_t header, uint8_t length, uint32_t start);
void miss(const ble_ll_connection_t *conn, ble_ll_link_t *link);
unsigned csa1_channel(const uint8_t *map, unsigned hop, unsigned number);
unsigned csa2_channel(const uint8_t *map, uint32_t access, unsigned event);

void test_access(void);
void test_channel(void);
void test_connect(void);
void test_control(void);
void test_event(void);
void test_sequence(void);

#endif /* SUPPORT_H */
