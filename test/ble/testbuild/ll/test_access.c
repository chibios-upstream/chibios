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
 * @file    test_access.c
 * @brief   Rules for the access address of a connection.
 */

#include "support.h"

typedef struct {
  const char                *name;
  bool                      valid;
  uint32_t                  access;
} access_row_t;

/* The addresses that are refused violate only the rule in their name.*/
static const access_row_t rows[] = {
  {"24 transitions",                       true,  0xA9492B69U},
  {"24 transitions, others",               true,  0x955AA66BU},
  {"25 transitions",                       false, 0x954AEEAAU},
  {"25 transitions, others",               false, 0x55449AB5U},
  {"six equal bits",                       true,  0xCDE43F47U},
  {"six equal bits, others",               true,  0xE668B5F9U},
  {"six zeros at bit 0",                   true,  0x2265B1C0U},
  {"six ones at bit 0",                    true,  0xA6CECC3FU},
  {"seven ones at bit 0",                  false, 0x5F2DD97FU},
  {"seven ones at bit 9",                  false, 0x1A1AFE87U},
  {"seven zeros",                          false, 0xC4069545U},
  {"two transitions in the upper six",     true,  0xCD678313U},
  {"one transition in the upper six",      false, 0x3F2D49A9U},
  {"one transition in the upper six, 2",   false, 0x05D88B71U},
  {"advertising address",                  false, 0x8E89BED6U},
  {"advertising address, bit 0 differs",   false, 0x8E89BED7U},
  {"advertising address, bit 3 differs",   false, 0x8E89BEDEU},
  {"advertising address, two bits differ", true,  0x8E89BED5U},
  {"four equal octets",                    false, 0x0B0B0B0BU},
  {"four equal octets, others",            false, 0x11111111U}
};

/**
 * @brief   Sends a connection request with each access address.
 */
void test_access(void) {
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint8_t frame[REQUEST_SIZE];
  unsigned i;

  make_request(frame);
  for (i = 0U; i < ELEMENTS(rows); i++) {
    test_name(rows[i].name);
    frame[14] = (uint8_t)(rows[i].access & 0xFFU);
    frame[15] = (uint8_t)((rows[i].access >> 8) & 0xFFU);
    frame[16] = (uint8_t)((rows[i].access >> 16) & 0xFFU);
    frame[17] = (uint8_t)(rows[i].access >> 24);
    CHECK(bleLlConnect(&conn, &link, frame, sizeof frame, local_address,
                       0U) == rows[i].valid);
    if (rows[i].valid) {
      CHECK(link.access == rows[i].access);
    }
  }
}
