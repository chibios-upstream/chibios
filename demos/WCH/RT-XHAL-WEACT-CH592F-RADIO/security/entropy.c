/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * AES-128 CTR_DRBG. Wired provisioning on first use,
 * advance and commit the boot seed before advertising.
 */
#include "platform.h"
#include "ble_bytes.h"
#include "psa/crypto.h"
#include <string.h>

typedef uint8_t byte;

/* AES-128 CTR_DRBG, no derivation function, no additional input. */
/* Instantiate with 32 bytes supplied over the wired provisioning link. */
typedef struct { byte key[16], v[16]; uint32_t requests; } Generator;
static Generator rng;

static void next_block(byte *out) {
  for (int i = 15;i >= 0 && !++rng.v[i];--i) {}
  scAes128(rng.key, rng.v, out);
}

static void update_rng(const byte *seed) {
  byte t[32];

  next_block(t); next_block(t+16);
  if (seed) for (unsigned i = 0;i<32;++i) t[i] ^= seed[i];
  memcpy(rng.key, t, 16); memcpy(rng.v, t+16, 16);
  bleWipe(t, sizeof t);
}

void scSeed(const uint8_t seed[32]) {
  bleWipe(&rng, sizeof rng);
  update_rng(seed);
  rng.requests = 1;
}

int psa_generate_random(byte *p, size_t n) {
  byte block[16];

  if (!rng.requests || rng.requests >= 0x80000000u || n>65536) return -1;
  while (n) {
    unsigned chunk = n>16 ? 16 : n;

    next_block(block);
    memcpy(p, block, chunk);
    p += chunk; n -= chunk;
  }
  update_rng(NULL);
  ++rng.requests;
  bleWipe(block, sizeof block);
  return 0;
}

bool scRandom(uint8_t *out, size_t n) {

  return psa_generate_random(out, n) == 0;
}
