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
 * @file    test_object.c
 * @brief   Creation, disposal and the virtual methods.
 */

#include <string.h>

#include "controller.h"

/**
 * @brief   Creation and disposal.
 */
static void check_life(void) {
  const struct ble_controller_base_vmt *vmt;
  const ble_hci_info_t *info;

  /* What the base class does without the derived one. Nothing may depend on
     the former contents, all the flags are set.*/
  test_name("creation and disposal");
  begin(STOPPED);
  vmt = controller.base.vmt;
  memset(&controller, 0x01, sizeof controller);
  (void)__blecb_objinit_impl(&controller, vmt);
  info = blecGetInfo(ctl);
  CHECK(controller.base.state == BLE_CONTROLLER_STOP);
  CHECK(controller.base.command == BLE_HCI_START);
  CHECK(!controller.base.busy && !controller.base.processing);
  CHECK(!controller.base.operating && !controller.base.refused);
  CHECK(controller.base.events == NULL);
  CHECK((info->features == 0U) && (info->acl_size == 0U) &&
        (info->acl_count == 0U) && (info->receive_size == 0U) &&
        (info->links == 0U));
  (void)perform(DISPOSE);
  CHECK(controller.base.state == BLE_CONTROLLER_UNINIT);
  CHECK_ASSERTS(HOST_STOP, "invalid state");
  CHECK_ASSERTS(HOST_START, "invalid state");
  CHECK_ASSERTS(HOST_PROCESS, "invalid state");
  CHECK_ASSERTS(DISPOSE, "invalid state");
}

/**
 * @brief   The functions that call the virtual methods.
 */
static void check_methods(void) {
  static const uint8_t data[16] = {0x51U};
  static const ble_hci_advertising_t advertising = {.interval_min = 0x0020U,
                                                    .interval_max = 0x0040U};

  test_name("virtual methods");
  begin(STOPPED);
  controller.answer = BLE_HCI_KEY_MISSING;
  CHECK(__blecb_start(&controller) == BLE_HCI_KEY_MISSING);
  CHECK(__blecb_advertise(&controller, &advertising) == BLE_HCI_KEY_MISSING);
  CHECK(__blecb_advertise_stop(&controller) == BLE_HCI_KEY_MISSING);
  CHECK_CALLS("start advertise(0,0:000000000000,0020-0040,/) advertise_stop");
  CHECK(__blecb_send(&controller, 1U, true, data, 1U) == BLE_HCI_KEY_MISSING);
  CHECK(__blecb_key_reply(&controller, 2U, data) == BLE_HCI_KEY_MISSING);
  CHECK_CALLS("send(1,1,51) key_reply(2,51000000000000000000000000000000)");
  CHECK(__blecb_key_refuse(&controller, 3U) == BLE_HCI_KEY_MISSING);
  CHECK(__blecb_disconnect(&controller, 4U, 5U) == BLE_HCI_KEY_MISSING);
  __blecb_process(&controller);
  CHECK(controller.processed == 1U);
  __blecb_stop(&controller);
  CHECK_CALLS("key_refuse(3) disconnect(4,05) stop");
}

/**
 * @brief   Creation, disposal and the virtual methods.
 */
void test_object(void) {

  check_life();
  check_methods();
}
