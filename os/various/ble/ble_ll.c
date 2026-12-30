/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Connectable peripheral Link Layer. No radio, RT or profile dependencies.
 */
#include "ble_ll.h"
#include "ble_ll_access.h"
#include "ble_bytes.h"
#include <string.h>

static bool timing(ble_ll_timing_t *t, const uint8_t *p) {
  unsigned i = bleGet16(p + 3), latency = bleGet16(p + 5), timeout = bleGet16(p + 7);

  if ((i < 6U) || (i > 3200U) || (p[0] == 0U) || (p[0] > 8U) ||
      (p[0] >= i) || (bleGet16(p + 1) > i) || (latency > 499U) ||
      (timeout < 10U) || (timeout > 3200U) ||
      (4U * timeout <= (1U + latency) * i)) {
    return false;
  }
  *t = (ble_ll_timing_t) {bleGet16(p + 1), i, latency, timeout, p[0]};
  return true;
}

static bool used(const uint8_t *map, unsigned channel) {

  return (map[channel / 8U] & (1U << (channel % 8U))) != 0U;
}

static bool valid_map(const uint8_t *map) {
  unsigned i, count = 0U;

  for (i = 0U; i < 37U; ++i) {
    count += used(map, i);
  }
  return ((map[4] & 0xE0U) == 0U) && (count >= 2U);
}

static void install_map(ble_ll_connection_t *b, const uint8_t *map) {
  unsigned i;

  memcpy(b->map, map, 5U);
  b->used = 0U;
  for (i = 0U; i < 37U; ++i) {
    if (used(map, i)) {
      b->remap[b->used++] = i;
    }
  }
}

bool bleLlConnect(ble_ll_connection_t *b, ble_ll_link_t *l,
                  const uint8_t *p, size_t size, const uint8_t local[6],
                  uint32_t rx_end, uint32_t ticks_us) {
  uint32_t aa;
  ble_ll_timing_t t;
  unsigned hop;

  if (!p || !local || !ticks_us || ticks_us > UINT32_MAX / 32000000U ||
      size != 36U || ((p[0] & 0x8FU) != 0x85U) || (p[1] != 34U) ||
      memcmp(p + 8, local, 6U)) {
    return false;
  }
  aa = bleGet16(p + 14) | ((uint32_t)bleGet16(p + 16) << 16);
  hop = p[35] & 31U;
  if (!bleLlAccessValid(aa) || (hop < 5U) || (hop > 16U) ||
      !valid_map(p + 30) || !timing(&t, p + 21)) {
    return false;
  }
  memset(b, 0, sizeof *b);
  memset(l, 0, sizeof *l);
  l->access = aa;
  l->crc = bleGet16(p + 18) | ((uint32_t)p[20] << 16);
  l->hop = hop;
  l->last_rx = rx_end;
  l->anchor = rx_end + (1U + t.offset) * 1250U * ticks_us;
  b->window_us = t.size * 1250U;
  b->timing = t;
  b->csa2 = (p[0] & 0x20U) != 0U;
  install_map(b, p + 30);
  return true;
}

bool bleLlExpired(const ble_ll_connection_t *b, const ble_ll_link_t *l,
                  uint32_t now, uint32_t ticks_us) {

  if (!l->pending) {
    return l->events >= 6U;
  }
  return (uint32_t)(now - l->last_rx) >= b->timing.timeout * 10000U * ticks_us;
}

static uint8_t channel(const ble_ll_connection_t *b, ble_ll_link_t *l) {
  unsigned ch, index;

  if (b->csa2) {
    uint16_t id = (uint16_t)(l->access ^ (l->access >> 16));
    uint16_t r = (uint16_t)l->events ^ id;
    unsigned i;

    /* CSA #2. Permute each octet separately before multiply-add. */
    for (i = 0U; i < 3U; ++i) {
      r = ((r & 0xAAAAU) >> 1) | ((r & 0x5555U) << 1);
      r = ((r & 0xCCCCU) >> 2) | ((r & 0x3333U) << 2);
      r = ((r & 0xF0F0U) >> 4) | ((r & 0x0F0FU) << 4);
      r = 17U * r + id;
    }
    r ^= id;
    ch = r % 37U;
    index = (b->used * (uint32_t)r) >> 16;
  }
  else {
    l->channel = (l->channel + l->hop) % 37U;
    ch = l->channel;
    index = ch % b->used;
  }
  return used(b->map, ch) ? ch : b->remap[index];
}

ble_ll_window_t bleLlNext(ble_ll_connection_t *b, ble_ll_link_t *l,
                          uint32_t ticks_us) {
  uint16_t event = (uint16_t)l->events;
  ble_ll_window_t window;
  unsigned lead, limit;

  if (b->new_map && (b->map_instant == event)) {
    install_map(b, b->next_map);
    b->new_map = false;
  }
  if (b->new_time && (b->time_instant == event)) {
    b->timing = b->update;
    b->window_us = b->timing.size * 1250U;
    l->anchor += b->timing.offset * 1250U * ticks_us;
    b->new_time = false;
  }
  window.channel = channel(b, l);
  /* Allow 600 ppm of relative clock drift. The other 700 microseconds are for
     the time error of the radio and for a central that is not on time. Beyond
     half the interval less T_IFS the windows would overlap and each would lose
     its beginning to the one before. */
  lead = BLE_LL_WINDOW_LEAD_US +
         (l->anchor - l->last_rx) / ((ticks_us * 1000000U) / 600U);
  limit = b->timing.interval * 625U - 150U;
  if (lead > limit) {
    lead = limit;
  }
  window.start = l->anchor - lead * ticks_us;
  window.window_us = b->window_us + 2U * lead;
  return window;
}

static int queue(ble_ll_connection_t *b, const uint8_t *p, unsigned n) {
  uint8_t *f;

  if ((b->queued >= 2U) || (n > sizeof b->control[0] - 2U)) {
    return -1;
  }
  f = b->control[b->queued++];
  f[0] = 3U;
  f[1] = n;
  memcpy(f + 2, p, n);
  return 0;
}

bool bleLlTakeControl(ble_ll_connection_t *b, ble_ll_slot_t *slot) {

  if (slot->prepared || !b->queued) {
    return false;
  }
  memcpy(slot->frame, b->control[0], b->control[0][1] + 2U);
  slot->prepared = true;
  if (--b->queued) {
    memcpy(b->control[0], b->control[1], sizeof b->control[0]);
  }
  return true;
}

static bool future(uint16_t event, uint16_t instant) {

  return (uint16_t)(instant - event) <= 32767U && instant != event;
}

int bleLlControl(ble_ll_connection_t *b, uint16_t event,
                 const uint8_t *p, size_t n, bool encryption) {
  uint16_t instant;

  if (!p || !n) {
    return -1;
  }
  switch (p[0]) {
  case 0: /* LL_CONNECTION_UPDATE_IND */
    if ((n != 12U) || b->new_time || !future(event, bleGet16(p + 10)) ||
        !timing(&b->update, p + 1)) {
      return -1;
    }
    b->time_instant = bleGet16(p + 10);
    b->new_time = true;
    return 0;
  case 1: /* LL_CHANNEL_MAP_IND */
    if ((n != 8U) || b->new_map || !valid_map(p + 1)) {
      return -1;
    }
    instant = bleGet16(p + 6);
    if (!future(event, instant)) {
      return -1;
    }
    memcpy(b->next_map, p + 1, 5U);
    b->map_instant = instant;
    b->new_map = true;
    return 0;
  case 2:
    return -1;
  case 3: /* A security adapter must consume a supported encryption request. */
    return queue(b, (uint8_t[]) {0x0D, 0x06}, 2);
  case 8:
    if (n != 9U) {
      return -1;
    }
    return queue(b, (uint8_t[]) {9, encryption ? p[1] & 1U : 0U, 0x40, 0, 0, 0, 0, 0, 0}, 9);
  case 12:
    if (b->version || (n != 6U)) {
      return 0;
    }
    b->version = true;
    return queue(b, (uint8_t[]) {12, 9, 0xFF, 0xFF, 1, 0}, 6);
  case 7: case 9: case 13: case 17: case 19:
    return 0;
  default:
    return queue(b, (uint8_t[]) {7, p[0]}, 2);
  }
}

unsigned bleLlCandidate(const ble_ll_link_t *link) {

  return link->current ^ (unsigned)link->pending;
}

void bleLlHeaders(const ble_ll_link_t *link, uint8_t headers[4]) {
  unsigned i;

  /* The peer's NESN selects either the still unacknowledged packet or
     its successor. Return the inverse of its SN as our acknowledgment. */
  for (i = 0U; i < 4U; ++i) {
    const ble_ll_slot_t *slot = &link->slot[i & 1U];

    headers[i] = (slot->frame[1] == 0U ? 1U : slot->frame[0]) |
                 ((i & 1U) << 3) | ((i & 2U) == 0U ? 4U : 0U);
  }
}

int bleLlTrack(ble_ll_link_t *link, const ble_ll_result_t *r,
               uint32_t interval, uint32_t ticks_us) {
  const uint8_t *rx = r->frame;
  unsigned sn, requested;

  if ((r->outcome == BLE_LL_REPLIED) &&
      (!rx || (r->length != rx[1]) || (r->length > 31U) ||
       !link->slot[(rx[0] >> 2) & 1U].prepared)) {
    return -1;
  }
  link->events++;
  link->anchor += interval;
  if (r->outcome == BLE_LL_LATE) {
    link->late++;
    return 0;
  }
  if (r->outcome != BLE_LL_REPLIED) {
    if (r->outcome == BLE_LL_BAD_CRC) {
      link->crc_errors++;
    }
    else {
      link->misses++;
    }
    return 0;
  }
  link->replies++;
  link->last_rx = r->rx_end;
  /* Rebase on actual packet start, accounting for variable packet length.
     Never accumulate thread wakeup latency into the next anchor. */
  link->anchor = r->rx_end - (10U + rx[1]) * 8U * ticks_us + interval;
  sn = (rx[0] >> 3) & 1U;
  requested = (rx[0] >> 2) & 1U;
  if (link->pending && (requested != link->current)) {
    link->slot[link->current].prepared = false;
  }
  link->current = requested;
  link->pending = true;
  if (sn != link->expected) {
    link->duplicates++;
    return 0;
  }
  link->expected ^= 1U;
  return 1;
}
