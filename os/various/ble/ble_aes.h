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
 * @file    ble_aes.h
 * @brief   AES-128 block encryption for the BLE stack.
 * @details The stack needs one primitive of a block cipher, the encryption of
 *          a single block with AES-128. The modules that use it get it as a
 *          @p ble_aes_t object, so it can be the software implementation of
 *          this module or a peripheral.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_AES_H
#define BLE_AES_H

#include <stdbool.h>
#include <stdint.h>

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Size of an AES block in octets.
 */
#define BLE_AES_BLOCK_SIZE          16U

/**
 * @brief   Size of an AES-128 key in octets.
 */
#define BLE_AES_KEY_SIZE            16U

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   Attributes of the functions of the software implementation.
 * @details The default is empty, the code is then placed like any other. A
 *          block takes about 10000 instructions on an RV32 core. On a device
 *          with a slow flash memory the build can define this macro to run
 *          them from RAM, with a section that its linker script copies there.
 *          In the linker scripts of ChibiOS this is @p .ramtext:
 *          @code
 *          __attribute__((section(".ramtext"), noinline))
 *          @endcode
 * @note    The small inline functions do not have the attributes. Without
 *          optimization the compiler can leave them in the flash memory.
 */
#if !defined(BLE_AES_CODE) || defined(__DOXYGEN__)
#define BLE_AES_CODE
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of an AES-128 block encryption function.
 * @details The octets of the key and of the blocks are in the order of FIPS
 *          197, the most significant one is the first. Values in the packets
 *          of the link layer and of the security manager have the opposite
 *          order.
 * @note    The function is synchronous, the buffers are not used after the
 *          return. The functions that use it can be called only in the
 *          contexts in which it can be called.
 * @note    The buffers can have any alignment. A function that needs aligned
 *          words has to copy them.
 *
 * @param[in] arg       argument of the @p ble_aes_t object
 * @param[in] key       pointer to the key, @p BLE_AES_KEY_SIZE octets
 * @param[in] in        pointer to the plaintext, @p BLE_AES_BLOCK_SIZE octets
 * @param[out] out      pointer to the buffer for the ciphertext, @p
 *                      BLE_AES_BLOCK_SIZE octets, it can be the same as @p in
 * @return              The operation status.
 * @retval true         If the block has been encrypted.
 * @retval false        If the encryption failed, the contents of @p out are
 *                      not specified.
 */
typedef bool (*ble_aes_encrypt_t)(void *arg, const uint8_t *key,
                                  const uint8_t *in, uint8_t *out);

/**
 * @brief   Type of an AES-128 block encryption object.
 */
typedef struct {
  /**
   * @brief   Block encryption function.
   */
  ble_aes_encrypt_t         encrypt;
  /**
   * @brief   Argument of the function, for example a driver.
   */
  void                      *arg;
} ble_aes_t;

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  bool bleAesEncrypt(void *arg, const uint8_t *key,
                     const uint8_t *in, uint8_t *out);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

#endif /* BLE_AES_H */

/** @} */
