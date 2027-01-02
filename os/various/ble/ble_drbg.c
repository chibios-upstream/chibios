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
 * @file    ble_drbg.c
 * @brief   Random numbers from a secret seed code.
 * @details The time depends on the number of octets, not on the seed or on the
 *          state, if the block encryption has this property too.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#include <string.h>

#include "ble_bytes.h"
#include "ble_drbg.h"

/*===========================================================================*/
/* Module local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Module exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module local types.                                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Module local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Increments the counter block and encrypts it.
 *
 * @param[in,out] drbgp pointer to the generator
 * @param[out] out      pointer to the buffer for the block
 * @return              The operation status.
 * @retval false        If the block encryption failed.
 *
 * @notapi
 */
static bool drbg_next_block(ble_drbg_t *drbgp, uint8_t *out) {
  unsigned carry = 1U;
  unsigned i;

  /* The block is a secret, so there is no early end without a carry.*/
  for (i = BLE_AES_BLOCK_SIZE; i > 0U; i--) {
    carry += drbgp->v[i - 1U];
    drbgp->v[i - 1U] = (uint8_t)carry;
    carry >>= 8;
  }

  return drbgp->aes->encrypt(drbgp->aes->arg, drbgp->key, drbgp->v, out);
}

/**
 * @brief   Replaces the key and the counter block.
 * @details This is CTR_DRBG_Update of the standard. Earlier output cannot be
 *          computed from the new state.
 *
 * @param[in,out] drbgp pointer to the generator
 * @param[in] seed      pointer to @p BLE_DRBG_SEED_SIZE octets to add, or
 *                      @p NULL
 * @return              The operation status.
 * @retval false        If the block encryption failed.
 *
 * @notapi
 */
static bool drbg_update(ble_drbg_t *drbgp, const uint8_t *seed) {
  uint8_t temp[BLE_DRBG_SEED_SIZE];
  unsigned i;
  bool ok;

  ok = drbg_next_block(drbgp, temp) &&
       drbg_next_block(drbgp, temp + BLE_AES_BLOCK_SIZE);
  if (ok) {
    if (seed != NULL) {
      for (i = 0U; i < BLE_DRBG_SEED_SIZE; i++) {
        temp[i] ^= seed[i];
      }
    }
    memcpy(drbgp->key, temp, BLE_AES_KEY_SIZE);
    memcpy(drbgp->v, temp + BLE_AES_KEY_SIZE, BLE_AES_BLOCK_SIZE);
  }
  bleWipe(temp, sizeof temp);

  return ok;
}

/*===========================================================================*/
/* Module exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Starts a generator with a seed.
 * @note    The function does not clear the seed of the caller.
 *
 * @param[out] drbgp    pointer to the generator
 * @param[in] aes       pointer to the block encryption, the generator keeps it
 * @param[in] seed      pointer to the seed, @p BLE_DRBG_SEED_SIZE octets, the
 *                      rules for it are in ble_drbg.h
 * @return              The operation status.
 * @retval true         If the generator can be used.
 * @retval false        If the block encryption failed, the generator then
 *                      returns no numbers.
 *
 * @api
 */
bool bleDrbgInstantiate(ble_drbg_t *drbgp, const ble_aes_t *aes,
                        const uint8_t *seed) {

  memset(drbgp, 0, sizeof *drbgp);
  drbgp->aes = aes;
  if (!drbg_update(drbgp, seed)) {
    bleWipe(drbgp, sizeof *drbgp);
    return false;
  }
  drbgp->request = 1U;

  return true;
}

/**
 * @brief   Returns random numbers.
 * @note    The caller must not use the buffer if the function fails.
 *
 * @param[in,out] drbgp pointer to the generator
 * @param[out] out      pointer to the buffer
 * @param[in] n         number of octets, up to @p BLE_DRBG_REQUEST_MAX
 * @return              The operation status.
 * @retval true         If the buffer has been filled.
 * @retval false        If there is no seed, @p n is too large or the seed has
 *                      been used @p BLE_DRBG_REQUESTS_MAX times, the buffer
 *                      is then unchanged. Also if the block encryption
 *                      failed, the buffer and the generator are then cleared.
 *                      Except for a wrong @p n the generator needs a new
 *                      seed.
 *
 * @api
 */
bool bleDrbgGenerate(ble_drbg_t *drbgp, uint8_t *out, size_t n) {
  uint8_t block[BLE_AES_BLOCK_SIZE];
  size_t i, chunk;
  bool ok = true;

  if ((drbgp->request == 0U) || (drbgp->request > BLE_DRBG_REQUESTS_MAX) ||
      (n > BLE_DRBG_REQUEST_MAX)) {
    return false;
  }

  for (i = 0U; ok && (i < n); i += chunk) {
    chunk = (n - i < sizeof block) ? (n - i) : sizeof block;
    ok = drbg_next_block(drbgp, block);
    if (ok) {
      memcpy(out + i, block, chunk);
    }
  }
  bleWipe(block, sizeof block);

  if (!ok || !drbg_update(drbgp, NULL)) {
    bleWipe(out, n);
    bleWipe(drbgp, sizeof *drbgp);
    return false;
  }
  drbgp->request++;

  return true;
}

/** @} */
