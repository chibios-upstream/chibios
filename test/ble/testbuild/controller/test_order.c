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
 * @file    test_order.c
 * @brief   What can come after refused data and after a failure.
 */

#include "controller.h"

/**
 * @brief   Tells if an event is received data.
 *
 * @param[in] event     event
 * @return              The answer.
 */
static bool is_data(step_t event) {

  return (event == REPORT_RECEIVED) || (event == REPORT_RECEIVED_MORE);
}

/**
 * @brief   The host refuses received data.
 */
static void check_refusal(void) {
  step_t event;

  test_name("the data is offered until the host takes it");
  begin(BUSY);
  host.refusals = 2U;
  PROCESS(REPORT_RECEIVED, REPORT_RECEIVED_MORE, REPORT_COMPLETED,
          REPORT_DISCONNECTED);
  CHECK_CALLS("received(7,1,3132)");
  (void)perform(HOST_PROCESS);
  CHECK_CALLS("received(7,1,3132)");
  (void)perform(HOST_PROCESS);
  CHECK_CALLS("received(7,1,3132) received(8,0,33) completed(disconnect,00) "
              "disconnected(6,08)");

  test_name("operations and wakeups while the data waits");
  begin(READY);
  host.refusals = 1U;
  PROCESS(REPORT_RECEIVED);
  CHECK_CALLS("%s", calls[REPORT_RECEIVED]);
  host.wakeups = 0U;
  (void)perform(WAKEUP);
  CHECK(host.wakeups == 1U);
  CHECK(perform(HOST_SEND) == BLE_HCI_SUCCESS);
  CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
  CHECK(perform(HOST_DISCONNECT) == BLE_HCI_DISALLOWED);
  CHECK_CALLS("%s %s", calls[HOST_SEND], calls[HOST_DISCONNECT]);
  SCRIPT(REPORT_COMPLETED);
  CHECK_ASSERTS(HOST_PROCESS, "not allowed now");

  /* No other event can come before the data, neither in the same call of the
     process method nor in the next one.*/
  for (event = FIRST_EVENT; event <= LAST_EVENT; event++) {
    if (!is_data(event)) {
      test_name(calls[event]);
      begin(BUSY);
      host.refusals = 1U;
      SCRIPT(REPORT_RECEIVED_CARELESS, event);
      CHECK_ASSERTS(HOST_PROCESS, "not allowed now");
      begin(BUSY);
      host.refusals = 1U;
      PROCESS(REPORT_RECEIVED);
      SCRIPT(event);
      CHECK_ASSERTS(HOST_PROCESS, "not allowed now");
    }
  }

  test_name("a stop discards the data");
  begin(READY);
  host.refusals = 1U;
  PROCESS(REPORT_RECEIVED);
  (void)perform(HOST_STOP);
  CHECK(!controller.base.refused);
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_COMPLETED, REPORT_CONNECTED);
  CHECK_CALLS("%s stop start completed(start,00) %s", calls[REPORT_RECEIVED],
              calls[REPORT_CONNECTED]);
}

/**
 * @brief   Nothing comes after a failure.
 *
 * @param[in] state     state before the failure
 * @param[in] failure   event of the failure
 * @param[in] text      expected text of it
 */
static void check_failure(state_t state, step_t failure, const char *text) {
  step_t event;

  for (event = FIRST_EVENT; event <= LAST_EVENT; event++) {
    test_name(calls[event]);
    begin(state);
    PROCESS(failure, event);
    CHECK_CALLS("%s", text);

    /* The controller still has the data, nobody has taken it.*/
    CHECK((controller.script[controller.next] != NOTHING) == is_data(event));

    /* The event is lost also after the next start.*/
    (void)perform(HOST_PROCESS);
    (void)perform(HOST_STOP);
    CHECK(!controller.base.busy);
    CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
    PROCESS(REPORT_COMPLETED);
    CHECK_CALLS("stop start completed(start,00)");
    CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
  }
}

/**
 * @brief   What can come after refused data and after a failure.
 */
void test_order(void) {

  check_refusal();
  check_failure(BUSY, REPORT_FAILED, "failed(03)");
  check_failure(STARTING, REPORT_ERROR, "completed(start,03)");

  test_name("the pending command is gone before the host is told");
  begin(BUSY);
  host.inside = EXPECT_NOT_BUSY;
  PROCESS(REPORT_FAILED);
}
