/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Deterministic 20-byte ATT values. First four bytes are a zero-based
 * little-endian sequence. Check the entire value at the receiving endpoint.
 */
#ifndef NUS_PATTERN_H
#define NUS_PATTERN_H
#include <stdint.h>
#include <string.h>

#define NUS_COUNT 100000U
#define NUS_BYTES 20U
static inline void nus_pattern(uint8_t *p, uint32_t seq, unsigned central) {
  uint32_t x = seq ^ (central ? 0x43AD7C29U : 0x50D4368BU);
  unsigned i;

  for (i = 0; i < 4; i++) {
    p[i] = seq >> (8U * i);
  }
  for (; i < NUS_BYTES; i++) {
    x = x * 1664525U + 1013904223U;
    p[i] = x >> 24;
  }
}

static inline int nus_match(const uint8_t *p, unsigned n, uint32_t seq, unsigned central) {
  uint8_t expected[NUS_BYTES];

  nus_pattern(expected, seq, central);
  return n == sizeof expected && !memcmp(p, expected, sizeof expected);
}
#endif
