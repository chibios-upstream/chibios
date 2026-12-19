/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Shared in-memory representation. Wire-order addresses, MSB-first keys.
 */
#ifndef SC_IDENTITY_H
#define SC_IDENTITY_H

#include <stdint.h>

typedef struct {
  uint8_t seed[32], address[6], irk[16], ltk[16], peer_irk[16], peer_id[7];
  uint8_t bonded, notify;
} Identity;

#endif
