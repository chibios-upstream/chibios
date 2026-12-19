/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */

/**
 * @file    ble_ll_access.h
 * @brief   Link layer data access address checks.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_LL_ACCESS_H
#define BLE_LL_ACCESS_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief   Checks the bit pattern of a proposed LE 1M data access address.
 *
 * @param[in] aa           proposed access address
 * @return                 True if the address satisfies the supported
 *                         data-channel rules.
 *
 * @api
 */
static inline bool bleLlAccessValid(uint32_t aa) {
  uint32_t diff = aa ^ 0x8E89BED6U;
  unsigned i, run = 1U, changes = 0U, high = 0U;

  if (((diff & (diff - 1U)) == 0U) || (aa == (aa & 255U) * 0x01010101U)) {
    return false;
  }
  for (i = 1U; i < 32U; ++i) {
    if (((aa >> i) ^ (aa >> (i - 1U))) & 1U) {
      run = 1U;
      changes++;
      if (i >= 27U) {
        high++;
      }
    }
    else if (++run > 6U) {
      return false;
    }
  }
  return (changes <= 24U) && (high >= 2U);
}

#endif

/** @} */
