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
 * @file    controller.c
 * @brief   Controller derived from the base class.
 */

#include "ch.h"
#include "controller.h"

/**
 * @brief   Performs the step of the test inside of an operation.
 *
 * @param[in] ip        pointer to the controller
 * @return              The status chosen by the test.
 */
static uint8_t controller_answer(void *ip) {
  test_controller_c *self = (test_controller_c *)ip;

  CHECK(!is_locked());
  (void)perform(self->inside);

  return self->answer;
}

/* The virtual methods of ble_controller_base_c, with the parameters that are
   described there.*/

static uint8_t controller_start(void *ip) {

  called("start");

  return controller_answer(ip);
}

static void controller_stop(void *ip) {

  called("stop");
  (void)controller_answer(ip);
}

/* It returns when the host refuses data and continues with the same data the
   next time.*/
static void controller_process(void *ip) {
  test_controller_c *self = (test_controller_c *)ip;

  self->processed++;
  while ((self->script[self->next] != NOTHING) &&
         controller_report(self, self->script[self->next])) {
    self->next++;
  }
}

static uint8_t controller_advertise(void *ip,
                                    const ble_hci_advertising_t *advertising) {

  called("advertise(%u,%u:%s,%04X-%04X,%s/%s)", advertising->type,
         advertising->own.type, hex(advertising->own.octets, 6U),
         advertising->interval_min, advertising->interval_max,
         hex(advertising->data, advertising->data_size),
         hex(advertising->response, advertising->response_size));

  return controller_answer(ip);
}

static uint8_t controller_advertise_stop(void *ip) {

  called("advertise_stop");

  return controller_answer(ip);
}

static uint8_t controller_send(void *ip, ble_hci_handle_t handle, bool first,
                               const uint8_t *data, size_t size) {

  called("send(%u,%u,%s)", handle, (unsigned)first, hex(data, size));

  return controller_answer(ip);
}

static uint8_t controller_key_reply(void *ip, ble_hci_handle_t handle,
                                    const uint8_t *key) {

  called("key_reply(%u,%s)", handle, hex(key, 16U));

  return controller_answer(ip);
}

static uint8_t controller_key_refuse(void *ip, ble_hci_handle_t handle) {

  called("key_refuse(%u)", handle);

  return controller_answer(ip);
}

static uint8_t controller_disconnect(void *ip, ble_hci_handle_t handle,
                                     uint8_t reason) {

  called("disconnect(%u,%02X)", handle, reason);

  return controller_answer(ip);
}

/**
 * @brief   Reports an event.
 *
 * @param[in] self      pointer to the controller
 * @param[in] step      one of the @p REPORT_xxx steps
 * @return              The state of the event.
 * @retval false        If it must be reported again.
 */
bool controller_report(test_controller_c *self, step_t step) {
  static const uint8_t data[] = {0x31U, 0x32U}, more[] = {0x33U};
  static const uint8_t random[] = {0x41U, 0x42U, 0x43U, 0x44U,
                                   0x45U, 0x46U, 0x47U, 0x48U};
  static const ble_hci_connection_t connection = {
    .handle   = 5U,
    .peer     = {.type   = BLE_HCI_ADDRESS_RANDOM,
                 .octets = {6U, 5U, 4U, 3U, 2U, 0xC1U}},
    .interval = 6U,
    .latency  = 7U,
    .timeout  = 100U
  };

  switch (step) {
  case REPORT_COMPLETED:
    __blecb_completed(self, BLE_HCI_SUCCESS);
    break;
  case REPORT_ERROR:
    __blecb_completed(self, BLE_HCI_HARDWARE_FAILURE);
    break;
  case REPORT_CONNECTED:
    __blecb_connected(self, &connection);
    break;
  case REPORT_DISCONNECTED:
    __blecb_disconnected(self, 6U, BLE_HCI_CONNECTION_TIMEOUT);
    break;
  case REPORT_RECEIVED:
    return __blecb_received(self, 7U, true, data, sizeof data);
  case REPORT_RECEIVED_MORE:
    return __blecb_received(self, 8U, false, more, sizeof more);
  case REPORT_RECEIVED_EMPTY:
    return __blecb_received(self, 7U, true, data, 0U);
  case REPORT_RECEIVED_CARELESS:
    (void)__blecb_received(self, 7U, true, data, sizeof data);
    break;
  case REPORT_SENT:
    __blecb_sent(self, 9U, 2U);
    break;
  case REPORT_KEY_WANTED:
    __blecb_key_wanted(self, 10U, random, 0x1234U);
    break;
  case REPORT_ENCRYPTION:
    __blecb_encryption(self, 11U, BLE_HCI_SUCCESS, true);
    break;
  case REPORT_ENCRYPTION_FAILED:
    __blecb_encryption(self, 12U, BLE_HCI_KEY_MISSING, false);
    break;
  case REPORT_FAILED:
    __blecb_failed(self, BLE_HCI_HARDWARE_FAILURE);
    break;
  default:
    CHECK(false);
    break;
  }

  return true;
}

/**
 * @brief   Creates a controller.
 *
 * @param[out] self     pointer to the controller
 * @param[in] keys      true if it implements the methods for the keys, false
 *                      if it leaves them to the base class
 */
void controller_objinit(test_controller_c *self, bool keys) {
  static const struct ble_controller_base_vmt vmt = {
    .dispose        = __blecb_dispose_impl,
    .start          = controller_start,
    .stop           = controller_stop,
    .process        = controller_process,
    .advertise      = controller_advertise,
    .advertise_stop = controller_advertise_stop,
    .send           = controller_send,
    .key_reply      = controller_key_reply,
    .key_refuse     = controller_key_refuse,
    .disconnect     = controller_disconnect
  };
  static struct ble_controller_base_vmt vmt_no_keys;

  vmt_no_keys            = vmt;
  vmt_no_keys.key_reply  = __blecb_key_reply_impl;
  vmt_no_keys.key_refuse = __blecb_key_refuse_impl;
  (void)__blecb_objinit_impl(self, keys ? &vmt : &vmt_no_keys);
  self->base.info = (ble_hci_info_t) {
    .features     = BLE_HCI_FEATURE_ENCRYPTION,
    .acl_size     = 27U,
    .acl_count    = 4U,
    .receive_size = 28U,
    .links        = 2U
  };
  self->answer    = BLE_HCI_SUCCESS;
  self->inside    = NOTHING;
  self->script[0] = NOTHING;
  self->next      = 0U;
  self->processed = 0U;
}
