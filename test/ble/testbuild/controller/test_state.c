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
 * @file    test_state.c
 * @brief   What the host can do in which state, and the start.
 */

#include "controller.h"

typedef struct {
  const char                *name;
  state_t                   state;
  /* Assertions in blecStart() and blecProcess(), NULL if allowed.*/
  const char                *start;
  const char                *process;
  /* The call of blecProcess() arrives at the controller.*/
  bool                      processed;
  /* Commands except the start, data and wakeups are accepted.*/
  bool                      command;
  bool                      send;
  bool                      wakeup;
  /* The call of blecStop() arrives at the controller.*/
  bool                      stop;
} state_row_t;

static const state_row_t rows[] = {
  {"stopped",      STOPPED,      NULL,            "invalid state",
   false, false, false, false, false},
  {"starting",     STARTING,     "invalid state", NULL,
   true,  false, false, true,  true},
  {"ready",        READY,        "invalid state", NULL,
   true,  true,  true,  true,  true},
  {"busy",         BUSY,         "invalid state", NULL,
   true,  false, true,  true,  true},
  {"failed",       FAILED,       "invalid state", NULL,
   false, false, false, false, true},
  {"failed start", FAILED_START, "invalid state", NULL,
   false, false, false, false, true}
};

/**
 * @brief   Checks what is accepted in a state.
 *
 * @param[in] row       state and expected results
 */
static void check_accepted(const state_row_t *row) {
  step_t step;
  bool accepted;

  /* Commands and data, a refused operation does not arrive.*/
  for (step = FIRST_COMMAND; step <= HOST_SEND; step++) {
    accepted = (step == HOST_SEND) ? row->send : row->command;
    begin(row->state);
    CHECK(perform(step) == (accepted ? BLE_HCI_SUCCESS : BLE_HCI_DISALLOWED));
    CHECK_CALLS("%s", accepted ? calls[step] : "");
  }

  /* Start and process.*/
  begin(row->state);
  if (row->start != NULL) {
    CHECK_ASSERTS(HOST_START, row->start);
  }
  else {
    CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
    CHECK_CALLS("start");
  }
  begin(row->state);
  if (row->process != NULL) {
    CHECK_ASSERTS(HOST_PROCESS, row->process);
  }
  else {
    (void)perform(HOST_PROCESS);
    CHECK((controller.processed == 1U) == row->processed);
    CHECK_CALLS("");
  }

  /* A wakeup arrives only if it is of use.*/
  begin(row->state);
  host.wakeups = 0U;
  (void)perform(WAKEUP);
  CHECK((host.wakeups == 1U) == row->wakeup);
}

/**
 * @brief   Checks that the state is the first reason to refuse an operation.
 *
 * @param[in] row       state and expected results
 */
static void check_priority(const state_row_t *row) {
  static const uint8_t data[1] = {0U};
  static const ble_hci_advertising_t advertising = {.interval_min = 0U};

  begin(row->state);
  controller.base.info.features = 0U;
  CHECK(blecAdvertise(ctl, &advertising) ==
        (row->command ? BLE_HCI_INVALID_PARAMETERS : BLE_HCI_DISALLOWED));
  CHECK(perform(HOST_KEY_REPLY) ==
        (row->command ? BLE_HCI_UNSUPPORTED : BLE_HCI_DISALLOWED));
  CHECK(perform(HOST_KEY_REFUSE) ==
        (row->command ? BLE_HCI_UNSUPPORTED : BLE_HCI_DISALLOWED));
  CHECK(blecSend(ctl, 1U, true, data, 0U) ==
        (row->send ? BLE_HCI_INVALID_PARAMETERS : BLE_HCI_DISALLOWED));
  CHECK_CALLS("");
}

/**
 * @brief   Checks the end in a state.
 *
 * @param[in] row       state and expected results
 */
static void check_stop(const state_row_t *row) {

  /* The host can stop always, a second time has no effect.*/
  begin(row->state);
  (void)perform(HOST_STOP);
  CHECK_CALLS("%s", row->stop ? "stop" : "");
  CHECK(controller.base.state == BLE_CONTROLLER_STOP);
  CHECK(controller.base.events == NULL);
  CHECK(!controller.base.busy);
  (void)perform(WAKEUP);
  (void)perform(HOST_STOP);
  CHECK_CALLS("");
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  CHECK_CALLS("start");

  /* Only a controller that is stopped can be disposed.*/
  begin(row->state);
  if (row->stop) {
    CHECK_ASSERTS(DISPOSE, "invalid state");
  }
  else {
    (void)perform(DISPOSE);
  }
}

/**
 * @brief   The start command.
 */
static void check_start(void) {
  const ble_hci_info_t *info;
  step_t event;

  /* The properties are valid from inside of the event that ends the command,
     the pointer is always the same.*/
  test_name("properties");
  begin(STARTING);
  info        = blecGetInfo(ctl);
  host.inside = EXPECT_INFO;
  PROCESS(REPORT_COMPLETED);
  CHECK(host.inside == NOTHING);
  (void)perform(EXPECT_INFO);
  CHECK(blecGetInfo(ctl) == info);

  test_name("wakeup before the start returns");
  begin(STOPPED);
  controller.inside = WAKEUP;
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  CHECK(host.wakeups == 1U);

  test_name("refused start");
  begin(STOPPED);
  controller.answer = BLE_HCI_HARDWARE_FAILURE;
  CHECK(perform(HOST_START) == BLE_HCI_HARDWARE_FAILURE);
  CHECK_CALLS("start");
  CHECK(controller.base.state == BLE_CONTROLLER_STOP);
  CHECK(controller.base.events == NULL);
  CHECK(!controller.base.busy);
  (void)perform(WAKEUP);
  (void)perform(HOST_STOP);
  CHECK_CALLS("");
  controller.answer = BLE_HCI_SUCCESS;
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_COMPLETED);
  CHECK_CALLS("start completed(start,00)");

  /* The properties are still those that the controller had at its creation.*/
  test_name("start after a failed one");
  begin(FAILED_START);
  (void)perform(HOST_STOP);
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_COMPLETED);
  CHECK_CALLS("stop start completed(start,00)");
  (void)perform(EXPECT_INFO);

  /* Before the command has ended only a failure can be reported.*/
  for (event = REPORT_CONNECTED; event <= LAST_EVENT; event++) {
    test_name(calls[event]);
    begin(STARTING);
    SCRIPT(event);
    if (event == REPORT_FAILED) {
      (void)perform(HOST_PROCESS);
      CHECK_CALLS("failed(03)");
    }
    else {
      CHECK_ASSERTS(HOST_PROCESS, "not ready");
    }
  }
}

/**
 * @brief   What the host can do in which state, and the start.
 */
void test_state(void) {
  size_t i;

  for (i = 0U; i < ELEMENTS(rows); i++) {
    test_name(rows[i].name);
    check_accepted(&rows[i]);
    check_priority(&rows[i]);
    check_stop(&rows[i]);
  }
  check_start();
}
