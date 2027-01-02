/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE CCM for data channel PDUs. Core Vol 6 Part E.
 */
#include "ble_crypto.h"
#include "ble_bytes.h"
#include <string.h>

bool bleCryptoCcm(const ble_crypto_t *crypto, const uint8_t key[16],
                  const uint8_t iv[8], uint64_t counter, bool from_central,
                  uint8_t header, uint8_t *data, size_t n, size_t capacity,
                  bool decrypt) {
  uint8_t ctr[16] = {1}, x[16], stream[16], tag[BLE_CCM_MIC_SIZE];
  uint8_t result[BLE_CCM_PAYLOAD_MAX];
  unsigned i;
  bool ok = false;

  if (!crypto || !crypto->encrypt || !key || !iv || !data ||
      counter >= BLE_CCM_LIMIT || !n || n > sizeof result ||
      capacity < n + sizeof tag) {
    return false;
  }
  for (i = 0U; i < 5U; ++i) {
    ctr[1U + i] = (uint8_t)(counter >> (8U * i));
  }
  ctr[5] |= from_central ? 0x80U : 0U;
  memcpy(ctr + 6, iv, 8U);
  memcpy(x, ctr, 16U);
  x[0] = 0x49U;
  x[15] = (uint8_t)n;
  if (!crypto->encrypt(crypto->arg, key, x, x)) {
    goto done;
  }
  x[1] ^= 1U;
  x[2] ^= header & 0xE3U;
  if (!crypto->encrypt(crypto->arg, key, x, x)) {
    goto done;
  }
  for (i = 0U; i < n; ++i) {
    unsigned j = i & 15U;

    if (!j) {
      ++ctr[15];
      if (!crypto->encrypt(crypto->arg, key, ctr, stream)) {
        goto done;
      }
    }
    result[i] = data[i] ^ stream[j];
    x[j] ^= decrypt ? result[i] : data[i];
    if ((j == 15U || i + 1U == n) && !crypto->encrypt(crypto->arg, key, x, x)) {
      goto done;
    }
  }
  ctr[15] = 0U;
  if (!crypto->encrypt(crypto->arg, key, ctr, stream)) {
    goto done;
  }
  for (i = 0U; i < sizeof tag; ++i) {
    tag[i] = x[i] ^ stream[i];
  }
  if (decrypt && !bleSame(tag, data + n, sizeof tag)) {
    goto done;
  }
  memcpy(data, result, n);
  if (!decrypt) {
    memcpy(data + n, tag, sizeof tag);
  }
  ok = true;
done:
  bleWipe(ctr, sizeof ctr);
  bleWipe(x, sizeof x);
  bleWipe(stream, sizeof stream);
  bleWipe(tag, sizeof tag);
  bleWipe(result, sizeof result);
  return ok;
}
