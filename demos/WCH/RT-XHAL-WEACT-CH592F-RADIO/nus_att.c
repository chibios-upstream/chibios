/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Application profile. Only the portable server interprets ATT opcodes.
 */
#include "nus_att.h"
#if defined(NUS_SECURE)
#include "ble_secure.h"
#endif
#include <string.h>

#define UART_UUID(id) BLE_UUID128(0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0, \
                                  0x93, 0xF3, 0xA3, 0xB5, id, 0, 0x40, 0x6E)

typedef struct {
  uint8_t *data;
  size_t size;
} uart_output_t;

static bool authorized(void) {

#if defined(NUS_SECURE)
  return scDataAllowed();
#else
  return true;
#endif
}

static uint8_t write_uart(void *arg, const uint8_t *data, size_t n) {
  uart_output_t *out = arg;

  if ((n == 0U) || (n > NUS_CAPACITY)) {
    return 0x0DU;
  }
  memcpy(out->data, data, n);
  out->size = n;
  return 0U;
}

static const ble_gatt_characteristic_t serial[] = {
  {UART_UUID(2), BLE_GATT_WRITE | BLE_GATT_COMMAND, 0, true, NULL, write_uart, NULL, NULL, NULL},
  {UART_UUID(3), BLE_GATT_NOTIFY, NUS_SUBSCRIBE, true, NULL, NULL, NULL, NULL, NULL}
};
static const ble_gatt_service_t uart = {UART_UUID(1), serial, 2};

#if defined(NUS_GENERAL)
#define BATTERY_HANDLE 15U
/* Probe-powered board. Replace this example value from the owner thread
   when a board has a fuel gauge. No ADC or voltage conversion is assumed. */
static uint8_t level = 80U;

static uint8_t read_level(const void *arg, uint8_t *out, size_t *n) {

  (void)arg;
  *n = 1U;
  out[0] = level;
  return 0U;
}

bool nusSetBattery(nus_att_t *att, unsigned percent) {

  if (percent > 100U) {
    return false;
  }
  if (level != percent) {
    level = (uint8_t)percent;
    att->battery_pending = authorized() &&
                           (att->gatt.subscriptions & BATTERY_SUBSCRIBE);
  }
  return true;
}

#if defined(DEMO_CH572)
#define UART_NAME "CH57UART"
#else
#define UART_NAME "CH59UART"
#endif

const ble_gap_config_t nusGap = {UART_NAME, 0U, UART_UUID(1), 12U, 24U, 0};
static const ble_gatt_service_t gap = BLE_GAP_SERVICE(&nusGap);
static const ble_gatt_service_t gatt = {BLE_UUID16(0x1801), NULL, 0};
static const ble_gatt_characteristic_t battery_level = {
  BLE_UUID16(0x2A19), BLE_GATT_READ | BLE_GATT_NOTIFY,
  BATTERY_SUBSCRIBE, true, read_level, NULL, NULL, NULL, NULL
};
static const ble_gatt_service_t battery = {BLE_UUID16(0x180F), &battery_level, 1};
static ble_gatt_attribute_t attributes[16];
#else
static ble_gatt_attribute_t attributes[6];
#endif
static ble_gatt_db_t db;

bool nusProfileInit(void) {
  ble_gatt_db_t next = {.attributes = attributes,
                        .capacity = sizeof attributes / sizeof attributes[0]};

  /* Keep bonded clients' UART/GAP/GATT handles stable. Publish only a
     complete, validated database. The directed lab peer needs UART only. */
  if (bleGattRegister(&next, &uart) != 1U) {
    return false;
  }
#if defined(NUS_GENERAL)
  if ((bleGattRegister(&next, &gap) != 7U) ||
      (bleGattRegister(&next, &gatt) != 12U) ||
      (bleGattRegister(&next, &battery) != 13U)) {
    return false;
  }
#endif
  db = next;
  return true;
}

int nusAttReceive(nus_att_t *att, const uint8_t *req, size_t n,
                  uint8_t data[NUS_CAPACITY]) {
  uart_output_t output = {data, 0};
  uint8_t before = att->gatt.subscriptions;
  int result;

  result = bleGattReceive(&db, &att->gatt, authorized(), &output, req, n);
  if (att->gatt.subscriptions != before) {
    if (!(att->gatt.subscriptions & BATTERY_SUBSCRIBE)) {
      att->battery_pending = false;
    }
#if defined(NUS_SECURE)
    scSubscribe(att->gatt.subscriptions);
#endif
  }
  return result < 0 ? result : (int)output.size;
}

size_t nusAttResponse(nus_att_t *att, uint8_t out[ATT_MTU]) {
  size_t n = bleGattResponse(&att->gatt, out);

#if defined(NUS_GENERAL)
  if (!n && att->battery_pending) {
    n = bleGattNotify(&db, &att->gatt, authorized(), BATTERY_HANDLE,
                      &level, 1U, out);
    att->battery_pending = false;
  }
#endif
  return n;
}

size_t nusAttNotify(const nus_att_t *att, const uint8_t *data, size_t n,
                    uint8_t out[ATT_MTU]) {

  return bleGattNotify(&db, &att->gatt, authorized(), NUS_TX_HANDLE, data, n, out);
}
