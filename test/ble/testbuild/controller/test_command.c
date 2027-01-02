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
 * @file    test_command.c
 * @brief   One command at a time, each accepted one ends once.
 */

#include "controller.h"

/**
 * @brief   A command is pending until it ends.
 *
 * @param[in] command   command
 */
static void check_pending(step_t command) {
  step_t other, event;

  begin(READY);
  CHECK(perform(command) == BLE_HCI_SUCCESS);
  CHECK_CALLS("%s", calls[command]);
  for (other = FIRST_COMMAND; other <= LAST_COMMAND; other++) {
    CHECK(perform(other) == BLE_HCI_DISALLOWED);
  }
  CHECK_CALLS("");

  /* Neither data, accepted or refused, nor another event ends it.*/
  CHECK(perform(HOST_SEND) == BLE_HCI_SUCCESS);
  controller.answer = BLE_HCI_DISALLOWED;
  CHECK(perform(HOST_SEND) == BLE_HCI_DISALLOWED);
  controller.answer = BLE_HCI_SUCCESS;
  CHECK_CALLS("%s %s", calls[HOST_SEND], calls[HOST_SEND]);
  for (event = REPORT_CONNECTED; event < REPORT_FAILED; event++) {
    PROCESS(event);
    CHECK_CALLS("%s", calls[event]);
    CHECK(perform(command) == BLE_HCI_DISALLOWED);
  }

  /* After its end the same command is possible again, also after an error.*/
  PROCESS(REPORT_COMPLETED);
  CHECK_CALLS("completed(%s,00)", names[command]);
  CHECK(perform(command) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_ERROR);
  CHECK_CALLS("%s completed(%s,03)", calls[command], names[command]);
  CHECK(perform(command) == BLE_HCI_SUCCESS);
}

/**
 * @brief   The controller refuses a command.
 *
 * @param[in] command   command
 */
static void check_refused(step_t command) {

  /* The next one is possible at once.*/
  begin(READY);
  controller.answer = BLE_HCI_UNKNOWN_CONNECTION;
  CHECK(perform(command) == BLE_HCI_UNKNOWN_CONNECTION);
  CHECK_CALLS("%s", calls[command]);
  controller.answer = BLE_HCI_SUCCESS;
  CHECK(perform(command) == BLE_HCI_SUCCESS);

  /* There is no event.*/
  begin(READY);
  controller.answer = BLE_HCI_UNKNOWN_CONNECTION;
  (void)perform(command);
  SCRIPT(REPORT_COMPLETED);
  CHECK_ASSERTS(HOST_PROCESS, "no command");
}

/**
 * @brief   A command inside of the event that ends the one before.
 *
 * @param[in] command   first command
 */
static void check_chain(step_t command) {
  step_t next;

  for (next = FIRST_COMMAND; next <= LAST_COMMAND; next++) {
    begin(READY);
    CHECK(perform(command) == BLE_HCI_SUCCESS);
    host.inside = next;
    PROCESS(REPORT_COMPLETED);
    CHECK(host.status == BLE_HCI_SUCCESS);
    CHECK_CALLS("%s completed(%s,00) %s", calls[command], names[command],
                calls[next]);
    CHECK(perform(command) == BLE_HCI_DISALLOWED);
    PROCESS(REPORT_COMPLETED);
    CHECK_CALLS("completed(%s,00)", names[next]);
  }
}

/**
 * @brief   One command at a time, each accepted one ends once.
 */
void test_command(void) {
  step_t command;

  for (command = FIRST_COMMAND; command <= LAST_COMMAND; command++) {
    test_name(calls[command]);
    check_pending(command);
    check_refused(command);
    check_chain(command);
  }

  /* Without assertions the host does not see a second end either.*/
  test_name("second end");
  begin(BUSY);
  SCRIPT(REPORT_COMPLETED, REPORT_COMPLETED);
  CHECK_ASSERTS(HOST_PROCESS, "no command");
  CHECK_CALLS("%s", calls[REPORT_COMPLETED]);
  begin(BUSY);
  kernel.ignore = true;
  PROCESS(REPORT_COMPLETED, REPORT_COMPLETED);
  CHECK_CALLS("%s", calls[REPORT_COMPLETED]);
}
