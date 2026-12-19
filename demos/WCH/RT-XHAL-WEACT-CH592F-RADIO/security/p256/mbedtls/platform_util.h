/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#pragma once
#include <stddef.h>
static inline void mbedtls_platform_zeroize(void *p, size_t n) {
  volatile unsigned char *v = p;

  while (n-- != 0U) {
    *v++ = 0U;
  }
}
