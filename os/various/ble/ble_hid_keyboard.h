/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * HID over GATT, report ID 1 and boot keyboard input/output.
 */

/**
 * @file    ble_hid_keyboard.h
 * @brief   HID over GATT keyboard profile.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_HID_KEYBOARD_H
#define BLE_HID_KEYBOARD_H

#include "ble_gatt.h"

#define BLE_HID_REPORT 1U
#define BLE_HID_BOOT   2U
#define BLE_HID_MASK   (BLE_HID_REPORT | BLE_HID_BOOT)

typedef struct {
  uint8_t report[8], leds;
  bool report_mode, suspended, neutral, rearm;
} ble_hid_keyboard_t;

/**
 * @brief   Registers the keyboard service and its report characteristics.
 * @note    Pass this keyboard as the context of bleGattReceive() for this peer.
 *          Call Reset on connect. The returned handle is the HID service base.
 *
 * @param[in,out] db       GATT database
 * @return                 Service base handle or zero on failure.
 *
 * @api
 */
uint16_t bleHidRegister(ble_gatt_db_t *db);

/**
 * @brief   Initializes per-connection keyboard state.
 *
 * @param[in,out] k        keyboard state
 *
 * @api
 */
void bleHidReset(ble_hid_keyboard_t *k);

/**
 * @brief   Schedules a neutral report when input resumes.
 *
 * @param[in,out] k        keyboard state
 *
 * @api
 */
void bleHidPause(ble_hid_keyboard_t *k);

/**
 * @brief   Selects the boot or report protocol subscription bit.
 *
 * @param[in] k            keyboard state
 * @return                 Required client configuration mask.
 *
 * @api
 */
uint8_t bleHidSubscription(const ble_hid_keyboard_t *k);

/**
 * @brief   Tests authorization, suspend state and input subscription.
 *
 * @param[in] k            keyboard state
 * @param[in] peer         connection-local GATT state
 * @param[in] secure       application authorization decision
 * @return                 True if this peer can receive input.
 *
 * @api
 */
bool bleHidReady(const ble_hid_keyboard_t *k, const ble_gatt_peer_t *peer, bool secure);

/**
 * @brief   Encodes a changed keyboard input report.
 * @note    Supply the desired 8-byte input (no report ID) only in a free ATT
 *          slot. After a pause a neutral report takes priority. Zero means no
 *          change.
 *
 * @param[in,out] k        last reported state and protocol mode
 * @param[in] db           registered database
 * @param[in] base         handle returned by bleHidRegister()
 * @param[in] peer         connection-local subscriptions
 * @param[in] secure       application authorization decision
 * @param[in] report       eight-byte input with modifiers and key usages
 * @param[out] out         ATT notification buffer
 * @return                 Notification size in bytes or zero.
 *
 * @api
 */
size_t bleHidInput(ble_hid_keyboard_t *k, const ble_gatt_db_t *db, uint16_t base,
                   const ble_gatt_peer_t *peer, bool secure, const uint8_t report[8],
                   uint8_t out[BLE_ATT_MTU]);
#endif

/** @} */
