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

#include <stdbool.h>
#include <stddef.h>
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

/**
 * @brief   Clears a buffer that held a secret.
 * @details The compiler cannot leave the stores out, not even if the buffer
 *          is not used any more.
 *
 * @param[out] p        pointer to the buffer
 * @param[in] n         number of octets
 *
 * @xclass
 */
static inline void bleWipe(void *p, size_t n) {
  volatile uint8_t *bp = (volatile uint8_t *)p;

  while (n > 0U) {
    *bp++ = 0U;
    n--;
  }
}

/**
 * @brief   Compares two buffers in constant time.
 * @details The time does not depend on the place or the number of the
 *          differences.
 *
 * @param[in] ap        pointer to the first buffer
 * @param[in] bp        pointer to the second buffer
 * @param[in] n         number of octets
 * @return              The result of the comparison.
 * @retval true         If the buffers are equal.
 * @retval false        If the buffers differ.
 *
 * @xclass
 */
static inline bool bleSame(const uint8_t *ap, const uint8_t *bp, size_t n) {
  volatile uint8_t diff = 0U;

  while (n > 0U) {
    diff |= (uint8_t)(*ap++ ^ *bp++);
    n--;
  }

  return diff == 0U;
}

#endif /* BLE_BYTES_H */

/** @} */
