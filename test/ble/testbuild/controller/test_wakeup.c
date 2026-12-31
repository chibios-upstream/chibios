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
 * @file    test_wakeup.c
 * @brief   Wakeups from all contexts.
 */

#include "ch.h"
#include "controller.h"

/**
 * @brief   Wakeups from all contexts. The host checks that it gets none while
 *          it is not attached to the controller.
 */
void test_wakeup(void) {

  test_name("wakeup in and out of a lock zone, which stays as it is");
  begin(READY);
  host.wakeups = 0U;
  (void)perform(WAKEUP);
  CHECK((host.wakeups == 1U) && !kernel.locked);
  chSysLock();
  (void)perform(WAKEUP);
  CHECK((host.wakeups == 2U) && kernel.locked);
  chSysUnlock();

  test_name("wakeup inside of an operation and of an event");
  controller.inside = WAKEUP;
  CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
  CHECK(host.wakeups == 3U);
  controller.inside = NOTHING;
  host.inside       = WAKEUP;
  PROCESS(REPORT_COMPLETED);
  CHECK(host.wakeups == 4U);

  test_name("wakeup before and after each lock zone");
  begin(STOPPED);
  kernel.interrupt = WAKEUP;
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_COMPLETED);
  CHECK(host.wakeups > 0U);
  (void)perform(HOST_STOP);
  (void)perform(WAKEUP);
  controller.answer = BLE_HCI_HARDWARE_FAILURE;
  CHECK(perform(HOST_START) == BLE_HCI_HARDWARE_FAILURE);
  controller.answer = BLE_HCI_SUCCESS;
  (void)perform(WAKEUP);
  CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  PROCESS(REPORT_COMPLETED);
  host.inside = EXPECT_NO_WAKEUP;
  PROCESS(REPORT_FAILED);
  (void)perform(HOST_STOP);

  /* Another thread or core can stop the controller just before the lock
     zone.*/
  test_name("stop just before the wakeup");
  begin(READY);
  host.wakeups     = 0U;
  kernel.interrupt = HOST_STOP;
  (void)perform(WAKEUP);
  CHECK(host.wakeups == 0U);
}
