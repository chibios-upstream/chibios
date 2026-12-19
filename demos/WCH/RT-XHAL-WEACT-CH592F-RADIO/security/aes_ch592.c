/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * CH572D and CH592F AES block peripheral. Configuration and offsets
 * match WCH AES_DevAESEnc. This adapter polls CFG bit 0 with a deadline
 * and clears both register banks on completion.
 */
#include "platform.h"
#include "ble_secure.h"
#include "ble_bytes.h"
#include <string.h>

void scAes128(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]) {
  volatile uint32_t *engine = (volatile uint32_t *)0x4000C300U;
  uint32_t k[4], v[4], start;
  unsigned i;

  /* The caller supplies bytes, possibly unaligned. Use native aligned
     words at byte offsets 0x28..0x34 (key) and 0x18..0x24 (input and
     result). Byte zero occupies the low byte of the first word. The
     caller handles BLE byte order and constructs CCM or CMAC blocks. */
  memcpy(k, key, 16);
  memcpy(v, in, 16);
  /* Pulse CFG[8] before loading registers. Write CFG[0] last to
     start one encryption. Poll for self-clear before reading back.
     The timeout halts before the normal cleanup path. */
  engine[0] = 0x100U;
  engine[0] = 0U;
  for (i = 0; i < 4U; ++i) {
    engine[10 + i] = k[i];
    engine[6 + i] = v[i];
  }
  engine[0] = 1U;
  start = HAL_LLD_GET_CNT_VALUE();
  while (engine[0] & 1U) {
    if ((uint32_t)(HAL_LLD_GET_CNT_VALUE() - start) > SC_TICKS(150U)) {
      scFatal("AES timeout");
    }
  }
  for (i = 0; i < 4U; ++i) {
    v[i] = engine[6 + i];
    engine[10 + i] = 0U;
    engine[6 + i] = 0U;
  }
  memcpy(out, v, 16);
  bleWipe(k, sizeof k);
  bleWipe(v, sizeof v);
}
