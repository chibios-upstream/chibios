/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Fixed-storage GATT server. No kernel, radio, or service dependencies.
 */

/**
 * @file    ble_gatt.h
 * @brief   Fixed-capacity GATT database and ATT server.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_GATT_H
#define BLE_GATT_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define BLE_ATT_MTU            23U
#define BLE_ATT_VALUE_MAX      (BLE_ATT_MTU - 3U)
#define BLE_GATT_READ          0x02U
#define BLE_GATT_COMMAND       0x04U
#define BLE_GATT_WRITE         0x08U
#define BLE_GATT_NOTIFY        0x10U
#define BLE_GATT_INDICATE      0x20U
/* All UUID bytes are in ATT wire order. */
#define BLE_UUID16(v)          {2U, {(uint8_t)(v), (uint8_t)((v) >> 8)}}
#define BLE_UUID128(...)       {16U, {__VA_ARGS__}}

typedef struct {
  uint8_t size;
  uint8_t bytes[16];
} ble_uuid_t;

/* Return an ATT error code, or zero on success. The read callback receives
   BLE_ATT_MTU - 1 writable bytes. Input pointers expire on return. */
typedef uint8_t (*ble_read_cb_t)(const void *arg, uint8_t *out, size_t *size);
typedef uint8_t (*ble_write_cb_t)(void *arg, const uint8_t *data, size_t size);

/* Static values and optional read-only descriptors support Read Blob.
   Descriptor access inherits the characteristic's security requirement. */
typedef struct {
  const uint8_t *data;
  uint16_t size;
} ble_gatt_bytes_t;

typedef struct {
  ble_uuid_t uuid;
  ble_gatt_bytes_t bytes;
} ble_gatt_descriptor_t;

typedef struct {
  ble_uuid_t uuid;
  uint8_t properties;
  uint8_t subscription; /* One unique bit per notifiable value, else zero. */
  bool authenticated;   /* Applies to the value and its CCCD. */
  ble_read_cb_t read;
  ble_write_cb_t write;
  const void *read_context; /* Optional override for reads, e.g. GAP config. */
  const ble_gatt_bytes_t *fixed;  /* Alternative to the read callback. */
  const ble_gatt_descriptor_t *descriptor;
} ble_gatt_characteristic_t;

typedef struct {
  ble_uuid_t uuid;
  const ble_gatt_characteristic_t *values;
  uint8_t count;
} ble_gatt_service_t;

typedef struct {
  const ble_uuid_t *uuid;
  const ble_gatt_characteristic_t *value;
  uint16_t end;
  uint8_t kind;
} ble_gatt_attribute_t;

typedef struct {
  ble_gatt_attribute_t *attributes;
  uint16_t capacity, count;
  uint8_t subscriptions;
} ble_gatt_db_t;

typedef struct {
  uint8_t subscriptions;
  uint8_t response_size;
  uint8_t response[BLE_ATT_MTU];
} ble_gatt_peer_t;

/**
 * @brief   Appends a primary service in handle order.
 * @note    Initialize a zeroed database with caller-owned attributes and
 *          capacity. Register static primary services in handle order before
 *          serving clients. Returns the service handle or zero without
 *          modifying the DB on failure. Definitions and storage must outlive
 *          every peer.
 *
 * @param[in,out] db       database with caller-owned attribute storage
 * @param[in] service      persistent service and characteristic definitions
 * @return                 First service handle or zero on failure.
 *
 * @api
 */
uint16_t bleGattRegister(ble_gatt_db_t *db, const ble_gatt_service_t *service);

/**
 * @brief   Handles one complete ATT request or command.
 * @note    One peer per connection, initially zeroed. Pass true for
 *          authenticated only after link security and application access policy
 *          are satisfied. Negative result means invalid framing or a
 *          conflicting request.
 * @details Drain pending responses using bleGattResponse() before accepting a
 *          new request.
 *
 * @param[in] db           registered service database
 * @param[in,out] peer     connection-local state
 * @param[in] authenticated whether access to protected attributes is allowed
 * @param[in] arg          service callback context
 * @param[in] p            ATT opcode and parameters
 * @param[in] n            ATT length in bytes
 * @return                 Handler status or a negative value on invalid input.
 *
 * @api
 */
int bleGattReceive(const ble_gatt_db_t *db, ble_gatt_peer_t *peer,
                   bool authenticated, void *arg, const uint8_t *p, size_t n);

/**
 * @brief   Takes the pending ATT response for this peer.
 *
 * @param[in,out] peer     peer response queue
 * @param[out] out         ATT buffer of at least BLE_ATT_MTU bytes
 * @return                 Bytes written or zero if no response is pending.
 *
 * @api
 */
size_t bleGattResponse(ble_gatt_peer_t *peer, uint8_t out[BLE_ATT_MTU]);

/**
 * @brief   Encodes a notification after checking permissions and subscription.
 *
 * @param[in] db           registered database
 * @param[in] peer         current peer state
 * @param[in] authenticated whether protected data may be sent
 * @param[in] handle       characteristic value handle
 * @param[in] data         value to publish
 * @param[in] n            value size, at most BLE_ATT_VALUE_MAX
 * @param[out] out         notification PDU including opcode and handle
 * @return                 PDU size or zero when the value cannot be sent.
 *
 * @api
 */
size_t bleGattNotify(const ble_gatt_db_t *db, const ble_gatt_peer_t *peer,
                     bool authenticated, uint16_t handle, const uint8_t *data,
                     size_t n, uint8_t out[BLE_ATT_MTU]);
#endif

/** @} */
