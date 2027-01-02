/*
    ChibiOS - Copyright (C) 2026 Eric Molitor

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

/**
 * @file    ble_aes.c
 * @brief   Software AES-128 block encryption code.
 * @details The cipher of FIPS 197, bit-sliced. Eight words hold the state and
 *          the round key, one word for each bit of all their octets, and the
 *          S-box is computed with logic operations for all of them at
 *          once.<br>
 *          There are no tables, and no branch or address in this source
 *          depends on the key or on the data. The time of a block then does
 *          not depend on them either. This is no protection from somebody who
 *          measures the power consumption or the radiation of the device.<br>
 *          The state and the round key are cleared before the return. Copies
 *          of intermediate values that a compiler makes in registers and on
 *          the stack are not.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#include "ble_aes.h"

/*===========================================================================*/
/* Module local definitions.                                                 */
/*===========================================================================*/

/* Rounds with a key of 128 bits.*/
#define ROUNDS                      10U

/*===========================================================================*/
/* Module exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module local types.                                                       */
/*===========================================================================*/

/**
 * @brief   Type of 32 elements of GF(16).
 * @details The elements are polynomials in t modulo t^4 + t + 1, bit n of each
 *          word belongs to element n.
 */
typedef struct {
  uint32_t                  x0;     /**< @brief Coefficients of 1.          */
  uint32_t                  x1;     /**< @brief Coefficients of t.          */
  uint32_t                  x2;     /**< @brief Coefficients of t^2.        */
  uint32_t                  x3;     /**< @brief Coefficients of t^3.        */
} gf16_t;

/*===========================================================================*/
/* Module local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Module local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Multiplies elements of GF(16).
 *
 * @param[in] ap        pointer to the first factors
 * @param[in] bp        pointer to the second factors
 * @return              The products.
 *
 * @notapi
 */
static BLE_AES_CODE gf16_t gf16_mul(const gf16_t *ap, const gf16_t *bp) {
  uint32_t p0 = ap->x0 & bp->x0;
  uint32_t p1 = (ap->x0 & bp->x1) ^ (ap->x1 & bp->x0);
  uint32_t p2 = (ap->x0 & bp->x2) ^ (ap->x1 & bp->x1) ^ (ap->x2 & bp->x0);
  uint32_t p3 = (ap->x0 & bp->x3) ^ (ap->x1 & bp->x2) ^ (ap->x2 & bp->x1) ^
                (ap->x3 & bp->x0);
  uint32_t p4 = (ap->x1 & bp->x3) ^ (ap->x2 & bp->x2) ^ (ap->x3 & bp->x1);
  uint32_t p5 = (ap->x2 & bp->x3) ^ (ap->x3 & bp->x2);
  uint32_t p6 = ap->x3 & bp->x3;

  return (gf16_t) {p0 ^ p4, p1 ^ p4 ^ p5, p2 ^ p5 ^ p6, p3 ^ p6};
}

/**
 * @brief   Squares elements of GF(16).
 *
 * @param[in] a         elements
 * @return              The squares.
 *
 * @notapi
 */
static inline gf16_t gf16_square(gf16_t a) {

  return (gf16_t) {a.x0 ^ a.x2, a.x2, a.x1 ^ a.x3, a.x3};
}

/**
 * @brief   Applies the S-box to 32 octets.
 * @details The inverse in GF(256) is computed with elements a + bz, where a
 *          and b are in GF(16) and z^2 + z + e = 0 with e = t^3 + t^2 + t. The
 *          element x of the field of AES is (t^3 + 1) + (t + 1)z there.
 *
 * @param[in,out] q     array of the eight bit planes of the octets
 *
 * @notapi
 */
static BLE_AES_CODE void aes_sub_bytes(uint32_t *q) {
  gf16_t a = {q[0] ^ q[1] ^ q[6], q[2] ^ q[3] ^ q[6] ^ q[7],
              q[2] ^ q[4] ^ q[7], q[1] ^ q[2] ^ q[6] ^ q[7]};
  gf16_t b = {q[1] ^ q[2] ^ q[3] ^ q[5] ^ q[7], q[1] ^ q[4] ^ q[5] ^ q[6],
              q[2] ^ q[3], q[5] ^ q[7]};
  gf16_t sum = {a.x0 ^ b.x0, a.x1 ^ b.x1, a.x2 ^ b.x2, a.x3 ^ b.x3};
  gf16_t ab, aa, n, n2, n3, n12, inv, r, s;

  /* The norm n = a^2 + ab + eb^2 is in GF(16). Its power of 14 is its inverse,
     and is zero for zero.*/
  ab = gf16_mul(&a, &b);
  aa = gf16_square(a);
  n = (gf16_t) {aa.x0 ^ ab.x0 ^ b.x1 ^ b.x2,
                aa.x1 ^ ab.x1 ^ b.x0,
                aa.x2 ^ ab.x2 ^ b.x0 ^ b.x1 ^ b.x3,
                aa.x3 ^ ab.x3 ^ b.x0 ^ b.x1};
  n2 = gf16_square(n);
  n3 = gf16_mul(&n2, &n);
  n12 = gf16_square(gf16_square(n3));
  inv = gf16_mul(&n2, &n12);

  /* The inverse of a + bz is r + sz, with r = (a + b) / n and s = b / n.*/
  r = gf16_mul(&sum, &inv);
  s = gf16_mul(&b, &inv);

  /* Back to the field of AES, together with the affine map of the S-box.*/
  q[0] = ~(r.x0 ^ r.x1 ^ s.x1 ^ s.x2);
  q[1] = ~(r.x0 ^ s.x3);
  q[2] = r.x0 ^ r.x1 ^ r.x2 ^ s.x0 ^ s.x1;
  q[3] = r.x0 ^ r.x1;
  q[4] = r.x0 ^ r.x2 ^ r.x3 ^ s.x0 ^ s.x3;
  q[5] = ~(r.x1 ^ r.x2 ^ r.x3 ^ s.x3);
  q[6] = ~(s.x0 ^ s.x1 ^ s.x3);
  q[7] = r.x1 ^ r.x2 ^ s.x3;
}

/**
 * @brief   Converts between octets and bit planes.
 * @details Each octet position of the eight words is a matrix of 8 x 8 bits,
 *          the function transposes the four matrices. It is its own inverse.
 *
 * @param[in,out] q     array of eight words
 *
 * @notapi
 */
static BLE_AES_CODE void aes_transpose(uint32_t *q) {
  unsigned d, i;

  for (d = 1U; d <= 4U; d *= 2U) {
    uint32_t mask = (d == 1U) ? 0x55555555U :
                    (d == 2U) ? 0x33333333U : 0x0F0F0F0FU;

    for (i = 0U; i < 8U; i++) {
      if ((i & d) == 0U) {
        uint32_t t = ((q[i] >> d) ^ q[i + d]) & mask;

        q[i] ^= t << d;
        q[i + d] ^= t;
      }
    }
  }
}

/**
 * @brief   Reads a row of a block.
 *
 * @param[in] p         pointer to the first octet of the row
 * @return              The four octets, the first column in the low bits.
 *
 * @notapi
 */
static inline uint32_t aes_get_row(const uint8_t *p) {

  return (uint32_t)p[0] | ((uint32_t)p[4] << 8) |
         ((uint32_t)p[8] << 16) | ((uint32_t)p[12] << 24);
}

/*===========================================================================*/
/* Module exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Encrypts a block with AES-128 in software.
 * @note    It has the type @p ble_aes_encrypt_t, use it as the function of a
 *          @p ble_aes_t object.
 * @note    Call it, and the functions that use it, from threads. A packet needs
 *          up to seven blocks, this is too long for an interrupt handler.
 *
 * @param[in] arg       not used, can be @p NULL
 * @param[in] key       pointer to the key, @p BLE_AES_KEY_SIZE octets
 * @param[in] in        pointer to the plaintext, @p BLE_AES_BLOCK_SIZE octets
 * @param[out] out      pointer to the buffer for the ciphertext,
 *                      @p BLE_AES_BLOCK_SIZE octets, it can be the same as
 *                      @p in
 * @return              The operation status.
 * @retval true         Always, the function cannot fail.
 *
 * @api
 */
BLE_AES_CODE bool bleAesEncrypt(void *arg, const uint8_t *key,
                                const uint8_t *in, uint8_t *out) {
  uint32_t q[8], k[8], d[8];
  uint32_t rcon = 1U;
  unsigned round, i, j;

  (void)arg;

  for (i = 0U; i < 4U; i++) {
    q[i] = aes_get_row(in + i);
    q[i + 4U] = aes_get_row(key + i);
  }
  aes_transpose(q);

  /* Bits 0 to 3 of each octet of a plane are now the rows of one column of the
     state, bits 4 to 7 are those of the round key. The key alone is in k, with
     its rows in bits 0 to 3.*/
  for (i = 0U; i < 8U; i++) {
    k[i] = (q[i] >> 4) & 0x0F0F0F0FU;
    q[i] ^= k[i];
  }

  for (round = 1U; round <= ROUNDS; round++) {

    /* The state and the round key together, the next round key needs the
       S-box for its last column.*/
    aes_sub_bytes(q);

    for (i = 0U; i < 8U; i++) {
      uint32_t x = q[i];
      uint32_t last = x >> 28;
      uint32_t s;

      /* RotWord and the round constant for the last column of the key, then
         the columns are added up.*/
      k[i] ^= (last >> 1) ^ ((last & 1U) << 3) ^ ((rcon >> i) & 1U);
      k[i] ^= k[i] << 8;
      k[i] ^= k[i] << 16;

      /* ShiftRows, a column is an octet here.*/
      s = (x & 0x01010101U) |
          (((x >> 8) | (x << 24)) & 0x02020202U) |
          (((x >> 16) | (x << 16)) & 0x04040404U) |
          (((x >> 24) | (x << 8)) & 0x08080808U);

      /* AddRoundKey, and the round key for the next S-box.*/
      q[i] = s ^ k[i] ^ (k[i] << 4);

      /* MixColumns multiplies by 2 the sum of each row and the next one, and
         adds the sum of the other three rows to it.*/
      if (round != ROUNDS) {
        d[i] = s ^ ((s >> 1) & 0x07070707U) ^ ((s & 0x01010101U) << 3);
        q[i] ^= d[i] ^ ((d[i] >> 2) & 0x03030303U) ^
                ((d[i] & 0x03030303U) << 2);
      }
    }

    /* The product with 2, modulo x^8 + x^4 + x^3 + x + 1.*/
    if (round != ROUNDS) {
      q[0] ^= d[7];
      q[1] ^= d[0] ^ d[7];
      q[2] ^= d[1];
      q[3] ^= d[2] ^ d[7];
      q[4] ^= d[3] ^ d[7];
      q[5] ^= d[4];
      q[6] ^= d[5];
      q[7] ^= d[6];
    }

    /* The next power of 2 in the same field.*/
    rcon = (rcon << 1) ^ ((0U - (rcon >> 7)) & 0x11BU);
  }

  aes_transpose(q);
  for (i = 0U; i < 4U; i++) {
    for (j = 0U; j < 4U; j++) {
      out[i + (4U * j)] = (uint8_t)(q[i] >> (8U * j));
    }
  }

  /* Whole words instead of the octets of bleWipe(), this is faster. Volatile,
     or the compiler could leave the stores out.*/
  for (i = 0U; i < 8U; i++) {
    ((volatile uint32_t *)q)[i] = 0U;
    ((volatile uint32_t *)k)[i] = 0U;
    ((volatile uint32_t *)d)[i] = 0U;
  }

  return true;
}

/** @} */
