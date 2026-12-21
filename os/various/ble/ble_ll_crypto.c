/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE Secure Connections peripheral encryption and retained-packet counters.
 */
#include "ble_ll_crypto.h"
#include "ble_bytes.h"
#include <string.h>

static bool begin(ble_ll_crypto_t *s, ble_ll_connection_t *conn,
                  const uint8_t *p, const uint8_t *ltk) {
  uint8_t skd[16], block[16], response[15] = {3, 13, 4};
  const ble_crypto_t *crypto = s->provider;
  bool ok = false;

  if (!crypto->random || !crypto->encrypt ||
      !crypto->random(crypto->arg, response + 3, 12U)) {
    goto done;
  }
  memcpy(skd, p + 11, 8U);
  memcpy(skd + 8, response + 3, 8U);
  bleReverse(block, skd, sizeof skd);
  if (!crypto->encrypt(crypto->arg, ltk, block, s->key)) {
    goto done;
  }
  memcpy(s->iv, p + 19, 4U);
  memcpy(s->iv + 4, response + 11, 4U);
  memcpy(conn->control[0], response, sizeof response);
  memcpy(conn->control[1], (uint8_t[]) {3, 1, 5}, 3U);
  conn->queued = 2U;
  s->tx = s->rx = 0U;
  s->stage = BLE_LL_STARTING;
  ok = true;
done:
  if (!ok) {
    bleWipe(s->key, sizeof s->key);
    s->error = BLE_LL_CRYPTO_ERROR;
  }
  bleWipe(block, sizeof block);
  bleWipe(skd, sizeof skd);
  bleWipe(response, sizeof response);
  return ok;
}

int bleLlCryptoControl(ble_ll_crypto_t *s, ble_ll_connection_t *conn,
                       const uint8_t *p, size_t n, const uint8_t *ltk,
                       bool assembling) {

  if (!p || !n || s->error) {
    return -1;
  }
  if (!s->provider) {
    return 1;
  }
  if (s->stage == BLE_LL_WAIT_START) {
    if (!s->start_verified || n != 1U || p[0] != 6U || conn->queued) {
      s->error = BLE_LL_MIC_FAILURE;
      return -1;
    }
    s->start_verified = false;
    s->stage = BLE_LL_PROTECTED;
    memcpy(conn->control[0], (uint8_t[]) {3, 1, 6}, 3U);
    conn->queued = 1U;
    return 0;
  }
  if (s->stage == BLE_LL_STARTING) {
    s->error = BLE_LL_MIC_FAILURE;
    return -1;
  }
  if (p[0] != 3U) {
    return 1;
  }
  if (s->stage != BLE_LL_CLEAR || n != 23U || assembling || conn->queued) {
    return -1;
  }
  if (!ltk || !bleSame(p + 1, (uint8_t[10]) {0}, 10U)) {
    /* No key matches, for example after the bond was erased. The link
       stays clear and the peer can delete its bond and pair again.
       LL_REJECT_IND, PIN or key missing.*/
    memcpy(conn->control[0], (uint8_t[]) {3, 2, 0x0D, 0x06}, 4U);
    conn->queued = 1U;
    return 0;
  }
  return begin(s, conn, p, ltk) ? 0 : -1;
}

bool bleLlCryptoPaused(const ble_ll_crypto_t *s) {

  return s->stage == BLE_LL_STARTING || s->stage == BLE_LL_WAIT_START;
}

void bleLlCryptoReplied(ble_ll_crypto_t *s, const ble_ll_slot_t *sent) {
  const uint8_t *p = sent->frame;

  if (s->stage == BLE_LL_STARTING && p[0] == 3U && p[1] == 1U && p[2] == 5U) {
    s->stage = BLE_LL_WAIT_START;
  }
}

bool bleLlCryptoProtect(ble_ll_crypto_t *s, ble_ll_slot_t *slot) {
  uint8_t *p = slot->frame;

  if (s->error || p[1] > BLE_CCM_PAYLOAD_MAX) {
    return false;
  }
  if (s->stage == BLE_LL_PROTECTED && p[1]) {
    if (!bleCryptoCcm(s->provider, s->key, s->iv, s->tx, false, p[0],
                      p + 2, p[1], sizeof slot->frame - 2U, false)) {
      s->error = BLE_LL_CRYPTO_ERROR;
      return false;
    }
    ++s->tx;
    p[1] += BLE_CCM_MIC_SIZE;
  }
  return true;
}

bool bleLlCryptoOpen(ble_ll_crypto_t *s, const ble_ll_result_t *r,
                     uint8_t expected, uint8_t plain[33]) {
  const uint8_t *p = r->frame;
  unsigned n = r->length;
  bool fresh;

  if (s->error || !p || n > 31U || n != p[1]) {
    return false;
  }
  memcpy(plain, p, 2U + n);
  if (!n) {
    return (p[0] & 3U) == 1U;
  }
  if (bleLlCryptoPaused(s) && ((p[0] & 3U) != 3U)) {
    s->error = BLE_LL_MIC_FAILURE;
    return false;
  }
  if (s->stage < BLE_LL_WAIT_START) {
    return n <= BLE_CCM_PAYLOAD_MAX;
  }
  fresh = ((p[0] >> 3) & 1U) == expected;
  /* Retransmissions use the previous nonce. Never consume a counter on
     a duplicate, empty poll, failed MIC or exhausted counter. */
  if (n <= BLE_CCM_MIC_SIZE || (!fresh && !s->rx) ||
      !bleCryptoCcm(s->provider, s->key, s->iv, s->rx - !fresh, true,
                    p[0], plain + 2, n - BLE_CCM_MIC_SIZE, 31U, true)) {
    s->error = BLE_LL_MIC_FAILURE;
    return false;
  }
  plain[1] -= BLE_CCM_MIC_SIZE;
  if (fresh) {
    if (s->stage == BLE_LL_WAIT_START) {
      if (plain[1] != 1U || plain[2] != 6U) {
        s->error = BLE_LL_MIC_FAILURE;
        return false;
      }
      s->start_verified = true;
    }
    ++s->rx;
  }
  return true;
}
