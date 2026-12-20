/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "platform.h"

static bool block(void *arg, const uint8_t *key, const uint8_t *in, uint8_t *out) {

  (void)arg;
  scAes128(key, in, out);
  return true;
}

static bool random_data(void *arg, uint8_t *out, size_t size) {

  (void)arg;
  return scRandom(out, size);
}

const ble_crypto_t scCrypto = {NULL, block, random_data};
