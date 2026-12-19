/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 */
/* SMP primitives for Secure Connections. Math uses MSB first. Packet fields
 * convert at the boundary. The device implementation supplies AES-128. */
#ifndef DEMO_BLE_SC_CRYPTO_H
#define DEMO_BLE_SC_CRYPTO_H
#include <stdint.h>
#include <string.h>
#include "p256-m.h"
typedef uint8_t byte;

static void wipe(void *data, unsigned n) {
  volatile byte *p = data;

  while (n--) {
    *p++ = 0;
  }
}

static int same(const byte *a, const byte *b, unsigned n) {
  volatile unsigned diff = 0;

  while (n--) diff |= *a++ ^ *b++;
  return !diff;
}

#include "platform.h"

static void dbl(byte *a) {
  unsigned carry = 0;

  for (int i = 15;i >= 0;--i) {
    unsigned v = 2*a[i]+carry;

    carry = v >> 8;
    a[i] = v;
  }
  a[15] ^= (0u-carry)&0x87;
}

static void cmac(const byte *key, const byte *data, unsigned len, byte *out) {
  byte sub[16] = {0}, x[16] = {0};

  scAes128(key, sub, sub);
  dbl(sub);
  while (len>16) {
    for (unsigned i = 0;i<16;++i) x[i] ^= *data++;
    scAes128(key, x, x);
    len -= 16;
  }
  if (len<16) {
    dbl(sub);
    x[len] ^= 0x80;
  }
  for (unsigned i = 0;i<len;++i) x[i] ^= data[i];
  for (unsigned i = 0;i<16;++i) x[i] ^= sub[i];
  scAes128(key, x, out);
  wipe(sub, sizeof sub);
  wipe(x, sizeof x);
}

static void f4(const byte *u, const byte *v, const byte *x, byte z, byte *out) {
  byte m[65];

  memcpy(m, u, 32); memcpy(m+32, v, 32); m[64] = z;
  cmac(x, m, sizeof m, out);
}

static void f5(const byte *dh, const byte *n1, const byte *n2, const byte *a1, const byte *a2,
         byte *mac, byte *ltk) {
  static const byte salt[] = {0x6c, 0x88, 0x83, 0x91, 0xaa, 0xf5, 0xa5, 0x38,
                0x60, 0x37, 0x0b, 0xdb, 0x5a, 0x60, 0x83, 0xbe};
  byte t[16], m[53] = {0, 'b', 't', 'l', 'e'};

  cmac(salt, dh, 32, t);
  memcpy(m+5, n1, 16); memcpy(m+21, n2, 16);
  memcpy(m+37, a1, 7); memcpy(m+44, a2, 7);
  m[51] = 1;
  cmac(t, m, sizeof m, mac);
  m[0] = 1;
  cmac(t, m, sizeof m, ltk);
  wipe(t, sizeof t);
  wipe(m, sizeof m);
}

static void f6(const byte *mac, const byte *n1, const byte *n2, const byte *r, const byte *io,
         const byte *a1, const byte *a2, byte *out) {
  byte m[65];

  memcpy(m, n1, 16); memcpy(m+16, n2, 16); memcpy(m+32, r, 16);
  memcpy(m+48, io, 3); memcpy(m+51, a1, 7); memcpy(m+58, a2, 7);
  cmac(mac, m, sizeof m, out);
  wipe(m, sizeof m);
}

#endif
