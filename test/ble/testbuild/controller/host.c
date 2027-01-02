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
 * @file    host.c
 * @brief   Host that implements the events interface.
 * @details This file is built without the kernel header.
 */

#include "support.h"

/**
 * @brief   Performs the step of the test inside of an event.
 *
 * @param[in] ip        pointer to the events interface
 * @return              The host.
 */
static test_host_t *host_event(void *ip) {
  test_host_t *self = oopIfGetOwner(test_host_t, ip);
  step_t step = self->inside;

  CHECK(self->attached);
  CHECK(!is_locked());
  self->inside = NOTHING;
  self->status = perform(step);

  return self;
}

/* The methods of ble_controller_events_i, with the parameters that are
   described there.*/

static void host_wakeup(void *ip) {
  test_host_t *self = oopIfGetOwner(test_host_t, ip);

  CHECK(self->attached);
  CHECK(is_locked());
  self->wakeups++;
}

static void host_completed(void *ip, ble_hci_command_t command,
                           uint8_t status) {

  called("completed(%s,%02X)", names[command], status);
  (void)host_event(ip);
}

static void host_connected(void *ip, const ble_hci_connection_t *connection) {

  called("connected(%u,%u:%s,%u,%u,%u)", connection->handle,
         connection->peer.type, hex(connection->peer.octets, 6U),
         connection->interval, connection->latency, connection->timeout);
  (void)host_event(ip);
}

static void host_disconnected(void *ip, ble_hci_handle_t handle,
                              uint8_t reason) {

  called("disconnected(%u,%02X)", handle, reason);
  (void)host_event(ip);
}

static bool host_received(void *ip, ble_hci_handle_t handle, bool first,
                          const uint8_t *data, size_t size) {
  test_host_t *self;

  called("received(%u,%u,%s)", handle, (unsigned)first, hex(data, size));
  self = host_event(ip);
  if (self->refusals > 0U) {
    self->refusals--;
    return false;
  }

  return true;
}

static void host_sent(void *ip, ble_hci_handle_t handle, unsigned count) {

  called("sent(%u,%u)", handle, count);
  (void)host_event(ip);
}

static void host_key_wanted(void *ip, ble_hci_handle_t handle,
                            const uint8_t *random, uint16_t diversifier) {

  called("key_wanted(%u,%s,%04X)", handle, hex(random, 8U), diversifier);
  (void)host_event(ip);
}

static void host_encryption(void *ip, ble_hci_handle_t handle, uint8_t status,
                            bool enabled) {

  called("encryption(%u,%02X,%u)", handle, status, (unsigned)enabled);
  (void)host_event(ip);
}

static void host_failed(void *ip, uint8_t reason) {

  called("failed(%02X)", reason);
  (void)host_event(ip);
}

/**
 * @brief   Creates a host.
 *
 * @param[out] self     pointer to the host
 */
void host_objinit(test_host_t *self) {
  static const struct ble_controller_events_vmt vmt = {
    .instance_offset = offsetof(test_host_t, events),
    .wakeup          = host_wakeup,
    .completed       = host_completed,
    .connected       = host_connected,
    .disconnected    = host_disconnected,
    .received        = host_received,
    .sent            = host_sent,
    .key_wanted      = host_key_wanted,
    .encryption      = host_encryption,
    .failed          = host_failed
  };

  oopIfObjectInit(&self->events, &vmt);
  self->attached = false;
  self->refusals = 0U;
  self->wakeups  = 0U;
  self->inside   = NOTHING;
  self->status   = BLE_HCI_SUCCESS;
}
