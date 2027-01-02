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
 * @file    test_argument.c
 * @brief   Arguments of the operations, and the size of received data.
 */

#include "controller.h"

#define CONNECTABLE                 BLE_HCI_ADVERTISING_CONNECTABLE
#define SCANNABLE                   BLE_HCI_ADVERTISING_SCANNABLE
#define NONCONNECTABLE              BLE_HCI_ADVERTISING_NONCONNECTABLE
#define PUBLIC                      BLE_HCI_ADDRESS_PUBLIC
#define RANDOM                      BLE_HCI_ADDRESS_RANDOM

/* One feature only, and all the others.*/
#define HAS_PUBLIC                  BLE_HCI_FEATURE_PUBLIC_ADDRESS
#define NO_PUBLIC                   (~BLE_HCI_FEATURE_PUBLIC_ADDRESS)
#define NO_ENCRYPTION               (~BLE_HCI_FEATURE_ENCRYPTION)

typedef struct {
  const char                *name;
  uint8_t                   status;
  /* Properties of the controller.*/
  uint32_t                  features;
  uint8_t                   links;
  /* Parameters.*/
  uint8_t                   type;
  uint8_t                   own;
  uint16_t                  interval_min;
  uint16_t                  interval_max;
  size_t                    data_size;
  size_t                    response_size;
} advertising_row_t;

static const advertising_row_t advertising_rows[] = {
  {"shortest interval, no data",      BLE_HCI_SUCCESS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0020U, 0x0020U,  0U,  0U},
  {"all intervals, longest data",     BLE_HCI_SUCCESS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0020U, 0x4000U, 31U, 31U},
  {"longest interval",                BLE_HCI_SUCCESS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x4000U, 0x4000U, 31U, 31U},
  {"minimum too short",               BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x001FU, 0x4000U,  0U,  0U},
  {"maximum too long",                BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0020U, 0x4001U,  0U,  0U},
  {"minimum above the maximum",       BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0021U, 0x0020U,  0U,  0U},
  {"too much data",                   BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0020U, 0x0020U, 32U,  0U},
  {"scan response too long",          BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, CONNECTABLE,    RANDOM, 0x0020U, 0x0020U,  0U, 32U},
  {"public address",                  BLE_HCI_SUCCESS,
   HAS_PUBLIC, 1U, CONNECTABLE,    PUBLIC, 0x0020U, 0x0020U,  0U,  0U},
  {"public address, it has none",     BLE_HCI_INVALID_PARAMETERS,
   NO_PUBLIC,  1U, CONNECTABLE,    PUBLIC, 0x0020U, 0x0020U,  0U,  0U},
  {"unknown address type",            BLE_HCI_INVALID_PARAMETERS,
   HAS_PUBLIC, 1U, CONNECTABLE,    2U,     0x0020U, 0x0020U,  0U,  0U},
  {"scannable",                       BLE_HCI_SUCCESS,
   0U,         1U, SCANNABLE,      RANDOM, 0x0020U, 0x0020U, 31U, 31U},
  {"not connectable",                 BLE_HCI_SUCCESS,
   0U,         1U, NONCONNECTABLE, RANDOM, 0x0020U, 0x0020U, 31U,  0U},
  {"directed, type 1",                BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, 0x01U,          RANDOM, 0x0020U, 0x0020U,  0U,  0U},
  {"directed, type 4",                BLE_HCI_INVALID_PARAMETERS,
   0U,         1U, 0x04U,          RANDOM, 0x0020U, 0x0020U,  0U,  0U},
  {"no links, connectable",           BLE_HCI_UNSUPPORTED,
   0U,         0U, CONNECTABLE,    RANDOM, 0x0020U, 0x0020U,  0U,  0U},
  {"no links, scannable",             BLE_HCI_SUCCESS,
   0U,         0U, SCANNABLE,      RANDOM, 0x0020U, 0x0020U,  0U,  0U},
  {"no links, not connectable",       BLE_HCI_SUCCESS,
   0U,         0U, NONCONNECTABLE, RANDOM, 0x0020U, 0x0020U,  0U,  0U}
};

/**
 * @brief   Arguments of @p blecAdvertise().
 */
static void check_advertising(void) {
  static const uint8_t data[32] = {0U};
  const advertising_row_t *row;
  ble_hci_advertising_t advertising;
  size_t i;

  for (i = 0U; i < ELEMENTS(advertising_rows); i++) {
    row = &advertising_rows[i];
    test_name(row->name);
    begin(READY);
    controller.base.info.features = row->features;
    controller.base.info.links    = row->links;
    advertising = (ble_hci_advertising_t) {
      .type          = row->type,
      .own           = {.type = row->own},
      .interval_min  = row->interval_min,
      .interval_max  = row->interval_max,
      .data          = (row->data_size > 0U) ? data : NULL,
      .data_size     = row->data_size,
      .response      = (row->response_size > 0U) ? data : NULL,
      .response_size = row->response_size
    };
    CHECK(blecAdvertise(ctl, &advertising) == row->status);

    /* A refused command does not arrive and leaves nothing behind, the next
       one is accepted.*/
    if (row->status != BLE_HCI_SUCCESS) {
      CHECK_CALLS("");
      CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
    }
    else {
      CHECK(perform(HOST_DISCONNECT) == BLE_HCI_DISALLOWED);
    }
  }
}

/**
 * @brief   Arguments of @p blecSend().
 */
static void check_send(void) {
  static const uint8_t data[29] = {0U};

  /* From one octet to the size in the properties.*/
  test_name("size of sent data");
  begin(READY);
  CHECK(blecSend(ctl, 1U, true, data, 0U) == BLE_HCI_INVALID_PARAMETERS);
  CHECK(blecSend(ctl, 1U, true, data, 28U) == BLE_HCI_INVALID_PARAMETERS);
  CHECK_CALLS("");
  CHECK(blecSend(ctl, 1U, false, data, 1U) == BLE_HCI_SUCCESS);
  CHECK_CALLS("send(1,0,00)");
  CHECK(blecSend(ctl, 1U, true, data, 27U) == BLE_HCI_SUCCESS);

  /* The status of the controller is returned as it is.*/
  controller.answer = BLE_HCI_UNKNOWN_CONNECTION;
  CHECK(perform(HOST_SEND) == BLE_HCI_UNKNOWN_CONNECTION);
}

/**
 * @brief   Keys for a controller without encryption.
 */
static void check_keys(void) {

  /* The methods of the controller are not called.*/
  test_name("no encryption");
  begin(READY);
  controller.base.info.features = NO_ENCRYPTION;
  CHECK(perform(HOST_KEY_REPLY) == BLE_HCI_UNSUPPORTED);
  CHECK(perform(HOST_KEY_REFUSE) == BLE_HCI_UNSUPPORTED);
  CHECK_CALLS("");
  CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);

  test_name("methods of the base class for the keys");
  begin(READY_NO_KEYS);
  CHECK(perform(HOST_KEY_REPLY) == BLE_HCI_UNSUPPORTED);
  CHECK(perform(HOST_KEY_REFUSE) == BLE_HCI_UNSUPPORTED);
  CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
}

/**
 * @brief   Size of received data.
 */
static void check_received(void) {

  /* From one octet to the size in the properties.*/
  test_name("size of received data");
  begin(READY);
  controller.base.info.receive_size = 2U;
  PROCESS(REPORT_RECEIVED);
  CHECK_CALLS("%s", calls[REPORT_RECEIVED]);
  controller.base.info.receive_size = 1U;
  SCRIPT(REPORT_RECEIVED);
  CHECK_ASSERTS(HOST_PROCESS, "invalid size");
  begin(READY);
  SCRIPT(REPORT_RECEIVED_EMPTY);
  CHECK_ASSERTS(HOST_PROCESS, "invalid size");
}

/**
 * @brief   Arguments of the operations, and the size of received data.
 */
void test_argument(void) {
  step_t step;

  check_advertising();
  check_send();
  check_keys();
  check_received();

  test_name("pointer missing");
  for (step = HOST_START_NO_EVENTS; step <= HOST_KEY_REPLY_NO_KEY; step++) {
    begin(READY);
    CHECK_ASSERTS(step, "check");
  }
}
