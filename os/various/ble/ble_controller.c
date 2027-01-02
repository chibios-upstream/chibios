/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_controller.h"
#include "ble_bytes.h"

void bleControllerReset(ble_controller_t *c) {

  bleWipe(c, sizeof *c);
}

bool bleControllerConnect(ble_controller_t *c, const ble_controller_ops_t *ops,
                          const uint8_t *frame, size_t size, const uint8_t local[6],
                          uint32_t rx_end, uint32_t ticks_us) {

  if (!ops || (ops->crypto && (!ops->crypto->encrypt || !ops->crypto->random ||
                               !ops->key || !ops->encrypted)) ||
      (!ops->crypto && (ops->key || ops->encrypted)) ||
      !bleLlConnect(&c->conn, &c->ll, frame, size, local, rx_end, ticks_us)) {
    return false;
  }
  bleWipe(&c->channels, sizeof c->channels);
  bleWipe(&c->security, sizeof c->security);
  c->tokens[0] = c->tokens[1] = 0U;
  c->ops = ops;
  c->security.provider = ops->crypto;
  c->ticks_us = ticks_us;
  return true;
}

bool bleControllerExpired(const ble_controller_t *c, uint32_t now) {

  return !c->ops || c->security.error ||
         bleLlExpired(&c->conn, &c->ll, now, c->ticks_us);
}

static bool stage(ble_controller_t *c, void *arg, ble_ll_slot_t *slot) {
  uint8_t *p = slot->frame;
  size_t n = 0U;

  /* A retained frame already owns its counter and MIC. Never rebuild it. */
  if (slot->prepared) {
    return true;
  }
  c->tokens[slot - c->ll.slot] = 0U;
  if (!bleLlTakeControl(&c->conn, slot)) {
    bool paused = bleLlCryptoPaused(&c->security);

    if (paused || !bleChannelsTake(&c->channels, p)) {
      if (!paused && c->ops->transmit) {
        uint16_t token = 0U;

        n = c->ops->transmit(arg, p + 6, &token);
        if (n) {
          c->tokens[slot - c->ll.slot] = token;
        }
        if (n > BLE_ATT_MTU) {
          return false;
        }
      }
      p[0] = n ? 2U : 1U;
      p[1] = n ? bleL2capFragment(BLE_L2CAP_ATT, p + 6, n, 0U, p + 2, 27U) : 0U;
    }
    slot->prepared = true;
  }
  return bleLlCryptoProtect(&c->security, slot);
}

bool bleControllerNext(ble_controller_t *c, void *arg, ble_ll_window_t *window) {

  if (!c->ops || c->security.error) {
    return false;
  }
  *window = bleLlNext(&c->conn, &c->ll, c->ticks_us);
  return stage(c, arg, &c->ll.slot[bleLlCandidate(&c->ll)]);
}

static int control(ble_controller_t *c, void *arg, const uint8_t *p, size_t n) {
  const uint8_t *ltk = NULL;
  int handled;

  if (!n) {
    return -1;
  }
  if (p[0] == 3U && c->ops->key) {
    ltk = c->ops->key(arg);
  }
  handled = bleLlCryptoControl(&c->security, &c->conn, p, n, ltk, c->channels.rx.have != 0U);
  if (handled < 0) {
    return -1;
  }
  if (!handled) {
    if (c->security.stage == BLE_LL_PROTECTED && !c->ops->encrypted(arg)) {
      return -1;
    }
    return 0;
  }
  return bleLlControl(&c->conn, (uint16_t)(c->ll.events - 1U), p, n, c->ops->crypto != NULL);
}

static int dispatch(ble_controller_t *c, void *arg, const ble_ll_result_t *r,
                    uint8_t plain[33]) {
  uint32_t interval = 1250U * c->conn.timing.interval * c->ticks_us;
  unsigned previous = c->ll.current;
  bool pending = c->ll.pending;
  int fresh;

  if (r->outcome == BLE_LL_REPLIED) {
    bool measure = c->ops->measure && (r->length == 31U) &&
                   (c->security.stage == BLE_LL_PROTECTED);

    if (measure) {
      c->ops->measure(arg, true);
    }
    if (!bleLlCryptoOpen(&c->security, r, c->ll.expected, plain)) {
      return -1;
    }
    if (measure) {
      c->ops->measure(arg, false);
    }
  }
  /* Track using wire length, including MIC. No sequence updates or host
     delivery precede authentication. The radio has already sent an ACK. */
  fresh = bleLlTrack(&c->ll, r, interval, c->ticks_us);
  if (fresh < 0) {
    return -1;
  }
  if (r->outcome == BLE_LL_REPLIED) {
    if (pending && previous != c->ll.current && c->tokens[previous]) {
      if (c->ops->acknowledged) {
        c->ops->acknowledged(arg, c->tokens[previous]);
      }
      c->tokens[previous] = 0U;
    }
    bleLlCryptoReplied(&c->security, &c->ll.slot[c->ll.current]);
    c->conn.window_us = 0U;
  }
  if (!fresh) {
    return 0;
  }
  if ((plain[0] & 3U) == 3U) {
    return control(c, arg, plain + 2, plain[1]);
  }
  return bleChannelsReceive(&c->channels, &c->ops->receive, arg,
                            plain[0] & 3U, plain + 2, plain[1]);
}

int bleControllerReceive(ble_controller_t *c, void *arg, const ble_ll_result_t *r) {
  uint8_t plain[33];
  int result;

  if (!c->ops || c->security.error) {
    return -1;
  }
  result = dispatch(c, arg, r, plain);
  bleWipe(plain, sizeof plain);
  return result;
}
