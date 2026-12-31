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
 * @file    main.c
 * @brief   Host test of the cryptography of the BLE stack.
 * @details The expected values are from published documents where these have
 *          them. The others have been computed with OpenSSL, this is noted
 *          there.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ble_aes.h"
#include "ble_bytes.h"
#include "ble_ccm.h"
#include "ble_drbg.h"

/*===========================================================================*/
/* Test support.                                                             */
/*===========================================================================*/

#define CHECK(c) do {                                                         \
  if (!(c)) {                                                                 \
    fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #c);           \
    exit(1);                                                                  \
  }                                                                           \
} while (false)

/* Number of elements of an array.*/
#define COUNT(a)                    (sizeof (a) / sizeof (a)[0])

/* Octets around and in the buffers that must not change.*/
#define FILL                        0x5AU

/* Largest payload with its MIC.*/
#define FRAME_SIZE                  (BLE_CCM_PAYLOAD_MAX + BLE_CCM_MIC_SIZE)

/**
 * @brief   Converts a hexadecimal string.
 *
 * @param[out] out      pointer to the buffer for the octets
 * @param[in] s         string with two digits for each octet
 * @return              The number of octets.
 */
static size_t load(uint8_t *out, const char *s) {
  size_t n = strlen(s) / 2U;
  size_t i;
  unsigned value;

  for (i = 0U; i < n; i++) {
    CHECK(sscanf(s + (2U * i), "%2x", &value) == 1);
    out[i] = (uint8_t)value;
  }

  return n;
}

/**
 * @brief   Compares a buffer with a hexadecimal string.
 *
 * @param[in] p         pointer to the buffer
 * @param[in] s         string with two digits for each octet, up to 64 octets
 * @return              The result, @p true if they are equal.
 */
static bool is_hex(const uint8_t *p, const char *s) {
  uint8_t expected[64];

  CHECK(strlen(s) <= 2U * sizeof expected);

  return memcmp(p, expected, load(expected, s)) == 0;
}

/**
 * @brief   Checks that all octets of a buffer have the same value.
 *
 * @param[in] p         pointer to the buffer
 * @param[in] value     expected value
 * @param[in] n         number of octets
 * @return              The result, @p true if they have it.
 */
static bool is_filled(const void *p, uint8_t value, size_t n) {
  const uint8_t *bp = p;

  while (n > 0U) {
    if (*bp++ != value) {
      return false;
    }
    n--;
  }

  return true;
}

/**
 * @brief   Type of the argument of @p metered_encrypt().
 */
typedef struct {
  /**
   * @brief   Number of calls.
   */
  unsigned                  calls;
  /**
   * @brief   Number of the call that fails, zero for none.
   */
  unsigned                  fail_at;
} meter_t;

/**
 * @brief   Block encryption that counts its calls and fails at one of them.
 *
 * @param[in] arg       pointer to a @p meter_t structure
 * @param[in] key       pointer to the key
 * @param[in] in        pointer to the plaintext
 * @param[out] out      pointer to the ciphertext
 * @return              The operation status.
 */
static bool metered_encrypt(void *arg, const uint8_t *key, const uint8_t *in,
                            uint8_t *out) {
  meter_t *mp = arg;

  mp->calls++;
  if (mp->calls == mp->fail_at) {

    /* The output is not specified after a failure.*/
    memset(out, 0xEE, BLE_AES_BLOCK_SIZE);
    return false;
  }

  return bleAesEncrypt(NULL, key, in, out);
}

/**
 * @brief   Fills the stack below the caller.
 * @details The modules clear their working storage, so a variable that they
 *          forget to initialize would else often be zero.
 */
static void fill_stack(void) {
  volatile uint8_t area[1024];
  size_t i;

  for (i = 0U; i < sizeof area; i++) {
    area[i] = FILL;
  }
}

/* Volatile, the function must not be expanded in the caller.*/
static void (*volatile dirty_stack)(void) = fill_stack;

/**
 * @brief   Software block encryption.
 */
static const ble_aes_t software = {bleAesEncrypt, NULL};

/*===========================================================================*/
/* Byte strings.                                                             */
/*===========================================================================*/

/**
 * @brief   Clearing and comparing buffers.
 */
static void test_bytes(void) {
  uint8_t a[8], b[8];
  size_t n, i;

  for (n = 0U; n <= sizeof a; n++) {
    memset(a, FILL, sizeof a);
    bleWipe(a, n);
    CHECK(is_filled(a, 0U, n));
    CHECK(is_filled(a + n, FILL, sizeof a - n));
  }

  for (i = 0U; i < sizeof a; i++) {
    a[i] = (uint8_t)(0x1FU * i);
    b[i] = a[i];
  }
  CHECK(bleSame(a, b, sizeof a));
  for (i = 0U; i < 8U * sizeof a; i++) {
    b[i / 8U] ^= (uint8_t)(1U << (i % 8U));
    CHECK(!bleSame(a, b, sizeof a));
    CHECK(!bleSame(a, b, (i / 8U) + 1U));

    /* A difference after the end does not count.*/
    CHECK(bleSame(a, b, i / 8U));
    b[i / 8U] = a[i / 8U];
  }

  /* Equal differences do not cancel each other.*/
  b[2] ^= 0x40U;
  b[5] ^= 0x40U;
  CHECK(!bleSame(a, b, sizeof a));
}

/*===========================================================================*/
/* Block encryption.                                                         */
/*===========================================================================*/

/**
 * @brief   Published vectors of the block encryption.
 */
static void test_aes_vectors(void) {
  static const struct {
    const char *key;
    const char *in;
    const char *out;
  } vectors[] = {
    /* FIPS 197, appendix B.*/
    {"2b7e151628aed2a6abf7158809cf4f3c", "3243f6a8885a308d313198a2e0370734",
     "3925841d02dc09fbdc118597196a0b32"},
    /* FIPS 197 of 2001, appendix C.1.*/
    {"000102030405060708090a0b0c0d0e0f", "00112233445566778899aabbccddeeff",
     "69c4e0d86a7b0430d8cdb78070b4c55a"},
    /* NIST SP 800-38A, appendix F.1.1.*/
    {"2b7e151628aed2a6abf7158809cf4f3c", "6bc1bee22e409f96e93d7e117393172a",
     "3ad77bb40d7a3660a89ecaf32466ef97"},
    {"2b7e151628aed2a6abf7158809cf4f3c", "ae2d8a571e03ac9c9eb76fac45af8e51",
     "f5d3d58503b9699de785895a96fdbaaf"},
    {"2b7e151628aed2a6abf7158809cf4f3c", "30c81c46a35ce411e5fbc1191a0a52ef",
     "43b1cd7f598ece23881b00e3ed030688"},
    {"2b7e151628aed2a6abf7158809cf4f3c", "f69f2445df4f9b17ad2b417be66c3710",
     "7b0c785e27e8ad3f8223207104725dd4"},
    /* Bluetooth Core Specification, Vol 6 Part C section 1: long term key,
       session key diversifier and session key.*/
    {"4c68384139f574d836bcf34e9dfb01bf", "0213243546576879acbdcedfe0f10213",
     "99ad1b5226a37e3e058e3b8e27c2c666"}
  };
  uint8_t key[16], in[16], out[18];
  size_t i;

  for (i = 0U; i < COUNT(vectors); i++) {
    CHECK(load(key, vectors[i].key) == sizeof key);
    CHECK(load(in, vectors[i].in) == sizeof in);
    memset(out, FILL, sizeof out);
    CHECK(bleAesEncrypt(NULL, key, in, out + 1));
    CHECK(is_hex(out + 1, vectors[i].out));

    /* Nothing else has been written.*/
    CHECK((out[0] == FILL) && (out[17] == FILL));
    CHECK(is_hex(key, vectors[i].key));
    CHECK(is_hex(in, vectors[i].in));

    /* The same buffer for the input and the output.*/
    CHECK(bleAesEncrypt(NULL, key, in, in));
    CHECK(is_hex(in, vectors[i].out));
  }
}

/**
 * @brief   Many blocks and keys.
 * @details The Monte Carlo test of the NIST Cryptographic Algorithm Validation
 *          Program, ECBMCT128 for encryption, with its first and its last
 *          result.
 */
static void test_aes_chain(void) {
  uint8_t key[16], block[16];
  unsigned i, j;

  (void)load(key, "139a35422f1d61de3c91787fe0507afd");
  (void)load(block, "b9145a768b7dc489a096b546f43b231f");
  for (i = 0U; i < 100U; i++) {
    for (j = 0U; j < 1000U; j++) {
      CHECK(bleAesEncrypt(NULL, key, block, block));
    }
    if (i == 0U) {
      CHECK(is_hex(block, "d7c3ffac9031238650901e157364c386"));
    }
    for (j = 0U; j < sizeof key; j++) {
      key[j] ^= block[j];
    }
  }
  CHECK(is_hex(block, "fb2649694783b551eacd9d5db6126d47"));
}

/*===========================================================================*/
/* Encryption of packets.                                                    */
/*===========================================================================*/

/**
 * @brief   Sets the session of the sample data in the Bluetooth Core
 *          Specification, Vol 6 Part C section 1.
 *
 * @param[out] sp       pointer to the security parameters
 * @param[in] aes       pointer to the block encryption
 */
static void load_session(ble_ccm_session_t *sp, const ble_aes_t *aes) {

  sp->aes = aes;
  (void)load(sp->key, "99ad1b5226a37e3e058e3b8e27c2c666");
  (void)load(sp->iv, "24abdcbabebaafde");
}

/**
 * @brief   Published packets and the last packet counter.
 */
static void test_ccm_vectors(void) {
  static const struct {
    uint64_t counter;
    bool from_central;
    uint8_t header;
    const char *plain;
    const char *encrypted;
  } vectors[] = {
    /* Bluetooth Core Specification, Vol 6 Part C section 1: LL_START_ENC_RSP
       of the central and of the peripheral, then a data packet of each.*/
    {0U, true, 0x0FU, "06", "9fcda7f448"},
    {0U, false, 0x07U, "06", "a34c13a415"},
    {1U, true, 0x0EU,
     "1700636465666768696a6b6c6d6e6f707131323334353637383930",
     "7a70d66415226df26b17839a060405596bd6564f796b5b9ce6ff32f75a6d33"},
    {1U, false, 0x06U,
     "170037363534333231304142434445464748494a4b4c4d4e4f5051",
     "f38881e7bd94c9c369b9a66846dd4786aa8c39ce540d0dae3adcdf89b96088"},
    /* The last packet counter, computed with OpenSSL.*/
    {BLE_CCM_COUNTER_LIMIT - 1U, true, 0x02U, "a0a1a2a3a4",
     "e29f178296ec58d3fb"},
    {BLE_CCM_COUNTER_LIMIT - 1U, false, 0x02U, "a0a1a2a3a4",
     "25ad01c386f84c2ea2"}
  };
  ble_ccm_session_t session;
  uint8_t data[FRAME_SIZE];
  size_t i, n;

  load_session(&session, &software);
  for (i = 0U; i < COUNT(vectors); i++) {
    n = load(data, vectors[i].plain);
    dirty_stack();
    CHECK(bleCcmEncrypt(&session, vectors[i].counter, vectors[i].from_central,
                        vectors[i].header, data, n, sizeof data));
    CHECK(is_hex(data, vectors[i].encrypted));
    CHECK(bleCcmDecrypt(&session, vectors[i].counter, vectors[i].from_central,
                        vectors[i].header, data, n, sizeof data));
    CHECK(is_hex(data, vectors[i].plain));
  }
}

/**
 * @brief   All sizes of a payload.
 * @details The expected values have been computed with OpenSSL. The payload is
 *          a0, a1, a2 and so on. All payloads have the same nonce, so each
 *          encrypted one is the beginning of the longest, and only the MIC is
 *          different.
 */
static void test_ccm_sizes(void) {
  static const uint64_t counter = UINT64_C(0x7EDCBA9876);
  static const char encrypted[] =
    "fa4f33cdbe0a844b73fa46fdbfc30ea0bd1cf7fe5849f43c552e5f";
  static const char *const mics[] = {
    "cafe9bc7", "8faf3e57", "01dae669", "41bd9e42", "1b110898", "8299e32d",
    "a10ae0aa", "c4a5e234", "3658a5b5", "a73395c5", "c160a925", "0305379f",
    "fb86bfb1", "49fdc9c4", "744e137e", "dc26eaaf", "74a9cfb7", "4dd57ee5",
    "3bef7f2d", "3abbbfb8", "46dc66c8", "e24afdef", "29e67769", "a31c8d6d",
    "2a57b675", "20ecc5e0", "450be24b"
  };
  ble_ccm_session_t session;
  uint8_t expected[BLE_CCM_PAYLOAD_MAX], data[FRAME_SIZE + 1U];
  size_t n, i;

  load_session(&session, &software);
  CHECK(load(expected, encrypted) == sizeof expected);
  for (n = 1U; n <= BLE_CCM_PAYLOAD_MAX; n++) {
    memset(data, FILL, sizeof data);
    for (i = 0U; i < n; i++) {
      data[i] = (uint8_t)(0xA0U + i);
    }
    CHECK(bleCcmEncrypt(&session, counter, false, 0xFFU, data, n,
                        n + BLE_CCM_MIC_SIZE));
    CHECK(memcmp(data, expected, n) == 0);
    CHECK(is_hex(data + n, mics[n - 1U]));
    CHECK(is_filled(data + n + BLE_CCM_MIC_SIZE, FILL,
                    sizeof data - n - BLE_CCM_MIC_SIZE));

    CHECK(bleCcmDecrypt(&session, counter, false, 0xFFU, data, n,
                        n + BLE_CCM_MIC_SIZE));
    for (i = 0U; i < n; i++) {
      CHECK(data[i] == (uint8_t)(0xA0U + i));
    }
    CHECK(is_hex(data + n, mics[n - 1U]));
    CHECK(is_filled(data + n + BLE_CCM_MIC_SIZE, FILL,
                    sizeof data - n - BLE_CCM_MIC_SIZE));
  }
}

/**
 * @brief   Checks that a packet is refused and does not change.
 *
 * @param[in] sp        pointer to the security parameters
 * @param[in] counter   packet counter
 * @param[in] from_central direction of the packet
 * @param[in] header    first octet of the packet header
 * @param[in] packet    pointer to the encrypted payload and the MIC
 * @param[in] n         size of the payload without the MIC
 */
static void check_refused(const ble_ccm_session_t *sp, uint64_t counter,
                          bool from_central, uint8_t header,
                          const uint8_t *packet, size_t n) {
  uint8_t data[FRAME_SIZE];

  memcpy(data, packet, n + BLE_CCM_MIC_SIZE);
  CHECK(!bleCcmDecrypt(sp, counter, from_central, header, data, n,
                       sizeof data));
  CHECK(memcmp(data, packet, n + BLE_CCM_MIC_SIZE) == 0);
}

/**
 * @brief   Packets with a single wrong bit.
 */
static void test_ccm_authentication(void) {
  static const uint64_t counter = UINT64_C(0x123456789A);
  static const uint8_t header = 0x61U;
  static const size_t sizes[] = {1U, 15U, 16U, 17U, 27U};
  ble_ccm_session_t session;
  uint8_t packet[FRAME_SIZE], data[FRAME_SIZE], flip;
  size_t k, n, i;

  load_session(&session, &software);
  for (k = 0U; k < COUNT(sizes); k++) {
    n = sizes[k];
    memset(packet, 0xC3, sizeof packet);
    CHECK(bleCcmEncrypt(&session, counter, true, header, packet, n,
                        sizeof packet));

    /* Each bit of the payload and of the MIC.*/
    for (i = 0U; i < 8U * (n + BLE_CCM_MIC_SIZE); i++) {
      flip = (uint8_t)(1U << (i % 8U));
      packet[i / 8U] ^= flip;
      check_refused(&session, counter, true, header, packet, n);
      packet[i / 8U] ^= flip;
    }

    /* Each bit of the counter, and the direction.*/
    for (i = 0U; i < 39U; i++) {
      check_refused(&session, counter ^ (UINT64_C(1) << i), true, header,
                    packet, n);
    }
    check_refused(&session, counter, false, header, packet, n);

    /* Each bit of the header. NESN, SN and MD are not authenticated.*/
    for (i = 0U; i < 8U; i++) {
      flip = (uint8_t)(1U << i);
      if ((flip & 0x1CU) == 0U) {
        check_refused(&session, counter, true, header ^ flip, packet, n);
      }
      else {
        memcpy(data, packet, sizeof data);
        CHECK(bleCcmDecrypt(&session, counter, true, header ^ flip, data, n,
                            sizeof data));
        CHECK(is_filled(data, 0xC3U, n));
      }
    }

    /* Each bit of the initialization vector and of the key.*/
    for (i = 0U; i < 8U * sizeof session.iv; i++) {
      flip = (uint8_t)(1U << (i % 8U));
      session.iv[i / 8U] ^= flip;
      check_refused(&session, counter, true, header, packet, n);
      session.iv[i / 8U] ^= flip;
    }
    for (i = 0U; i < 8U * sizeof session.key; i++) {
      flip = (uint8_t)(1U << (i % 8U));
      session.key[i / 8U] ^= flip;
      check_refused(&session, counter, true, header, packet, n);
      session.key[i / 8U] ^= flip;
    }

    /* A payload that ends too early or too late.*/
    if (n > 1U) {
      check_refused(&session, counter, true, header, packet, n - 1U);
    }
    if (n < BLE_CCM_PAYLOAD_MAX) {
      check_refused(&session, counter, true, header, packet, n + 1U);
    }

    /* The packet itself is good.*/
    CHECK(bleCcmDecrypt(&session, counter, true, header, packet, n,
                        sizeof packet));
    CHECK(is_filled(packet, 0xC3U, n));
  }
}

/**
 * @brief   Calls that are refused before the block encryption is used.
 */
static void test_ccm_limits(void) {
  static const struct {
    uint64_t counter;
    size_t n;
    size_t size;
  } wrong[] = {
    {0U, 0U, FRAME_SIZE},
    {0U, BLE_CCM_PAYLOAD_MAX + 1U, FRAME_SIZE + 1U},
    {0U, SIZE_MAX, FRAME_SIZE},
    {0U, SIZE_MAX, SIZE_MAX},
    {0U, 1U, BLE_CCM_MIC_SIZE},
    {0U, 1U, 0U},
    {0U, BLE_CCM_PAYLOAD_MAX, FRAME_SIZE - 1U},
    {BLE_CCM_COUNTER_LIMIT, 1U, FRAME_SIZE},
    {UINT64_MAX, 1U, FRAME_SIZE}
  };
  meter_t meter = {0U, 0U};
  ble_aes_t metered = {metered_encrypt, NULL};
  ble_ccm_session_t session;
  uint8_t data[FRAME_SIZE + 1U];
  size_t i;

  metered.arg = &meter;
  load_session(&session, &metered);
  memset(data, FILL, sizeof data);
  for (i = 0U; i < COUNT(wrong); i++) {
    CHECK(!bleCcmEncrypt(&session, wrong[i].counter, true, 0U, data,
                         wrong[i].n, wrong[i].size));
    CHECK(!bleCcmDecrypt(&session, wrong[i].counter, true, 0U, data,
                         wrong[i].n, wrong[i].size));
  }
  CHECK(is_filled(data, FILL, sizeof data));
  CHECK(meter.calls == 0U);
}

/**
 * @brief   Failure of the block encryption at each of its calls.
 */
static void test_ccm_failures(void) {
  meter_t meter = {0U, 0U};
  ble_aes_t metered = {metered_encrypt, NULL};
  ble_ccm_session_t session;
  uint8_t packet[FRAME_SIZE], data[FRAME_SIZE];
  unsigned blocks;
  size_t n;

  metered.arg = &meter;
  load_session(&session, &metered);
  for (n = 1U; n <= BLE_CCM_PAYLOAD_MAX; n++) {

    /* Two blocks for the nonce, the size and the header, two for each block of
       the payload and one for the MIC.*/
    blocks = (n <= 16U) ? 5U : 7U;
    memset(packet, FILL, sizeof packet);
    meter.calls = 0U;
    meter.fail_at = 0U;
    CHECK(bleCcmEncrypt(&session, 0U, true, 0U, packet, n, sizeof packet));
    CHECK(meter.calls == blocks);

    for (meter.fail_at = 1U; meter.fail_at <= blocks; meter.fail_at++) {
      memset(data, FILL, sizeof data);
      meter.calls = 0U;
      CHECK(!bleCcmEncrypt(&session, 0U, true, 0U, data, n, sizeof data));
      CHECK(is_filled(data, FILL, sizeof data));
      CHECK(meter.calls == meter.fail_at);

      memcpy(data, packet, sizeof data);
      meter.calls = 0U;
      CHECK(!bleCcmDecrypt(&session, 0U, true, 0U, data, n, sizeof data));
      CHECK(memcmp(data, packet, sizeof data) == 0);
      CHECK(meter.calls == meter.fail_at);
    }
  }
}

/*===========================================================================*/
/* Random numbers.                                                           */
/*===========================================================================*/

/**
 * @brief   Seed of the first vector of @p test_drbg_vectors().
 */
static const char seed_hex[] =
  "ce50f33da5d4c1d3d4004eb35244b7f2cd7f2e5076fbf6780a7ff634b249a5fc";

/**
 * @brief   Starts a generator with that seed.
 *
 * @param[out] drbgp    pointer to the generator
 * @param[in] aes       pointer to the block encryption
 */
static void load_generator(ble_drbg_t *drbgp, const ble_aes_t *aes) {
  uint8_t seed[BLE_DRBG_SEED_SIZE];

  CHECK(load(seed, seed_hex) == sizeof seed);

  /* What was there before has no influence.*/
  memset(drbgp, 0xFF, sizeof *drbgp);
  CHECK(bleDrbgInstantiate(drbgp, aes, seed));
  CHECK(is_hex(seed, seed_hex));
}

/**
 * @brief   Published vectors of the generator.
 * @details NIST Cryptographic Algorithm Validation Program, CTR_DRBG without
 *          reseeding: AES-128 without derivation function, no prediction
 *          resistance, no personalization string and no additional input,
 *          counts 0 and 1. The result is the second output of 512 bits.
 */
static void test_drbg_vectors(void) {
  static const struct {
    const char *seed;
    const char *out;
  } vectors[] = {
    {seed_hex,
     "6545c0529d372443b392ceb3ae3a99a30f963eaf313280f1d1a1e87f9db373d3"
     "61e75d18018266499cccd64d9bbb8de0185f213383080faddec46bae1f784e5a"},
    {"a385f70a4d450321dfd18d8379ef8e7736fee5fbf0a0aea53b76696094e8aa93",
     "1a062553ab60457ed1f1c52f5aca5a3be564a27545358c112ed92c6eae2cb759"
     "7cfcc2e0a5dd81c5bfecc941da5e8152a9010d4845170734676c8c1b6b3073a5"}
  };
  ble_drbg_t drbg[COUNT(vectors)];
  uint8_t seed[BLE_DRBG_SEED_SIZE], out[64];
  size_t i;

  /* Both at the same time, a generator has no influence on another one.*/
  for (i = 0U; i < COUNT(vectors); i++) {
    CHECK(load(seed, vectors[i].seed) == sizeof seed);
    CHECK(bleDrbgInstantiate(&drbg[i], &software, seed));
  }
  for (i = 0U; i < COUNT(vectors); i++) {
    CHECK(bleDrbgGenerate(&drbg[i], out, sizeof out));
    CHECK(!is_hex(out, vectors[i].out));
  }
  for (i = 0U; i < COUNT(vectors); i++) {
    CHECK(bleDrbgGenerate(&drbg[i], out, sizeof out));
    CHECK(is_hex(out, vectors[i].out));
  }
}

/**
 * @brief   Requests of all sizes return the beginning of full blocks.
 */
static void test_drbg_sizes(void) {
  static uint8_t large[BLE_DRBG_REQUEST_MAX + 1U];
  ble_drbg_t drbg, full;
  uint8_t out[50], expected[48];
  size_t n;

  load_generator(&drbg, &software);
  load_generator(&full, &software);
  for (n = 0U; n <= sizeof expected; n++) {
    memset(out, FILL, sizeof out);
    CHECK(bleDrbgGenerate(&drbg, out + 1, n));
    CHECK(bleDrbgGenerate(&full, expected, (n + 15U) & ~(size_t)15U));
    CHECK(memcmp(out + 1, expected, n) == 0);
    CHECK(out[0] == FILL);
    CHECK(is_filled(out + 1U + n, FILL, sizeof out - 1U - n));
  }

  /* The end of the largest request and the next block, computed with
     OpenSSL.*/
  load_generator(&drbg, &software);
  large[BLE_DRBG_REQUEST_MAX] = FILL;
  CHECK(bleDrbgGenerate(&drbg, large, BLE_DRBG_REQUEST_MAX));
  CHECK(is_hex(large + BLE_DRBG_REQUEST_MAX - 16U,
               "0b6c5c9f96853016dd2cbac46cbe3591"));
  CHECK(large[BLE_DRBG_REQUEST_MAX] == FILL);
  CHECK(bleDrbgGenerate(&drbg, out, 16U));
  CHECK(is_hex(out, "294bec5fdfe1da14de4443125b1bc37d"));
}

/**
 * @brief   Carry of the counter block through each of its octets.
 */
static void test_drbg_carry(void) {
  ble_drbg_t drbg;
  uint8_t key[16], v[16], out[16], expected[16];
  unsigned ones;

  for (ones = 0U; ones <= sizeof v; ones++) {
    load_generator(&drbg, &software);
    memcpy(key, drbg.key, sizeof key);
    memset(v, 0x5B, sizeof v);
    memset(v + sizeof v - ones, 0xFF, ones);
    memcpy(drbg.v, v, sizeof v);
    memset(v + sizeof v - ones, 0, ones);
    if (ones < sizeof v) {
      v[sizeof v - ones - 1U] = 0x5CU;
    }
    CHECK(bleAesEncrypt(NULL, key, v, expected));
    CHECK(bleDrbgGenerate(&drbg, out, sizeof out));
    CHECK(memcmp(out, expected, sizeof out) == 0);
  }
}

/**
 * @brief   Calls that are refused before the block encryption is used.
 */
static void test_drbg_limits(void) {
  static uint8_t out[BLE_DRBG_REQUEST_MAX + 1U];
  ble_drbg_t drbg, copy;

  /* Not instantiated.*/
  memset(&drbg, 0, sizeof drbg);
  memset(out, FILL, sizeof out);
  CHECK(!bleDrbgGenerate(&drbg, out, 1U));
  CHECK(!bleDrbgGenerate(&drbg, out, 0U));

  /* A request that is too large does not change anything.*/
  load_generator(&drbg, &software);
  memcpy(&copy, &drbg, sizeof copy);
  CHECK(!bleDrbgGenerate(&drbg, out, sizeof out));
  CHECK(!bleDrbgGenerate(&drbg, out, SIZE_MAX));
  CHECK(memcmp(&drbg, &copy, sizeof drbg) == 0);
  CHECK(is_filled(out, FILL, sizeof out));

  /* The number of requests.*/
  CHECK(drbg.request == 1U);
  CHECK(bleDrbgGenerate(&drbg, out, 1U));
  CHECK(drbg.request == 2U);
  drbg.request = BLE_DRBG_REQUESTS_MAX;
  CHECK(bleDrbgGenerate(&drbg, out, 1U));
  memset(out, FILL, sizeof out);
  CHECK(!bleDrbgGenerate(&drbg, out, 1U));
  CHECK(!bleDrbgGenerate(&drbg, out, 1U));
  CHECK(is_filled(out, FILL, sizeof out));
}

/**
 * @brief   Failure of the block encryption at each of its calls.
 */
static void test_drbg_failures(void) {
  meter_t meter = {0U, 0U};
  ble_aes_t metered = {metered_encrypt, NULL};
  ble_drbg_t drbg;
  uint8_t seed[BLE_DRBG_SEED_SIZE], out[40];
  unsigned blocks;

  metered.arg = &meter;
  (void)load(seed, seed_hex);
  for (meter.fail_at = 1U; meter.fail_at <= 2U; meter.fail_at++) {
    meter.calls = 0U;
    memset(&drbg, 0xFF, sizeof drbg);
    CHECK(!bleDrbgInstantiate(&drbg, &metered, seed));
    CHECK(meter.calls == meter.fail_at);
    CHECK(is_filled(&drbg, 0U, sizeof drbg));
    CHECK(!bleDrbgGenerate(&drbg, out, 1U));
  }

  /* Three blocks of output and two for the new state.*/
  blocks = 5U;
  meter.fail_at = 0U;
  load_generator(&drbg, &metered);
  meter.calls = 0U;
  CHECK(bleDrbgGenerate(&drbg, out, 33U));
  CHECK(meter.calls == blocks);
  while (blocks > 0U) {
    meter.fail_at = 0U;
    load_generator(&drbg, &metered);
    meter.calls = 0U;
    meter.fail_at = blocks;
    memset(out, FILL, sizeof out);
    CHECK(!bleDrbgGenerate(&drbg, out, 33U));
    CHECK(meter.calls == blocks);
    CHECK(is_filled(out, 0U, 33U));
    CHECK(is_filled(out + 33, FILL, sizeof out - 33U));
    CHECK(is_filled(&drbg, 0U, sizeof drbg));
    CHECK(!bleDrbgGenerate(&drbg, out, 1U));
    blocks--;
  }
}

/*===========================================================================*/
/* Main.                                                                     */
/*===========================================================================*/

/**
 * @brief   Runs all tests, the first failure ends the program.
 *
 * @return              Zero.
 */
int main(void) {

  test_bytes();
  test_aes_vectors();
  test_aes_chain();
  test_ccm_vectors();
  test_ccm_sizes();
  test_ccm_authentication();
  test_ccm_limits();
  test_ccm_failures();
  test_drbg_vectors();
  test_drbg_sizes();
  test_drbg_carry();
  test_drbg_limits();
  test_drbg_failures();
  printf("BLE cryptography: passed\n");

  return 0;
}
