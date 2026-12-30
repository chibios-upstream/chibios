/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Conversion shared by the general peripheral and the directed lab peer.
 */

/**
 * @file    ble_packet_xhal.h
 * @brief   Translation between link layer events and radio operations.
 *
 * @addtogroup HAL_BLE_BINDINGS
 * @{
 */

#ifndef BLE_PACKET_XHAL_H
#define BLE_PACKET_XHAL_H

#include "ble_radio_xhal.h"
#include "ble_ll.h"

/**
 * @brief   Prepares the receive window and both replies of a connection event.
 * @details The prepared frames are copied, the reply callback only changes the
 *          header of the copy that it sends.
 *
 * @param[out] ep          event
 * @param[in] l            active link state
 * @param[in] window       receive window and channel
 * @param[in] maximum      longest payload accepted from the peer
 *
 * @api
 */
void bleRadioPrepareData(ble_radio_event_t *ep, const ble_ll_link_t *l,
                         const ble_ll_window_t *window, uint8_t maximum);

/**
 * @brief   Translates the outcome of an event for the controller.
 *
 * @param[in] ep           completed event
 * @return                 Link outcome borrowing the frame of the event.
 *
 * @api
 */
ble_ll_result_t bleRadioOutcome(const ble_radio_event_t *ep);

#endif

/** @} */
