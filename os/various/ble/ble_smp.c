/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE Secure Connections responder with Passkey Entry.
 * The transport never sees the local passkey. No legacy pairing fallback.
 */
#include "ble_smp.h"
#include "ble_bytes.h"
#include <string.h>

void bleSmpReset(ble_smp_t *sm) {

  bleWipe(sm, sizeof *sm);
}

bool bleSmpInit(ble_smp_t *sm, const ble_smp_ops_t *ops, void *arg,
                const uint8_t address[6], const uint8_t irk[16], bool bonded) {

  bleSmpReset(sm);
  if (!address || !irk || !ops || !ops->keypair || !ops->random ||
      !ops->f4 || !ops->f5 || !ops->f6 || !ops->agreement || !ops->send ||
      !ops->save || !ops->event || (!bonded && ops->keypair(sm->priv, sm->pub))) {
    bleSmpReset(sm);
    return false;
  }
  sm->ops = ops;
  sm->arg = arg;
  sm->address = address;
  sm->irk = irk;
  sm->bonded = bonded;
  return true;
}

void bleSmpStart(ble_smp_t *sm, unsigned type, const uint8_t address[6]) {

  sm->a[0] = type;
  sm->b[0] = 1U;
  bleReverse(sm->a + 1, address, 6U);
  bleReverse(sm->b + 1, sm->address, 6U);
}

static void send(ble_smp_t *sm, const uint8_t *p, unsigned n) {

  if (!sm->error && !sm->ops->send(sm->arg, p, n)) {
    sm->error = 2U;
  }
}

static void finish(ble_smp_t *sm, ble_smp_phase_t phase) {

  /* Clear the contiguous key and transcript fields, then the passkey. */
  bleWipe((uint8_t *)sm + offsetof(ble_smp_t, priv), sizeof *sm - offsetof(ble_smp_t, priv));
  bleWipe(&sm->passkey, sizeof sm->passkey);
  sm->phase = phase;
  sm->elapsed_ms = 0U;
}

static void reject(ble_smp_t *sm, uint8_t reason) {

  finish(sm, BLE_SMP_FAILED);
  sm->ops->event(sm->arg, BLE_SMP_REJECT, reason);
  send(sm, (uint8_t[]) {5, reason}, 2U);
}

static void value(ble_smp_t *sm, uint8_t op, const uint8_t *v) {
  uint8_t p[17] = {op};

  bleReverse(p + 1, v, 16U);
  send(sm, p, sizeof p);
  bleWipe(p, sizeof p);
}

/* The central's confirm, local input and worker completion may arrive
   in any order. Only the owner can advance the round. */
static void proceed(ble_smp_t *sm) {
  uint8_t z, cb[16];

  if (sm->error || (sm->phase != BLE_SMP_CONFIRM) || !sm->entered ||
      !sm->have_confirm || !sm->agreed) {
    return;
  }
  z = 0x80U | ((sm->passkey >> sm->round) & 1U);
  sm->ops->random(sm->nb, 16U);
  sm->ops->f4(sm->pub, sm->peer, sm->nb, z, cb);
  value(sm, 3U, cb);
  bleWipe(cb, sizeof cb);
  sm->have_confirm = false;
  sm->phase = BLE_SMP_NONCE;
}

void bleSmpAgreement(ble_smp_t *sm, const uint8_t *shared) {

  if ((sm->phase != BLE_SMP_CONFIRM) || sm->agreed || sm->error) {
    return;
  }
  if (!shared) {
    reject(sm, 10U);
    return;
  }
  memcpy(sm->dh, shared, sizeof sm->dh);
  sm->agreed = true;
  proceed(sm);
}

void bleSmpPasskey(ble_smp_t *sm, unsigned passkey) {

  if ((sm->phase != BLE_SMP_CONFIRM) || sm->entered || sm->error) {
    return;
  }
  if (passkey > 999999U) {
    reject(sm, 1U);
    return;
  }
  sm->passkey = passkey;
  sm->entered = true;
  proceed(sm);
}

void bleSmpCancel(ble_smp_t *sm) {

  if ((sm->phase == BLE_SMP_CONFIRM) && !sm->entered && !sm->error) {
    reject(sm, 1U);
  }
}

static void check_dh(ble_smp_t *sm, const uint8_t *check) {
  uint8_t r[16] = {0}, mac[16], expected[16], actual[16];
  unsigned i;

  for (i = 0U; i < 3U; ++i) {
    r[15U - i] = sm->passkey >> (8U * i);
  }
  bleWipe(&sm->passkey, sizeof sm->passkey);
  sm->ops->f5(sm->dh, sm->na, sm->nb, sm->a, sm->b, mac, sm->ltk);
  bleWipe(sm->dh, sizeof sm->dh);
  sm->ops->f6(mac, sm->na, sm->nb, r, sm->io, sm->a, sm->b, expected);
  bleReverse(actual, check, 16U);
  if (!bleSame(expected, actual, 16U)) {
    reject(sm, 11U);
  }
  else {
    sm->ops->f6(mac, sm->nb, sm->na, r, (uint8_t[]) {13, 0, 2}, sm->b, sm->a, expected);
    value(sm, 13U, expected);
    sm->phase = BLE_SMP_WAIT_ENCRYPT;
  }
  bleWipe(r, sizeof r);
  bleWipe(mac, sizeof mac);
  bleWipe(expected, sizeof expected);
  bleWipe(actual, sizeof actual);
}

static void save(ble_smp_t *sm, uint8_t type, const uint8_t *address) {

  if (!sm->encrypted || sm->bonded || sm->error || sm->phase != BLE_SMP_WAIT_ID ||
      !sm->ops->save(sm->arg, type, address, sm->peer_irk, sm->ltk)) {
    sm->error = 21U;
    return;
  }
  sm->bonded = true;
  finish(sm, BLE_SMP_BONDED);
  sm->ops->event(sm->arg, BLE_SMP_SAVED, 1U);
}

void bleSmpEncrypted(ble_smp_t *sm) {

  if (sm->error || sm->encrypted ||
      (!sm->bonded && sm->phase != BLE_SMP_WAIT_ENCRYPT)) {
    sm->error = 22U;
    return;
  }
  sm->encrypted = true;
  if (sm->bonded) {
    finish(sm, BLE_SMP_BONDED);
    return;
  }
  if (sm->keys_out) {
    uint8_t address[8] = {9, 1};

    value(sm, 8U, sm->irk);
    memcpy(address + 2, sm->address, 6U);
    send(sm, address, sizeof address);
  }
  if (sm->keys_in) {
    sm->phase = BLE_SMP_WAIT_IRK;
  }
  else {
    uint8_t addr[6];

    bleReverse(addr, sm->a + 1, 6U);
    sm->phase = BLE_SMP_WAIT_ID;
    save(sm, sm->a[0], addr);
  }
}

bool bleSmpAuthorized(const ble_smp_t *sm) {

  return sm->encrypted && sm->bonded && sm->phase == BLE_SMP_BONDED && !sm->error;
}

const uint8_t *bleSmpKey(const ble_smp_t *sm, const uint8_t saved[16]) {

  if (sm->error || sm->encrypted) {
    return NULL;
  }
  if (sm->bonded) {
    return saved;
  }
  return sm->phase == BLE_SMP_WAIT_ENCRYPT ? sm->ltk : NULL;
}

void bleSmpPoll(ble_smp_t *sm, uint32_t elapsed_ms, bool can_request) {
  unsigned limit = sm->phase == BLE_SMP_FAILED ? 500U : 30000U;

  if (sm->error || (sm->phase == BLE_SMP_BONDED)) {
    return;
  }
  if (elapsed_ms > limit - sm->elapsed_ms) {
    sm->error = 3U;
    return;
  }
  sm->elapsed_ms += elapsed_ms;
  if (can_request && !sm->requested && (sm->phase == BLE_SMP_IDLE) &&
      (sm->elapsed_ms >= 180U)) {
    send(sm, (uint8_t[]) {11, 13}, 2U);
    sm->requested = true;
  }
}

static void pairing_request(ble_smp_t *sm, const uint8_t *p) {

  if (((p[1] != 0U) && (p[1] != 1U) && (p[1] != 4U)) ||
      p[2] || ((p[3] & 11U) != 9U)) {
    reject(sm, 3U);
    return;
  }
  if (p[4] != 16U) {
    reject(sm, 6U);
    return;
  }
  sm->io[0] = p[3];
  sm->io[1] = p[2];
  sm->io[2] = p[1];
  sm->keys_in = p[5] & 2U;
  sm->keys_out = p[6] & 2U;
  if (!sm->keys_in && sm->a[0] && ((sm->a[1] & 0xC0U) != 0xC0U)) {
    reject(sm, 3U);
    return;
  }
  send(sm, (uint8_t[]) {2, 2, 0, 13, 16, sm->keys_in, sm->keys_out}, 7U);
  sm->phase = BLE_SMP_PUBLIC_KEY;
}

static void public_key(ble_smp_t *sm, const uint8_t *p) {
  static const uint8_t debug_x[] = {
    0x20, 0xb0, 0x03, 0xd2, 0xf2, 0x97, 0xbe, 0x2c, 0x5e, 0x2c, 0x83, 0xa7, 0xe9, 0xf9, 0xa5, 0xb9,
    0xef, 0xf4, 0x91, 0x11, 0xac, 0xf4, 0xfd, 0xdb, 0xcc, 0x03, 0x01, 0x48, 0x0e, 0x35, 0x9d, 0xe6
  };
  uint8_t key[65] = {12};

  bleReverse(sm->peer, p + 1, 32U);
  bleReverse(sm->peer + 32, p + 33, 32U);
  if (bleSame(sm->pub, sm->peer, 32U) || bleSame(debug_x, sm->peer, 32U)) {
    reject(sm, 10U);
    return;
  }
  bleReverse(key + 1, sm->pub, 32U);
  bleReverse(key + 33, sm->pub + 32, 32U);
  send(sm, key, sizeof key);
  if (sm->error || !sm->ops->agreement(sm->arg, sm->priv, sm->peer)) {
    reject(sm, 10U);
    return;
  }
  bleWipe(sm->priv, sizeof sm->priv);
  sm->phase = BLE_SMP_CONFIRM;
  sm->ops->event(sm->arg, BLE_SMP_PROMPT, 0U);
}

void bleSmpReceive(ble_smp_t *sm, const uint8_t *p, unsigned n) {

  if (sm->error || (sm->phase == BLE_SMP_FAILED)) {
    return;
  }
  if (!p || !n || (n > 65U)) {
    sm->error = 1U;
    return;
  }
  sm->elapsed_ms = 0U;
  if (*p == 5U) {
    if (n == 2U) {
      sm->ops->event(sm->arg, BLE_SMP_PEER_REJECT, p[1]);
    }
    sm->error = 23U;
  }
  else if (sm->bonded) {
    send(sm, (uint8_t[]) {5, 5}, 2U);
  }
  else if ((*p == 1U) && (sm->phase == BLE_SMP_IDLE) && (n == 7U)) {
    pairing_request(sm, p);
  }
  else if ((*p == 12U) && (sm->phase == BLE_SMP_PUBLIC_KEY) && (n == 65U)) {
    public_key(sm, p);
  }
  else if ((*p == 3U) && (n == 17U) && (sm->phase == BLE_SMP_CONFIRM) &&
           !sm->have_confirm) {
    bleReverse(sm->ca, p + 1, 16U);
    sm->have_confirm = true;
    proceed(sm);
  }
  else if ((*p == 4U) && (n == 17U) && (sm->phase == BLE_SMP_NONCE)) {
    uint8_t ca[16];
    uint8_t z = 0x80U | ((sm->passkey >> sm->round) & 1U);

    bleReverse(sm->na, p + 1, 16U);
    sm->ops->f4(sm->peer, sm->pub, sm->na, z, ca);
    if (!bleSame(ca, sm->ca, 16U)) {
      reject(sm, 4U);
    }
    else {
      value(sm, 4U, sm->nb);
      sm->phase = ++sm->round == 20U ? BLE_SMP_DH_CHECK : BLE_SMP_CONFIRM;
    }
    bleWipe(ca, sizeof ca);
  }
  else if ((*p == 13U) && (n == 17U) && (sm->phase == BLE_SMP_DH_CHECK)) {
    check_dh(sm, p + 1);
  }
  else if (sm->encrypted && (*p == 8U) && (n == 17U) &&
           (sm->phase == BLE_SMP_WAIT_IRK)) {
    bleReverse(sm->peer_irk, p + 1, 16U);
    if (bleSame(sm->peer_irk, (uint8_t[16]) {0}, 16U)) {
      reject(sm, 10U);
      return;
    }
    sm->phase = BLE_SMP_WAIT_ID;
  }
  else if (sm->encrypted && (*p == 9U) && (n == 8U) &&
           (sm->phase == BLE_SMP_WAIT_ID) && (p[1] <= 1U) &&
           (!p[1] || ((p[7] & 0xC0U) == 0xC0U))) {
    save(sm, p[1], p + 2);
  }
  else {
    reject(sm, 10U);
  }
}
