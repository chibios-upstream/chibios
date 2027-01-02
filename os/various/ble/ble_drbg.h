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
 * @file    ble_drbg.h
 * @brief   Random numbers from a secret seed.
 * @details The CTR_DRBG of NIST SP 800-90A with AES-128 and without derivation
 *          function, for devices that have no hardware random number generator.
 *          All that is random in its output comes from the seed: who knows the
 *          seed knows the output, and the same seed gives the same output.
 *          Calls for the same generator must not overlap.<br>
 *          The first seed of a device comes from a good source of random
 *          numbers outside of it, over a connection that nobody else can
 *          listen to. It is different for each device and no copy is kept.
 *          Serial numbers, timers and erased or uninitialized memory are not a
 *          seed.<br>
 *          After that each seed makes the next one. The generator does not
 *          know where they are stored, its user has to do these steps at each
 *          start of the device, and whenever the generator needs a new seed:
 *          -# Read the seed from the storage, call @p bleDrbgInstantiate().
 *          -# Take the next seed, it is the output of the first call of
 *             @p bleDrbgGenerate() with @p BLE_DRBG_SEED_SIZE octets. Store it
 *             and wait until a loss of power cannot remove it any more.
 *          -# Erase all other seeds in the storage and wait until this is
 *             complete. These are also copies, seeds of earlier starts, and
 *             records that are replaced, damaged or marked as deleted.
 *          -# Clear the copies of both seeds in RAM with @p bleWipe().
 *          .
 *          Use the generator for other things only after the last step, and
 *          not at all if a step has failed. Then the storage never has a seed
 *          that was used for more than making the next one:
 *          - If the power fails before step 3 is complete, the storage has the
 *            old seed, the next one or both. The next start can take any of
 *            them and does all steps again.
 *          - After step 3 only the next seed is left. It is not enough that
 *            the storage returns the newest seed while old ones are still in
 *            the memory. If a loss of power or an error in the memory damages
 *            the newest one later, the storage returns an old one, and the
 *            device repeats its output.
 *          .
 *          The storage must recognize a seed that is incomplete or damaged and
 *          must not return it. An earlier copy of the storage must not be
 *          written back. A device without a seed must not pair and must not
 *          encrypt a connection, it needs a new first seed. The stored seed is
 *          as secret as the keys of the bonded devices.<br>
 *          With a seed that it has used before a device makes the same private
 *          keys and nonces again. Pairing and encryption are only secure if
 *          these are new.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_DRBG_H
#define BLE_DRBG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_aes.h"

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Size of a seed in octets.
 */
#define BLE_DRBG_SEED_SIZE          (BLE_AES_KEY_SIZE + BLE_AES_BLOCK_SIZE)

/**
 * @brief   Maximum number of octets for a call of @p bleDrbgGenerate().
 */
#define BLE_DRBG_REQUEST_MAX        65536U

/**
 * @brief   Maximum number of calls of @p bleDrbgGenerate() with a seed.
 * @note    The limit of the standard is higher, 2^48.
 */
#define BLE_DRBG_REQUESTS_MAX       0x7FFFFFFFU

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
 * @brief   Type of a random number generator.
 * @note    The structure holds secrets. One that is all zero is not
 *          instantiated and returns no numbers.
 */
typedef struct {
  /**
   * @brief   Block encryption.
   */
  const ble_aes_t           *aes;
  /**
   * @brief   Key.
   */
  uint8_t                   key[BLE_AES_KEY_SIZE];
  /**
   * @brief   Last counter block, V in the standard.
   */
  uint8_t                   v[BLE_AES_BLOCK_SIZE];
  /**
   * @brief   Number of the next request, zero if there is no seed.
   */
  uint32_t                  request;
} ble_drbg_t;

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  bool bleDrbgInstantiate(ble_drbg_t *drbgp, const ble_aes_t *aes,
                          const uint8_t *seed);
  bool bleDrbgGenerate(ble_drbg_t *drbgp, uint8_t *out, size_t n);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

#endif /* BLE_DRBG_H */

/** @} */
