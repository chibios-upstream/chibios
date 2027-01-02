/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Primary services, ATT reads, short writes and notifications. Adapted
 * from the CH592F UART demo. Handles index contiguous static storage.
 */
#include "ble_gatt.h"
#include <string.h>

enum { SERVICE, DECLARATION, VALUE, CCCD, DESCRIPTOR };
enum { INVALID_HANDLE = 1, NO_READ = 2, NO_WRITE = 3, INVALID_PDU = 4,
       AUTH_REQUIRED = 5, UNSUPPORTED = 6, BAD_OFFSET = 7, NOT_FOUND = 10, BAD_SIZE = 13,
       BAD_GROUP = 16, BAD_VALUE = 19 };

static const ble_uuid_t primary = BLE_UUID16(0x2800);
static const ble_uuid_t declaration = BLE_UUID16(0x2803);
static const ble_uuid_t config = BLE_UUID16(0x2902);

static uint16_t le16(const uint8_t *p) {

  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static void put16(uint8_t *p, uint16_t v) {

  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

static bool valid(const ble_uuid_t *id) {

  return (id->size == 2U) || (id->size == 16U);
}

static bool matches(const ble_uuid_t *id, const uint8_t *p, size_t n) {

  return (id->size == n) && (memcmp(id->bytes, p, n) == 0);
}

uint16_t bleGattRegister(ble_gatt_db_t *db, const ble_gatt_service_t *service) {
  unsigned i, total = 1U;
  uint16_t first;
  uint8_t mask;
  ble_gatt_attribute_t *a;

  if (!db || !db->attributes || !service || !valid(&service->uuid) ||
      (service->count && !service->values)) {
    return 0U;
  }
  mask = db->subscriptions;
  for (i = 0U; i < service->count; ++i) {
    const ble_gatt_characteristic_t *c = &service->values[i];
    unsigned bit = c->subscription;
    unsigned props = c->properties;

    if (!valid(&c->uuid) || (props == 0U) ||
        (props & ~(BLE_GATT_READ | BLE_GATT_COMMAND | BLE_GATT_WRITE | BLE_GATT_NOTIFY | BLE_GATT_INDICATE)) ||
        (((props & BLE_GATT_READ) != 0U) != !!(c->read || c->fixed)) ||
        (c->fixed && (c->read || !c->fixed->data || c->fixed->size > 512U)) ||
        (c->descriptor && (!valid(&c->descriptor->uuid) || !c->descriptor->bytes.data ||
                           c->descriptor->bytes.size > 512U)) ||
        ((props & BLE_GATT_INDICATE) && (props & BLE_GATT_NOTIFY)) ||
        (((props & (BLE_GATT_WRITE | BLE_GATT_COMMAND)) != 0U) != (c->write != NULL)) ||
        (((props & (BLE_GATT_NOTIFY | BLE_GATT_INDICATE)) != 0U) != (bit != 0U)) ||
        (bit & (bit - 1U)) || (bit & mask)) {
      return 0U;
    }
    mask |= bit;
    total += (bit ? 3U : 2U) + (c->descriptor != NULL);
  }
  if ((unsigned)db->count + total > db->capacity) {
    return 0U;
  }
  first = db->count + 1U;
  a = &db->attributes[db->count];
  *a++ = (ble_gatt_attribute_t) {&service->uuid, NULL, db->count + total, SERVICE};
  for (i = 0U; i < service->count; ++i) {
    const ble_gatt_characteristic_t *c = &service->values[i];

    *a++ = (ble_gatt_attribute_t) {&declaration, c, 0, DECLARATION};
    *a++ = (ble_gatt_attribute_t) {&c->uuid, c, 0, VALUE};
    if (c->subscription) {
      *a++ = (ble_gatt_attribute_t) {&config, c, 0, CCCD};
    }
    if (c->descriptor) {
      *a++ = (ble_gatt_attribute_t) {&c->descriptor->uuid, c, 0, DESCRIPTOR};
    }
  }
  db->subscriptions = mask;
  db->count += total;
  return first;
}

static int error(ble_gatt_peer_t *peer, unsigned op, unsigned handle, unsigned reason) {

  if ((op & 0x40U) == 0U) {
    peer->response[0] = 1U;
    peer->response[1] = (uint8_t)op;
    put16(peer->response + 2U, handle);
    peer->response[4] = (uint8_t)reason;
    peer->response_size = 5U;
  }
  return 0;
}

static unsigned config_value(const ble_gatt_characteristic_t *c) {

  return (c->properties & BLE_GATT_INDICATE) ? 2U : 1U;
}

static unsigned read_value(const ble_gatt_attribute_t *a, unsigned handle,
                           const ble_gatt_peer_t *peer, bool authenticated,
                           void *arg, size_t offset, uint8_t *out, size_t *size) {
  const ble_gatt_characteristic_t *c = a->value;
  unsigned result;

  if (a->kind >= VALUE && c->authenticated && !authenticated) {
    return AUTH_REQUIRED;
  }
  if (a->kind == DESCRIPTOR || (a->kind == VALUE && c->fixed)) {
    const ble_gatt_bytes_t *v = a->kind == DESCRIPTOR ? &c->descriptor->bytes : c->fixed;

    if (offset > v->size) {
      return BAD_OFFSET;
    }
    *size = v->size - offset;
    if (*size > BLE_ATT_MTU - 1U) {
      *size = BLE_ATT_MTU - 1U;
    }
    memcpy(out, v->data + offset, *size);
    return 0;
  }
  if (offset) {
    return BAD_OFFSET;
  }
  if (a->kind == SERVICE) {
    *size = a->uuid->size;
    memcpy(out, a->uuid->bytes, *size);
    return 0;
  }
  if (a->kind == DECLARATION) {
    out[0] = c->properties;
    put16(out + 1, handle + 1U);
    memcpy(out + 3, c->uuid.bytes, c->uuid.size);
    *size = c->uuid.size + 3U;
    return 0;
  }
  if (a->kind == CCCD) {
    put16(out, (peer->subscriptions & c->subscription) ? config_value(c) : 0U);
    *size = 2U;
    return 0;
  }
  if (!c->read) {
    return NO_READ;
  }
  *size = 0U;
  result = c->read(c->read_context ? c->read_context : arg, out, size);
  return *size > BLE_ATT_MTU - 1U ? BAD_SIZE : result;
}

static int discover(const ble_gatt_db_t *db, ble_gatt_peer_t *peer, bool authenticated,
                    void *arg, const uint8_t *req, size_t n) {
  unsigned op = req[0], first, last, h, width = 0U;
  unsigned pos = op == 6U ? 1U : 2U;
  uint8_t *out = peer->response;

  if ((n < 5U) || ((op == 4U) && (n != 5U)) || ((op == 6U) && (n < 7U)) ||
      (((op == 8U) || (op == 16U)) && (n != 7U) && (n != 21U))) {
    return error(peer, op, 0, INVALID_PDU);
  }
  first = le16(req + 1);
  last = le16(req + 3);
  if ((first == 0U) || (first > last)) {
    return error(peer, op, first, INVALID_HANDLE);
  }
  if ((op == 16U) && ((n != 7U) || ((le16(req + 5) != 0x2800U) &&
                                     (le16(req + 5) != 0x2801U)))) {
    return error(peer, op, first, BAD_GROUP);
  }
  out[0] = op + 1U;
  for (h = first; h <= last && h <= db->count; ++h) {
    const ble_gatt_attribute_t *a = &db->attributes[h - 1U];
    const ble_uuid_t *type = a->kind == SERVICE ? &primary : a->uuid;
    uint8_t entry[BLE_ATT_MTU];
    unsigned len;

    put16(entry, h);
    if (op == 4U) {
      len = 2U + type->size;
      memcpy(entry + 2, type->bytes, type->size);
    }
    else if (op == 8U) {
      uint8_t value[BLE_ATT_MTU - 1U];
      size_t size;
      unsigned result;

      if (!matches(type, req + 5, n - 5U)) {
        continue;
      }
      result = read_value(a, h, peer, authenticated, arg, 0U, value, &size);
      if (result) {
        if (width) {
          break;
        }
        return error(peer, op, h, result);
      }
      if (size > BLE_ATT_MTU - 4U) {
        size = BLE_ATT_MTU - 4U;
      }
      len = 2U + size;
      memcpy(entry + 2, value, size);
    }
    else {
      if ((a->kind != SERVICE) || (le16(req + 5) != 0x2800U)) {
        continue;
      }
      put16(entry + 2, a->end);
      len = 4U;
      if (op == 6U) {
        if (!matches(a->uuid, req + 7, n - 7U)) {
          continue;
        }
      }
      else {
        memcpy(entry + 4, a->uuid->bytes, a->uuid->size);
        len += a->uuid->size;
      }
    }
    if ((width && (len != width)) || (pos + len > BLE_ATT_MTU)) {
      break;
    }
    width = len;
    memcpy(out + pos, entry, len);
    pos += len;
  }
  if (!width) {
    return error(peer, op, first, NOT_FOUND);
  }
  if (op != 6U) {
    out[1] = op == 4U ? (width == 4U ? 1U : 2U) : width;
  }
  peer->response_size = pos;
  return 0;
}

int bleGattReceive(const ble_gatt_db_t *db, ble_gatt_peer_t *peer,
                   bool authenticated, void *arg, const uint8_t *p, size_t n) {
  unsigned op, h, result;
  const ble_gatt_attribute_t *a;
  const ble_gatt_characteristic_t *c;

  if (!n || n > BLE_ATT_MTU) {
    return -1;
  }
  op = p[0];
  if ((op & 0x40U) && (op != 0x52U)) {
    return 0;
  }
  if ((op != 0x52U) && peer->response_size) {
    return -1;
  }
  switch (op) {
  case 2U:
    if ((n != 3U) || (le16(p + 1) < BLE_ATT_MTU)) {
      return error(peer, op, 0, INVALID_PDU);
    }
    peer->response[0] = 3U;
    put16(peer->response + 1, BLE_ATT_MTU);
    peer->response_size = 3U;
    return 0;
  case 4U: case 6U: case 8U: case 16U:
    return discover(db, peer, authenticated, arg, p, n);
  case 0x1EU: /* Handle Value Confirmation has no response. */
    return 0;
  case 0x0AU: case 0x0CU: case 0x12U: case 0x52U:
    break;
  default:
    return error(peer, op, 0, UNSUPPORTED);
  }
  if (n < 3U || (op == 0x0AU && n != 3U) || (op == 0x0CU && n != 5U)) {
    return error(peer, op, 0, INVALID_PDU);
  }
  h = le16(p + 1);
  if (!h || (h > db->count)) {
    return error(peer, op, h, INVALID_HANDLE);
  }
  a = &db->attributes[h - 1U];
  c = a->value;
  if (op == 0x0AU || op == 0x0CU) {
    size_t size;

    result = read_value(a, h, peer, authenticated, arg, op == 0x0CU ? le16(p + 3) : 0U,
                        peer->response + 1, &size);
    if (result) {
      return error(peer, op, h, result);
    }
    peer->response[0] = op + 1U;
    peer->response_size = size + 1U;
    return 0;
  }
  if ((a->kind != VALUE) && (a->kind != CCCD)) {
    return error(peer, op, h, NO_WRITE);
  }
  if (c->authenticated && !authenticated) {
    return error(peer, op, h, AUTH_REQUIRED);
  }
  if (a->kind == CCCD) {
    if (op != 0x12U) {
      return 0;
    }
    if (n != 5U) {
      return error(peer, op, h, BAD_SIZE);
    }
    if (le16(p + 3) && le16(p + 3) != config_value(c)) {
      return error(peer, op, h, BAD_VALUE);
    }
    if (p[3]) {
      peer->subscriptions |= c->subscription;
    }
    else {
      peer->subscriptions &= ~c->subscription;
    }
  }
  else {
    if (!(c->properties & (op == 0x12U ? BLE_GATT_WRITE : BLE_GATT_COMMAND))) {
      return error(peer, op, h, NO_WRITE);
    }
    result = c->write(arg, p + 3, n - 3U);
    if (result) {
      return error(peer, op, h, result);
    }
  }
  if (op == 0x12U) {
    peer->response[0] = 0x13U;
    peer->response_size = 1U;
  }
  return 0;
}

size_t bleGattResponse(ble_gatt_peer_t *peer, uint8_t out[BLE_ATT_MTU]) {
  size_t n = peer->response_size;

  memcpy(out, peer->response, n);
  peer->response_size = 0U;
  return n;
}

size_t bleGattNotify(const ble_gatt_db_t *db, const ble_gatt_peer_t *peer,
                     bool authenticated, uint16_t handle, const uint8_t *data,
                     size_t n, uint8_t out[BLE_ATT_MTU]) {
  const ble_gatt_attribute_t *a;

  if (!handle || handle > db->count || !n || n > BLE_ATT_VALUE_MAX) {
    return 0U;
  }
  a = &db->attributes[handle - 1U];
  if ((a->kind != VALUE) || !(a->value->properties & BLE_GATT_NOTIFY) ||
      !(a->value->subscription & peer->subscriptions) ||
      (a->value->authenticated && !authenticated)) {
    return 0U;
  }
  out[0] = 0x1BU;
  put16(out + 1, handle);
  memcpy(out + 3, data, n);
  return n + 3U;
}
