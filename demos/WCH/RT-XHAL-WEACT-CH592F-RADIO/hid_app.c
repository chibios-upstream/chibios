/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * One physical key. Preserve the existing GATT handles and Mac bond.
 * Wired traffic is limited to provisioning, local pairing and diagnostics.
 */
#include "hid_app.h"
#include "ble_secure.h"
#include <string.h>

#if defined(CH570D)
#define HID_NAME "ChibiOS 570K"
#define PRODUCT_ID_LO 0x70
#elif defined(DEMO_CH572)
#define HID_NAME "ChibiOS 572K"
#define PRODUCT_ID_LO 0x72
#else
#define HID_NAME "ChibiOS Keys"
#define PRODUCT_ID_LO 0x92
#endif

static const ble_gap_config_t gap = {
  HID_NAME, 0x03C1, BLE_UUID16(0x1812), 12, 24, 0x180F
};
static const ble_gatt_service_t access = BLE_GAP_SERVICE(&gap);
static const ble_gatt_characteristic_t changed = {
  BLE_UUID16(0x2A05), BLE_GATT_INDICATE, 4, false, .read = NULL
};
static const ble_gatt_service_t gatt = {BLE_UUID16(0x1801), &changed, 1};
static const ble_gatt_bytes_t level = {(const uint8_t[]) {100}, 1};
static const ble_gatt_characteristic_t battery = {
  BLE_UUID16(0x2A19), BLE_GATT_READ | BLE_GATT_NOTIFY, 8, false, .fixed = &level
};
static const ble_gatt_service_t bas = {BLE_UUID16(0x180F), &battery, 1};
static const ble_gatt_bytes_t maker = {(const uint8_t *)"ChibiOS", 7};
static const ble_gatt_bytes_t pnp = {(const uint8_t[]) {1, 0xFF, 0xFF, PRODUCT_ID_LO, 5, 1, 0}, 7};
static const ble_gatt_characteristic_t info[] = {
  {BLE_UUID16(0x2A29), BLE_GATT_READ, 0, false, .fixed = &maker},
  {BLE_UUID16(0x2A50), BLE_GATT_READ, 0, false, .fixed = &pnp}
};
static const ble_gatt_service_t dis = {BLE_UUID16(0x180A), info, 2};
static ble_gatt_attribute_t attributes[39];
static ble_gatt_db_t db;

static int receive(void *arg, const uint8_t *p, size_t n) {
  hid_app_t *a = arg;
  uint8_t before = a->peer.subscriptions;
  int r = bleGattReceive(&db, &a->peer, scDataAllowed(), &a->key, p, n);
  uint8_t delta = before ^ a->peer.subscriptions;

  if (delta & bleHidSubscription(&a->key)) {
    bleHidPause(&a->key);
  }
  if (delta & BLE_HID_MASK) {
    scSubscribe(a->peer.subscriptions & BLE_HID_MASK);
  }
  return r;
}

static size_t transmit(void *arg, uint8_t out[BLE_ATT_MTU], uint16_t *token) {
  hid_app_t *a = arg;
  uint8_t report[8] = {0};
  size_t n = bleGattResponse(&a->peer, out);

  if (n || !scReady() || a->key.rearm) {
    return n;
  }
  if (a->down && !a->release) {
    report[2] = 4U; /* Physical key, usage A. */
  }
  n = bleHidInput(&a->key, &db, 19U, &a->peer, scDataAllowed(), report, out);
  if (n) {
    *token = 1U;
    ++a->queued;
    a->release = false;
  }
  return n;
}

static void acknowledged(void *arg, uint16_t token) {
  hid_app_t *a = arg;

  if (token == 1U) {
    ++a->acknowledged;
  }
}

static void reset_button(hid_app_t *a) {

  a->stable = 0U;
  a->armed = a->down = a->release = false;
  a->key.rearm = false;
}

static void sample_button(hid_app_t *a, uint32_t now) {
  bool pressed;

  if (a->key.rearm) {
    reset_button(a);
  }
  if (now - a->sampled < SC_TICKS(4000U)) {
    return;
  }
  a->sampled = now;
  pressed = a->pressed();
  if (!a->stable || a->sample != pressed) {
    a->sample = pressed;
    a->stable = 1U;
    return;
  }
  if (a->stable < 3U && ++a->stable < 3U) {
    return;
  }
  if (!pressed) {
    a->armed = true;
    /* Do not let a second press displace an unsent release. */
    if (a->key.report[2]) {
      a->release = true;
    }
  }
  a->down = a->armed && pressed;
}

static void status(const hid_app_t *a, bool ready) {
  const ble_ll_link_t *l = &a->controller.ll;

  if (!ready) {
    scPrint("state ready=0\n");
    return;
  }
  scPrint("state link=1 enc=1 auth=1 bonds=1 notify=1 ready=1 sc=1 store=1\n");
  scValue("notify queued=", a->queued);
  scValue(" ack=", a->acknowledged);
  scValue(" rx=", l->replies);
  scValue(" miss=", l->misses);
  scValue(" crc=", l->crc_errors);
  scValue(" dup=", l->duplicates);
  scValue(" late=", l->late);
  scPrint(" cancelled=0\n");
  scValue("hid mode=", a->key.report_mode);
  scValue(" interval=", a->controller.conn.timing.interval);
  scPrint("\n");
}

static bool poll_app(void *arg) {
  hid_app_t *a = arg;
  uint32_t now = HAL_LLD_GET_CNT_VALUE();
  bool ready = bleHidReady(&a->key, &a->peer, scDataAllowed());

  if (!scPoll(&a->controller, ready)) {
    return false;
  }
  if (ready && scReady()) {
    sample_button(a, now);
  }
  else {
    reset_button(a);
  }
  if ((now - a->printed) >= SC_TICKS(1000000U)) {
    a->printed = now;
    status(a, ready && scReady());
  }
  return true;
}

static void connected(void *arg, unsigned type, const uint8_t *address) {
  hid_app_t *a = arg;

  a->peer = (ble_gatt_peer_t) {0};
  bleHidReset(&a->key);
  reset_button(a);
  a->printed = a->sampled = HAL_LLD_GET_CNT_VALUE();
  a->queued = a->acknowledged = 0U;
  scConnect(&a->controller, type, address);
}

static void disconnected(void *arg) {
  hid_app_t *a = arg;

  scPrint("disconnected HID\n");
  scDisconnect(&a->controller);
  bleHidReset(&a->key);
  a->peer = (ble_gatt_peer_t) {0};
  reset_button(a);
}

static bool encrypted(void *arg) {
  hid_app_t *a = arg;
  uint8_t other = a->peer.subscriptions & ~BLE_HID_MASK;

  if (!scEncrypted(&a->peer)) {
    return false;
  }
  a->peer.subscriptions |= other;
  return true;
}

bool hidAppConfig(ble_peripheral_config_t *cfg) {
  static const ble_controller_ops_t ops = {
    .receive = {.att = receive, .smp = scSmp}, .transmit = transmit,
    .acknowledged = acknowledged, .crypto = &scCrypto, .key = scKey, .encrypted = encrypted
  };

  db = (ble_gatt_db_t) {.attributes = attributes, .capacity = 39U};
  if (bleGattRegister(&db, &access) != 1U || bleGattRegister(&db, &gatt) != 6U ||
      bleGattRegister(&db, &bas) != 10U || bleGattRegister(&db, &dis) != 14U ||
      bleHidRegister(&db) != 19U || db.count != 39U) {
    return false;
  }
  *cfg = (ble_peripheral_config_t) {
    .gap = &gap, .ops = &ops, .allow = scPeer, .connected = connected,
    .poll = poll_app, .disconnected = disconnected
  };
  scAdvertiser(cfg->address);
  return true;
}
