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
 * @file    test_event.c
 * @brief   Events, and what the host can do inside of them.
 */

#include "controller.h"

/**
 * @brief   An event arrives unchanged, and only from inside of the process
 *          method.
 *
 * @param[in] event     event
 */
static void check_origin(step_t event) {

  begin(BUSY);
  PROCESS(event);
  CHECK_CALLS("%s", calls[event]);

  /* From outside.*/
  begin(BUSY);
  CHECK_ASSERTS(event, "not allowed now");

  /* From inside of an operation: a command, data and the stop.*/
  begin(STOPPED);
  controller.inside = event;
  CHECK_ASSERTS(HOST_START, "not allowed now");
  begin(BUSY);
  controller.inside = event;
  CHECK_ASSERTS(HOST_SEND, "not allowed now");
  begin(BUSY);
  controller.inside = event;
  CHECK_ASSERTS(HOST_STOP, "not allowed now");

  /* The same if the host calls the operation inside of an event.*/
  begin(READY);
  controller.inside = event;
  host.inside       = HOST_ADVERTISE;
  SCRIPT(REPORT_CONNECTED);
  CHECK_ASSERTS(HOST_PROCESS, "not allowed now");
  begin(BUSY);
  controller.inside = event;
  host.inside       = HOST_SEND;
  SCRIPT(REPORT_CONNECTED);
  CHECK_ASSERTS(HOST_PROCESS, "not allowed now");
}

/**
 * @brief   What the host can do inside of an event.
 *
 * @param[in] event     event
 */
static void check_inside(step_t event) {
  step_t step;

  /* Start, stop and process are never allowed.*/
  begin(BUSY);
  host.inside = HOST_START;
  SCRIPT(event);
  CHECK_ASSERTS(HOST_PROCESS, "invalid state");
  begin(BUSY);
  host.inside = HOST_STOP;
  SCRIPT(event);
  CHECK_ASSERTS(HOST_PROCESS, "called from an event");
  begin(BUSY);
  host.inside = HOST_PROCESS;
  SCRIPT(event);
  CHECK_ASSERTS(HOST_PROCESS, "called from an event");

  /* Commands and data are, but not after a failure.*/
  for (step = FIRST_COMMAND; step <= HOST_SEND; step++) {
    begin((event == REPORT_COMPLETED) ? BUSY : READY);
    host.inside = step;
    if (event == REPORT_FAILED) {
      PROCESS(event);
      CHECK(host.status == BLE_HCI_DISALLOWED);
      CHECK_CALLS("%s", calls[event]);
    }
    else {
      PROCESS(event, REPORT_SENT);
      CHECK(host.status == BLE_HCI_SUCCESS);
      CHECK_CALLS("%s %s %s", calls[event], calls[step], calls[REPORT_SENT]);
    }
  }
}

/**
 * @brief   Events, and what the host can do inside of them.
 */
void test_event(void) {
  step_t event;

  for (event = FIRST_EVENT; event <= LAST_EVENT; event++) {
    test_name(calls[event]);
    check_origin(event);
    check_inside(event);
  }
}
