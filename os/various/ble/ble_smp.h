/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE Secure Connections peripheral, Passkey Entry, one bond per instance.
 * All entry points run on the owner thread. No host globals or OS types.
 */

/**
 * @file    ble_smp.h
 * @brief   LE Secure Connections peripheral pairing and bond resumption.
 *
 * @addtogroup BLE_PROTOCOL
 * @{
 */

#ifndef BLE_SMP_H
#define BLE_SMP_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  BLE_SMP_IDLE, BLE_SMP_PUBLIC_KEY, BLE_SMP_CONFIRM, BLE_SMP_NONCE,
  BLE_SMP_DH_CHECK, BLE_SMP_WAIT_ENCRYPT, BLE_SMP_WAIT_IRK, BLE_SMP_WAIT_ID,
  BLE_SMP_BONDED, BLE_SMP_FAILED
} ble_smp_phase_t;

typedef enum {
  BLE_SMP_REJECT, BLE_SMP_PEER_REJECT, BLE_SMP_PROMPT, BLE_SMP_SAVED
} ble_smp_event_t;

/* Callbacks are synchronous except agreement. Copy borrowed inputs on
   return. Submit a completed agreement via bleSmpAgreement() on the owner.
   Join or cancel the worker before resetting this instance. Crypto inputs
   are MSB first. Addresses in the application's bond store are wire order.
   Keypair returns zero on success. Random must fail closed on entropy loss. */
typedef struct {
  int (*keypair)(uint8_t *private_key, uint8_t *public_key);
  void (*random)(uint8_t *data, unsigned size);
  void (*f4)(const uint8_t *, const uint8_t *, const uint8_t *, uint8_t, uint8_t *);
  void (*f5)(const uint8_t *, const uint8_t *, const uint8_t *, const uint8_t *,
             const uint8_t *, uint8_t *, uint8_t *);
  void (*f6)(const uint8_t *, const uint8_t *, const uint8_t *, const uint8_t *,
             const uint8_t *, const uint8_t *, const uint8_t *, uint8_t *);
  bool (*agreement)(void *arg, const uint8_t *private_key, const uint8_t *peer);
  bool (*send)(void *arg, const uint8_t *data, unsigned size);
  bool (*save)(void *arg, uint8_t type, const uint8_t *address,
               const uint8_t *irk, const uint8_t *ltk);
  void (*event)(void *arg, ble_smp_event_t event, uint8_t reason);
} ble_smp_ops_t;

typedef struct {
  const ble_smp_ops_t *ops;
  void *arg;
  const uint8_t *address, *irk;
  ble_smp_phase_t phase;
  uint32_t elapsed_ms, passkey;
  uint8_t error, round, keys_in, keys_out;
  bool bonded, encrypted, entered, have_confirm, requested, agreed;
  uint8_t priv[32], pub[64], peer[64], dh[32], a[7], b[7], io[3];
  uint8_t ca[16], na[16], nb[16], ltk[16], peer_irk[16];
} ble_smp_t;

/**
 * @brief   Initializes one security manager and prepares fresh pairing if
 *          needed.
 * @note    Initialize before advertising. The static random local address, IRK
 *          and operations table remain valid through disconnect.
 *
 * @param[out] sm          manager storage
 * @param[in] ops          persistent provider and protocol callbacks
 * @param[in] arg          context passed to callbacks
 * @param[in] address      local identity address
 * @param[in] irk          local identity resolving key
 * @param[in] bonded       whether an existing bond will be resumed
 * @return                 True if the configuration and initial key setup
 *                         succeeded.
 *
 * @api
 */
bool bleSmpInit(ble_smp_t *sm, const ble_smp_ops_t *ops, void *arg,
                const uint8_t address[6], const uint8_t irk[16], bool bonded);

/**
 * @brief   Starts a security session for the accepted peer.
 *
 * @param[in,out] sm       initialized manager
 * @param[in] type         peer address type
 * @param[in] address      peer address from the connection request
 *
 * @api
 */
void bleSmpStart(ble_smp_t *sm, unsigned type, const uint8_t address[6]);

/**
 * @brief   Wipes all session state and key material held by the manager.
 *
 * @param[in,out] sm       manager to clear
 *
 * @api
 */
void bleSmpReset(ble_smp_t *sm);

/**
 * @brief   Processes one complete SMP message on its fixed channel.
 *
 * @param[in,out] sm       active manager
 * @param[in] data         SMP opcode and operands
 * @param[in] size         message size in bytes
 *
 * @api
 */
void bleSmpReceive(ble_smp_t *sm, const uint8_t *data, unsigned size);

/**
 * @brief   Supplies the passkey entered locally for the pending request.
 *
 * @param[in,out] sm       active manager
 * @param[in] passkey      numeric value of the six decimal digits
 *
 * @api
 */
void bleSmpPasskey(ble_smp_t *sm, unsigned passkey);

/**
 * @brief   Cancels local passkey entry.
 *
 * @param[in,out] sm       active manager
 *
 * @api
 */
void bleSmpCancel(ble_smp_t *sm);

/**
 * @brief   Delivers the key agreement result on the owner thread.
 *
 * @param[in,out] sm       active manager
 * @param[in] shared       shared secret or NULL on worker failure
 *
 * @api
 */
void bleSmpAgreement(ble_smp_t *sm, const uint8_t *shared);

/**
 * @brief   Advances pairing timers and pending security requests.
 *
 * @param[in,out] sm       active manager
 * @param[in] elapsed_ms   elapsed whole milliseconds since the last poll
 * @param[in] can_request  whether a security request may be queued
 *
 * @api
 */
void bleSmpPoll(ble_smp_t *sm, uint32_t elapsed_ms, bool can_request);

/**
 * @brief   Reports successful authenticated encryption startup.
 * @note    Notify only after MIC verification of LL_START_ENC_RSP.
 *
 * @param[in,out] sm       active manager
 *
 * @api
 */
void bleSmpEncrypted(ble_smp_t *sm);

/**
 * @brief   Checks that encryption and bonding have completed without errors.
 *
 * @param[in] sm           active manager
 * @return                 True if the security manager permits protected
 *                         traffic.
 *
 * @api
 */
bool bleSmpAuthorized(const ble_smp_t *sm);

/**
 * @brief   Selects the saved or newly established long-term key.
 *
 * @param[in] sm           security manager
 * @param[in] saved        long-term key of the matched bond
 * @return                 Borrowed key or NULL when encryption cannot start.
 *
 * @api
 */
const uint8_t *bleSmpKey(const ble_smp_t *sm, const uint8_t saved[16]);

#endif

/** @} */
