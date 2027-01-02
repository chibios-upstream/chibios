/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Keyboard report map and HID service layout.
 */
#include "ble_hid_keyboard.h"
#include <string.h>

static const uint8_t report_map[] = {
  0x05, 1, 0x09, 6, 0xA1, 1, 0x85, 1,
  0x05, 7, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0, 0x25, 1,
  0x75, 1, 0x95, 8, 0x81, 2, 0x75, 8, 0x95, 1, 0x81, 1,
  0x19, 0, 0x29, 0x65, 0x25, 0x65, 0x95, 6, 0x81, 0,
  0x05, 8, 0x19, 1, 0x29, 5, 0x25, 1,
  0x75, 1, 0x95, 5, 0x91, 2, 0x75, 3, 0x95, 1, 0x91, 1, 0xC0
};

void bleHidReset(ble_hid_keyboard_t *k) {

  *k = (ble_hid_keyboard_t) {.report_mode = true, .rearm = true};
}

void bleHidPause(ble_hid_keyboard_t *k) {

  if (memcmp(k->report, (uint8_t[8]) {0}, sizeof k->report)) {
    k->neutral = true;
  }
  memset(k->report, 0, sizeof k->report);
  k->rearm = true;
}

uint8_t bleHidSubscription(const ble_hid_keyboard_t *k) {

  return k->report_mode ? BLE_HID_REPORT : BLE_HID_BOOT;
}

bool bleHidReady(const ble_hid_keyboard_t *k, const ble_gatt_peer_t *peer, bool secure) {

  return secure && !k->suspended && (peer->subscriptions & bleHidSubscription(k));
}

static uint8_t read_input(const void *arg, uint8_t *out, size_t *n) {
  const ble_hid_keyboard_t *k = arg;

  *n = sizeof k->report;
  memcpy(out, k->report, *n);
  return 0U;
}

static uint8_t read_mode(const void *arg, uint8_t *out, size_t *n) {
  const ble_hid_keyboard_t *k = arg;

  *n = 1U;
  out[0] = k->report_mode;
  return 0U;
}

static uint8_t read_leds(const void *arg, uint8_t *out, size_t *n) {
  const ble_hid_keyboard_t *k = arg;

  *n = 1U;
  out[0] = k->leds;
  return 0U;
}

static uint8_t write_mode(void *arg, const uint8_t *data, size_t n) {
  ble_hid_keyboard_t *k = arg;

  if (n != 1U || data[0] > 1U) {
    return n != 1U ? 13U : 19U;
  }
  if (k->report_mode != data[0]) {
    bleHidPause(k);
    k->report_mode = data[0];
  }
  return 0U;
}

static uint8_t control(void *arg, const uint8_t *data, size_t n) {
  ble_hid_keyboard_t *k = arg;

  if (n != 1U || data[0] > 1U) {
    return n != 1U ? 13U : 19U;
  }
  if (!data[0]) {
    bleHidPause(k);
  }
  k->suspended = !data[0];
  return 0U;
}

static uint8_t write_leds(void *arg, const uint8_t *data, size_t n) {
  ble_hid_keyboard_t *k = arg;

  if (n != 1U) {
    return 13U;
  }
  k->leds = data[0] & 31U;
  return 0U;
}

static const ble_gatt_descriptor_t input_ref = {
  BLE_UUID16(0x2908), {(const uint8_t[]) {1, 1}, 2}
};
static const ble_gatt_descriptor_t output_ref = {
  BLE_UUID16(0x2908), {(const uint8_t[]) {1, 2}, 2}
};
static const ble_gatt_bytes_t info = {(const uint8_t[]) {0x11, 1, 0, 2}, 4};
static const ble_gatt_bytes_t map = {report_map, sizeof report_map};
#define INPUT_PROPS  (BLE_GATT_READ | BLE_GATT_NOTIFY)
#define OUTPUT_PROPS (BLE_GATT_READ | BLE_GATT_WRITE | BLE_GATT_COMMAND)
static const ble_gatt_characteristic_t values[] = {
  {BLE_UUID16(0x2A4A), BLE_GATT_READ, 0, true, .fixed = &info},
  {BLE_UUID16(0x2A4B), BLE_GATT_READ, 0, true, .fixed = &map},
  {BLE_UUID16(0x2A4C), BLE_GATT_COMMAND, 0, true, .write = control},
  {BLE_UUID16(0x2A4D), INPUT_PROPS, BLE_HID_REPORT, true,
   .read = read_input, .descriptor = &input_ref},
  {BLE_UUID16(0x2A4D), OUTPUT_PROPS, 0, true,
   .read = read_leds, .write = write_leds, .descriptor = &output_ref},
  {BLE_UUID16(0x2A4E), BLE_GATT_READ | BLE_GATT_COMMAND, 0, true,
   .read = read_mode, .write = write_mode},
  {BLE_UUID16(0x2A22), INPUT_PROPS, BLE_HID_BOOT, true, .read = read_input},
  {BLE_UUID16(0x2A32), OUTPUT_PROPS, 0, true, .read = read_leds, .write = write_leds}
};

uint16_t bleHidRegister(ble_gatt_db_t *db) {
  static const ble_gatt_service_t service = {
    BLE_UUID16(0x1812), values, sizeof values / sizeof values[0]
  };

  return bleGattRegister(db, &service);
}

size_t bleHidInput(ble_hid_keyboard_t *k, const ble_gatt_db_t *db, uint16_t base,
                   const ble_gatt_peer_t *peer, bool secure, const uint8_t report[8],
                   uint8_t out[BLE_ATT_MTU]) {
  const uint8_t zero[8] = {0};
  const uint8_t *data = k->neutral ? zero : report;
  uint16_t handle = base + (k->report_mode ? 8U : 17U);
  size_t n;

  if (!bleHidReady(k, peer, secure) || !base || handle < base ||
      (!k->neutral && !memcmp(k->report, data, sizeof k->report))) {
    return 0U;
  }
  n = bleGattNotify(db, peer, secure, handle, data, sizeof k->report, out);
  if (n) {
    memcpy(k->report, data, sizeof k->report);
    k->neutral = false;
  }
  return n;
}
