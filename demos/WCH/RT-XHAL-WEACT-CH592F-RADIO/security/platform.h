/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Link-time platform contract for the single owner. Only the provisioning
 * path may block for local input. The crypto callbacks must never block
 * on another thread. Fail closed on a hardware fault.
 */

/**
 * @file    platform.h
 * @brief   Platform hooks for BLE pairing and identity storage.
 *
 * @addtogroup HAL_BLE_ADAPTERS
 * @{
 */

#ifndef SC_PLATFORM_H
#define SC_PLATFORM_H

#include "ble_crypto.h"
#include "identity.h"

/**
 * @brief   Reports a non-sensitive reason and halts the demonstration.
 *
 * @param[in] reason       diagnostic string without peer or key material
 *
 * @api
 */
void scFatal(const char *reason) __attribute__((noreturn));

/**
 * @brief   Encrypts one AES block using the selected implementation.
 *
 * @param[in] key          128-bit key in most significant byte first order
 * @param[in] in           input block
 * @param[out] out         encrypted block, may alias input
 *
 * @api
 */
void scAes128(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]);

/**
 * @brief   Initializes the local deterministic random generator.
 *
 * @param[in] seed         32 bytes of trusted seed material
 *
 * @api
 */
void scSeed(const uint8_t seed[32]);

/**
 * @brief   Reads one seed from the wired provisioning interface.
 * @details Call only after both identity slots have been verified blank.
 * @return                 True if a valid seed was received.
 *
 * @api
 */
bool scProvision(void);

/**
 * @brief   Obtains random bytes from the initialized generator.
 *
 * @param[out] out         destination buffer
 * @param[in] n            requested byte count
 * @return                 True if the request succeeded.
 *
 * @api
 */
bool scRandom(uint8_t *out, size_t n);
extern const ble_crypto_t scCrypto;

/**
 * @brief   Validates the selected profile and loads a persistent identity.
 * @note    Generation zero means both sectors are blank. Never reinitialize a
 *          foreign or damaged record. The platform owns the on-flash encoding.
 *
 * @param[out] identity    profile identity when present
 * @param[out] generation  selected generation, zero for a blank store
 * @return                 False for an unsafe or invalid store.
 *
 * @api
 */
bool scBondOpen(Identity *identity, uint32_t *generation);

/**
 * @brief   Commits a changed identity using the inactive slot.
 *
 * @param[in] identity     identity to store
 * @param[in,out] generation current generation, updated on success
 * @return                 True if the identity is durable.
 *
 * @api
 */
bool scBondSave(const Identity *identity, uint32_t *generation);
#endif

/** @} */
