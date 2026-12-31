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
 * @file    support.c
 * @brief   Helpers shared by the tests of the controller base class.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ch.h"
#include "controller.h"

test_controller_c controller;
test_host_t host;
ble_controller_i *ctl;

const char *const calls[] = {
  [HOST_START]               = "start",
  [HOST_ADVERTISE]           = "advertise(2,1:0102030405C6,0030-0060,0102/03)",
  [HOST_ADVERTISE_STOP]      = "advertise_stop",
  [HOST_KEY_REPLY]           = "key_reply(1,"
                               "101112131415161718191A1B1C1D1E1F)",
  [HOST_KEY_REFUSE]          = "key_refuse(2)",
  [HOST_DISCONNECT]          = "disconnect(3,13)",
  [HOST_SEND]                = "send(4,1,212223)",
  [REPORT_COMPLETED]         = "completed(disconnect,00)",
  [REPORT_CONNECTED]         = "connected(5,1:0605040302C1,6,7,100)",
  [REPORT_DISCONNECTED]      = "disconnected(6,08)",
  [REPORT_RECEIVED]          = "received(7,1,3132)",
  [REPORT_RECEIVED_MORE]     = "received(8,0,33)",
  [REPORT_SENT]              = "sent(9,2)",
  [REPORT_KEY_WANTED]        = "key_wanted(10,4142434445464748,1234)",
  [REPORT_ENCRYPTION]        = "encryption(11,00,1)",
  [REPORT_ENCRYPTION_FAILED] = "encryption(12,06,0)",
  [REPORT_FAILED]            = "failed(03)"
};

const char *const names[] = {
  [BLE_HCI_START]            = "start",
  [BLE_HCI_ADVERTISE]        = "advertise",
  [BLE_HCI_ADVERTISE_STOP]   = "advertise_stop",
  [BLE_HCI_KEY_REPLY]        = "key_reply",
  [BLE_HCI_KEY_REFUSE]       = "key_refuse",
  [BLE_HCI_DISCONNECT]       = "disconnect"
};

/* Calls that have arrived at the controller and at the host.*/
static char arrived[512];
static size_t arrived_size;

/* State and events interface at the end of the last lock zone.*/
static ble_controller_state_t last_state;
static ble_controller_events_i *last_events;

/**
 * @brief   Tells if state and events interface are as the last lock zone has
 *          left them.
 *
 * @return              The answer.
 */
static bool is_unchanged(void) {

  return (controller.base.state == last_state) &&
         (controller.base.events == last_events);
}

/**
 * @brief   Compares and clears the calls that have arrived.
 *
 * @param[in] file      file of the check
 * @param[in] line      line of the check
 * @param[in] format    expected text, a format for @p printf()
 */
void test_calls(const char *file, int line, const char *format, ...) {
  char expected[256];
  va_list ap;
  int n;

  va_start(ap, format);
  n = vsnprintf(expected, sizeof expected, format, ap);
  va_end(ap);
  test_check((n >= 0) && ((size_t)n < sizeof expected), "text fits", file,
             line);
  if (strcmp(arrived, expected) != 0) {
    fprintf(stderr, "  expected: %s\n  actual:   %s\n", expected, arrived);
  }
  test_check(strcmp(arrived, expected) == 0, "calls", file, line);
  test_check(is_unchanged(), "state changed in lock zones only", file, line);
  arrived[0]   = '\0';
  arrived_size = 0U;
}

/**
 * @brief   Checks that a step ends in an assertion.
 *
 * @param[in] file      file of the check
 * @param[in] line      line of the check
 * @param[in] step      step
 * @param[in] expected  reason of the assertion
 */
void test_asserts(const char *file, int line, step_t step,
                  const char *expected) {
  const char *reason = kernel_catch(step);

  test_check(reason != NULL, "assertion", file, line);
  test_check(strcmp(reason, expected) == 0, reason, file, line);
}

/**
 * @brief   Sets the steps of the controller.
 *
 * @param[in] steps     steps, the last one is @p NOTHING
 */
void test_script(const step_t *steps) {
  size_t i = 0U;

  do {
    CHECK(i < ELEMENTS(controller.script));
    controller.script[i] = steps[i];
  } while (steps[i++] != NOTHING);
  controller.next = 0U;
}

/**
 * @brief   Makes a new controller and a new host.
 *
 * @param[in] state     state of the controller
 */
void begin(state_t state) {
  static const char *const texts[] = {
    [STOPPED]       = "",
    [STARTING]      = "start",
    [READY]         = "start completed(start,00)",
    [READY_NO_KEYS] = "start completed(start,00)",
    [BUSY]          = "start completed(start,00) disconnect(3,13)",
    [FAILED]        = "start completed(start,00) failed(03)",
    [FAILED_START]  = "start completed(start,03)"
  };

  kernel       = (test_kernel_t) {.interrupt = NOTHING};
  arrived[0]   = '\0';
  arrived_size = 0U;
  controller_objinit(&controller, state != READY_NO_KEYS);
  host_objinit(&host);
  ctl = oopGetIf(&controller.base, blec);
  zone_ends();

  if (state != STOPPED) {
    CHECK(perform(HOST_START) == BLE_HCI_SUCCESS);
  }
  if (state == FAILED_START) {
    PROCESS(REPORT_ERROR);
  }
  else if (state > STARTING) {
    PROCESS(REPORT_COMPLETED);
  }
  if (state == BUSY) {
    CHECK(perform(HOST_DISCONNECT) == BLE_HCI_SUCCESS);
  }
  if (state == FAILED) {
    PROCESS(REPORT_FAILED);
  }
  CHECK_CALLS(texts[state]);
  SCRIPT(NOTHING);
  controller.processed = 0U;
}

/**
 * @brief   Performs a step.
 *
 * @param[in] step      step
 * @return              The status, @p BLE_HCI_SUCCESS if the step has none.
 */
uint8_t perform(step_t step) {
  static const uint8_t data[] = {0x21U, 0x22U, 0x23U};
  static const uint8_t payload[] = {0x01U, 0x02U}, response[] = {0x03U};
  static const uint8_t key[] = {0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U,
                                0x16U, 0x17U, 0x18U, 0x19U, 0x1AU, 0x1BU,
                                0x1CU, 0x1DU, 0x1EU, 0x1FU};
  ble_hci_advertising_t advertising = {
    .type          = BLE_HCI_ADVERTISING_SCANNABLE,
    .own           = {.type   = BLE_HCI_ADDRESS_RANDOM,
                      .octets = {1U, 2U, 3U, 4U, 5U, 0xC6U}},
    .interval_min  = 0x0030U,
    .interval_max  = 0x0060U,
    .data          = payload,
    .data_size     = sizeof payload,
    .response      = response,
    .response_size = sizeof response
  };
  uint8_t status = BLE_HCI_SUCCESS;
  const ble_hci_info_t *info;
  unsigned before;

  switch (step) {
  case HOST_START:
    host.attached = true;
    status        = blecStart(ctl, &host.events);
    host.attached = status == BLE_HCI_SUCCESS;
    break;
  case HOST_START_NO_EVENTS:
    status = blecStart(ctl, NULL);
    break;
  case HOST_STOP:
    blecStop(ctl);
    host.attached = false;
    break;
  case HOST_PROCESS:
    blecProcess(ctl);
    break;
  case HOST_ADVERTISE:
    status = blecAdvertise(ctl, &advertising);
    break;
  case HOST_ADVERTISE_NO_PARAMETERS:
    status = blecAdvertise(ctl, NULL);
    break;
  case HOST_ADVERTISE_NO_DATA:
    advertising.data = NULL;
    status = blecAdvertise(ctl, &advertising);
    break;
  case HOST_ADVERTISE_NO_RESPONSE:
    advertising.response = NULL;
    status = blecAdvertise(ctl, &advertising);
    break;
  case HOST_ADVERTISE_STOP:
    status = blecAdvertiseStop(ctl);
    break;
  case HOST_SEND:
    status = blecSend(ctl, 4U, true, data, sizeof data);
    break;
  case HOST_SEND_NO_DATA:
    status = blecSend(ctl, 4U, true, NULL, sizeof data);
    break;
  case HOST_KEY_REPLY:
    status = blecKeyReply(ctl, 1U, key);
    break;
  case HOST_KEY_REPLY_NO_KEY:
    status = blecKeyReply(ctl, 1U, NULL);
    break;
  case HOST_KEY_REFUSE:
    status = blecKeyRefuse(ctl, 2U);
    break;
  case HOST_DISCONNECT:
    status = blecDisconnect(ctl, 3U, BLE_HCI_REMOTE_TERMINATED);
    break;
  case EXPECT_INFO:
    info = blecGetInfo(ctl);
    CHECK(info->features == BLE_HCI_FEATURE_ENCRYPTION);
    CHECK((info->acl_size == 27U) && (info->acl_count == 4U));
    CHECK((info->receive_size == 28U) && (info->links == 2U));
    break;
  case EXPECT_NOT_BUSY:
    CHECK(!controller.base.busy);
    break;
  case EXPECT_NO_WAKEUP:
    before = host.wakeups;
    __blecb_wakeup_x(&controller);
    CHECK(host.wakeups == before);
    break;
  case WAKEUP:
    __blecb_wakeup_x(&controller);
    break;
  case DISPOSE:
    boDispose(&controller);
    break;
  case NOTHING:
    break;
  default:
    (void)controller_report(&controller, step);
    break;
  }

  return status;
}

/**
 * @brief   Adds a call to those that have arrived.
 *
 * @param[in] format    text, a format for @p printf()
 */
void called(const char *format, ...) {
  size_t left;
  va_list ap;
  int n;

  if (arrived_size > 0U) {
    arrived[arrived_size++] = ' ';
  }
  left = sizeof arrived - arrived_size;
  va_start(ap, format);
  n = vsnprintf(&arrived[arrived_size], left, format, ap);
  va_end(ap);
  CHECK((n >= 0) && ((size_t)n + 1U < left));
  arrived_size += (size_t)n;
}

/**
 * @brief   Converts octets to text.
 *
 * @param[in] data      octets, not used if the size is zero
 * @param[in] size      number of octets, up to 31
 * @return              The text, valid for three calls.
 */
const char *hex(const uint8_t *data, size_t size) {
  static char text[3][64];
  static unsigned next;
  char *p;
  size_t i;

  CHECK(size < 32U);
  next = (next + 1U) % 3U;
  p    = text[next];
  p[0] = '\0';
  for (i = 0U; i < size; i++) {
    (void)snprintf(&p[2U * i], 3U, "%02X", data[i]);
  }

  return p;
}

/**
 * @brief   Tells if a lock zone is active, for the host that has no kernel.
 *
 * @return              The answer.
 */
bool is_locked(void) {

  return kernel.locked;
}

/**
 * @brief   A lock zone begins, nothing may have changed before it.
 */
void zone_begins(void) {

  CHECK(is_unchanged());
}

/**
 * @brief   A lock zone ends.
 */
void zone_ends(void) {

  last_state  = controller.base.state;
  last_events = controller.base.events;
}
