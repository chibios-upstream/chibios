/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Trusted, local wired setup only. Accept one 32-byte seed on a blank
 * device. Never echo it or substitute timer state for entropy.
 */
#include "platform.h"
#include "ble_secure.h"
#include "ble_bytes.h"

bool scProvision(void) {
  uint8_t seed[32] = {0}, start;
  bool ok = false;
  unsigned i;

  scPrint("SC provision\n");
  do {
    start = 0U;
    (void)scRead(&start, 1U, true);
  } while (start != 0xD8U);
  for (i = 0U; i < sizeof seed; ++i) {
    if (scRead(seed + i, 1U, true) != 1U) {
      goto done;
    }
  }
  if (!bleSame(seed, (uint8_t[32]) {0}, sizeof seed)) {
    scSeed(seed);
    ok = true;
  }
done:
  bleWipe(seed, sizeof seed);
  return ok;
}
