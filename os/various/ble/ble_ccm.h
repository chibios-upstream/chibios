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
 * @file    ble_ccm.h
 * @brief   Encryption of link layer packets.
 * @details AES-CCM as the Bluetooth Core Specification uses it for the packets
 *          of an encrypted connection, Vol 6 Part E: a nonce of 13 octets made
 *          of the packet counter, the direction and the initialization vector,
 *          one octet of additional data, the first one of the packet header,
 *          and a message integrity check (MIC) of 4 octets.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_CCM_H
#define BLE_CCM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_aes.h"

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Size of the initialization vector in octets.
 */
#define BLE_CCM_IV_SIZE             8U

/**
 * @brief   Size of the MIC in octets.
 */
#define BLE_CCM_MIC_SIZE            4U

/**
 * @brief   Maximum size of a payload without the MIC, in octets.
 * @note    It is the limit of a connection without the data length extension.
 */
#define BLE_CCM_PAYLOAD_MAX         27U

/**
 * @brief   First packet counter that cannot be used.
 * @details The counter has 39 bits, after them a nonce would repeat.
 */
#define BLE_CCM_COUNTER_LIMIT       (UINT64_C(1) << 39)

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of the security parameters of an encrypted connection.
 * @note    The structure holds a secret, clear it with @p bleWipe() when the
 *          connection has ended.
 */
typedef struct {
  /**
   * @brief   Block encryption.
   */
  const ble_aes_t           *aes;
  /**
   * @brief   Session key, the most significant octet is the first.
   */
  uint8_t                   key[BLE_AES_KEY_SIZE];
  /**
   * @brief   Initialization vector, the part of the central is the first, both
   *          in the order of the octets in the packets.
   */
  uint8_t                   iv[BLE_CCM_IV_SIZE];
} ble_ccm_session_t;

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  bool bleCcmEncrypt(const ble_ccm_session_t *sp, uint64_t counter,
                     bool from_central, uint8_t header, uint8_t *data,
                     size_t n, size_t size);
  bool bleCcmDecrypt(const ble_ccm_session_t *sp, uint64_t counter,
                     bool from_central, uint8_t header, uint8_t *data,
                     size_t n, size_t size);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

#endif /* BLE_CCM_H */

/** @} */
