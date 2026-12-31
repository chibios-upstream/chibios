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
 * @file    ble_bytes.h
 * @brief   Byte string helpers of the BLE stack.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_BYTES_H
#define BLE_BYTES_H

#include <stdint.h>

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

/**
 * @brief   Reads a 16-bit value, least significant octet first.
 * @details The value can be at any address, fields of packets are not aligned.
 *
 * @param[in] p         pointer to the first of two octets
 * @return              The value.
 *
 * @xclass
 */
static inline uint16_t bleGet16(const uint8_t *p) {

  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

#endif /* BLE_BYTES_H */

/** @} */
