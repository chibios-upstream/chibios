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
 * @file    ble_ccm.c
 * @brief   Encryption of link layer packets code.
 * @details The time depends on the length of the packet, and on the result of
 *          the authentication. It does not depend on the key, on the payload
 *          or on the place of a difference in the MIC, if the block encryption
 *          has this property too.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#include <string.h>

#include "ble_bytes.h"
#include "ble_ccm.h"

/*===========================================================================*/
/* Module local definitions.                                                 */
/*===========================================================================*/

/* First octet of the block B0: additional data, a MIC of 4 octets and a length
   field of 2 octets.*/
#define B0_FLAGS                    0x49U

/* First octet of the counter blocks, a length field of 2 octets.*/
#define CTR_FLAGS                   0x01U

/* Octet of B0 and of the counter blocks with the direction, it is octet 4 of
   the nonce. Its other bits are the most significant ones of the packet
   counter.*/
#define DIRECTION_INDEX             5U
#define DIRECTION_FROM_CENTRAL      0x80U

/* Bits of the packet header that are authenticated. NESN, SN and MD can change
   when a packet is sent again.*/
#define HEADER_MASK                 0xE3U

/*===========================================================================*/
/* Module exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module local types.                                                       */
/*===========================================================================*/

/**
 * @brief   Type of the working storage for a packet.
 */
typedef struct {
  /**
   * @brief   Counter block.
   */
  uint8_t                   ctr[BLE_AES_BLOCK_SIZE];
  /**
   * @brief   Key stream.
   */
  uint8_t                   stream[BLE_AES_BLOCK_SIZE];
  /**
   * @brief   CBC-MAC, at the end the MIC in the first octets.
   */
  uint8_t                   mac[BLE_AES_BLOCK_SIZE];
  /**
   * @brief   Result, the buffer of the caller does not change before the end.
   */
  uint8_t                   text[BLE_CCM_PAYLOAD_MAX];
} ccm_work_t;

/*===========================================================================*/
/* Module local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Module local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Encrypts a block with the session key.
 *
 * @param[in] sp        pointer to the security parameters
 * @param[in] in        pointer to the plaintext block
 * @param[out] out      pointer to the ciphertext block, can be the same
 * @return              The operation status.
 * @retval false        If the block encryption failed.
 *
 * @notapi
 */
static bool ccm_encrypt_block(const ble_ccm_session_t *sp, const uint8_t *in,
                              uint8_t *out) {

  return sp->aes->encrypt(sp->aes->arg, sp->key, in, out);
}

/**
 * @brief   Encrypts or decrypts a payload and computes its MIC.
 *
 * @param[in] sp        pointer to the security parameters
 * @param[in] counter   packet counter
 * @param[in] from_central direction of the packet
 * @param[in] header    first octet of the packet header
 * @param[in] data      pointer to the payload
 * @param[in] n         size of the payload without the MIC
 * @param[in] decrypt   @p true if the payload is encrypted
 * @param[out] wp       pointer to the working storage
 * @return              The operation status.
 * @retval false        If the block encryption failed.
 *
 * @notapi
 */
static bool ccm_process(const ble_ccm_session_t *sp, uint64_t counter,
                        bool from_central, uint8_t header, const uint8_t *data,
                        size_t n, bool decrypt, ccm_work_t *wp) {
  size_t i, j;

  /* Counter block zero: flags, nonce and the block number in the last two
     octets.*/
  memset(wp->ctr, 0, sizeof wp->ctr);
  wp->ctr[0] = CTR_FLAGS;
  for (i = 1U; i <= DIRECTION_INDEX; i++) {
    wp->ctr[i] = (uint8_t)counter;
    counter >>= 8;
  }
  if (from_central) {
    wp->ctr[DIRECTION_INDEX] |= DIRECTION_FROM_CENTRAL;
  }
  memcpy(&wp->ctr[DIRECTION_INDEX + 1U], sp->iv, BLE_CCM_IV_SIZE);

  /* Block B0: flags, nonce and the size of the payload.*/
  memcpy(wp->mac, wp->ctr, sizeof wp->mac);
  wp->mac[0] = B0_FLAGS;
  wp->mac[BLE_AES_BLOCK_SIZE - 1U] = (uint8_t)n;
  if (!ccm_encrypt_block(sp, wp->mac, wp->mac)) {
    return false;
  }

  /* Block B1: the size of the additional data in two octets, then the data.*/
  wp->mac[1] ^= 1U;
  wp->mac[2] ^= header & HEADER_MASK;
  if (!ccm_encrypt_block(sp, wp->mac, wp->mac)) {
    return false;
  }

  for (i = 0U; i < n; i += BLE_AES_BLOCK_SIZE) {
    wp->ctr[BLE_AES_BLOCK_SIZE - 1U]++;
    if (!ccm_encrypt_block(sp, wp->ctr, wp->stream)) {
      return false;
    }
    for (j = 0U; (j < BLE_AES_BLOCK_SIZE) && (i + j < n); j++) {
      wp->text[i + j] = data[i + j] ^ wp->stream[j];
      wp->mac[j] ^= decrypt ? wp->text[i + j] : data[i + j];
    }
    if (!ccm_encrypt_block(sp, wp->mac, wp->mac)) {
      return false;
    }
  }

  /* The key stream of block zero is for the MIC.*/
  wp->ctr[BLE_AES_BLOCK_SIZE - 1U] = 0U;
  if (!ccm_encrypt_block(sp, wp->ctr, wp->stream)) {
    return false;
  }
  for (i = 0U; i < BLE_CCM_MIC_SIZE; i++) {
    wp->mac[i] ^= wp->stream[i];
  }

  return true;
}

/**
 * @brief   Checks the size of a packet and its counter.
 *
 * @param[in] counter   packet counter
 * @param[in] n         size of the payload without the MIC
 * @param[in] size      size of the buffer
 * @return              The result of the check.
 *
 * @notapi
 */
static bool ccm_is_valid(uint64_t counter, size_t n, size_t size) {

  return (counter < BLE_CCM_COUNTER_LIMIT) &&
         (n > 0U) && (n <= BLE_CCM_PAYLOAD_MAX) &&
         (size >= n + BLE_CCM_MIC_SIZE);
}

/*===========================================================================*/
/* Module exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Encrypts the payload of a packet and appends the MIC.
 * @note    Packets without a payload are not encrypted and do not count.
 * @note    NESN, SN and MD of the header are not authenticated, they can
 *          change when the packet is sent again.
 * @warning Two packets of a session with different contents must never have
 *          the same counter and direction, this can reveal both.
 * @warning Call the function once for each packet. To send a packet again,
 *          send the encrypted buffer again. A second call with the same
 *          counter restores the plaintext in the buffer and returns @p true.
 *
 * @param[in] sp        pointer to the security parameters
 * @param[in] counter   packet counter of the direction, it is less than
 *                      @p BLE_CCM_COUNTER_LIMIT
 * @param[in] from_central direction of the packet, @p true if the central
 *                      sends it
 * @param[in] header    first octet of the packet header
 * @param[in,out] data  pointer to the payload, on success to the encrypted
 *                      payload and the MIC
 * @param[in] n         size of the payload, 1 to @p BLE_CCM_PAYLOAD_MAX octets
 * @param[in] size      size of the buffer, at least @p n and
 *                      @p BLE_CCM_MIC_SIZE octets
 * @return              The operation status.
 * @retval true         If the packet has been encrypted.
 * @retval false        If a size or the counter is out of range or the block
 *                      encryption failed, the buffer is unchanged.
 *
 * @api
 */
bool bleCcmEncrypt(const ble_ccm_session_t *sp, uint64_t counter,
                   bool from_central, uint8_t header, uint8_t *data,
                   size_t n, size_t size) {
  ccm_work_t work;
  bool ok;

  if (!ccm_is_valid(counter, n, size)) {
    return false;
  }

  ok = ccm_process(sp, counter, from_central, header, data, n, false, &work);
  if (ok) {
    memcpy(data, work.text, n);
    memcpy(data + n, work.mac, BLE_CCM_MIC_SIZE);
  }
  bleWipe(&work, sizeof work);

  return ok;
}

/**
 * @brief   Authenticates a packet and decrypts its payload.
 *
 * @param[in] sp        pointer to the security parameters
 * @param[in] counter   packet counter of the direction, it is less than
 *                      @p BLE_CCM_COUNTER_LIMIT
 * @param[in] from_central direction of the packet, @p true if the central
 *                      sent it
 * @param[in] header    first octet of the packet header
 * @param[in,out] data  pointer to the encrypted payload and the MIC, on
 *                      success to the payload and the unchanged MIC
 * @param[in] n         size of the payload without the MIC, 1 to
 *                      @p BLE_CCM_PAYLOAD_MAX octets
 * @param[in] size      size of the buffer, at least @p n and
 *                      @p BLE_CCM_MIC_SIZE octets
 * @return              The operation status.
 * @retval true         If the packet is authentic and has been decrypted.
 * @retval false        If the MIC is wrong, a size or the counter is out of
 *                      range or the block encryption failed, the buffer is
 *                      unchanged.
 *
 * @api
 */
bool bleCcmDecrypt(const ble_ccm_session_t *sp, uint64_t counter,
                   bool from_central, uint8_t header, uint8_t *data,
                   size_t n, size_t size) {
  ccm_work_t work;
  bool ok;

  if (!ccm_is_valid(counter, n, size)) {
    return false;
  }

  ok = ccm_process(sp, counter, from_central, header, data, n, true,
                   &work) &&
       bleSame(work.mac, data + n, BLE_CCM_MIC_SIZE);
  if (ok) {
    memcpy(data, work.text, n);
  }
  bleWipe(&work, sizeof work);

  return ok;
}

/** @} */
