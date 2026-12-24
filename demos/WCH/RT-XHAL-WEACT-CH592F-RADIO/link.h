/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Controlled two-board LE 1M peripheral. Match every CONNECT_IND octet
 * against the trial agreed over UART. No arbitrary peer or host traffic.
 */
#define US(n) ((n) * (CH5_HCLK / 1000000U))

typedef struct {
  uint32_t ads, connected, events, tx, rx, duplicates, closed, errors;
  uint32_t tx_bits, rx_bits, chan_bits, misses, crc, bad;
  uint32_t arms, min_delay, max_delay, late;
} link_stats_t;

#include "ble_ll_access.h"

static uint32_t discover(uint32_t aa, uint32_t crc, unsigned channel,
                         unsigned offset, unsigned second, unsigned ms,
                         link_stats_t *s) {
  static const uint8_t adv[] = {0x40, 19, DEMO_ADVA, DEMO_DATA};
  uint8_t request[36] = {
    0xC5, 34, 0xE1, 0x0D, 0x2C, 0x59, 0x72, 0xD6, DEMO_ADVA,
    [21] = 2, [24] = 16, [28] = 100
  };
  radio_plan_t p = {
    .op = RADIO_TX_RX, .channel = channel, .access = 0x8E89BED6U,
    .crc = 0x555555U, .timeout_us = 2000U, .tx = adv, .tx_size = sizeof adv
  };
  uint32_t start = HAL_LLD_GET_CNT_VALUE();
  unsigned ch;

  memcpy(request + 14, &aa, 4);
  memcpy(request + 18, &crc, 3);
  request[22] = offset;
  for (ch = second - 1U; ch <= second; ++ch) {
    request[30U + ch / 8U] |= 1U << (ch % 8U);
  }
  request[35] = 5U + 2U * (aa % 6U);
  do {
    radio_result_t r;
    uint32_t delta;

    exchange(&p, &r);
    s->ads++;
    delta = r.rx_end - r.tx_end;
    if ((r.status == RADIO_RECEIVED) && (r.length == 34U) &&
        (delta >= US(470U)) && (delta <= US(535U)) &&
        (memcmp(r.frame, request, sizeof request) == 0)) {
      s->connected = 1U;
      return r.rx_end;
    }
    chThdSleepMilliseconds(100U + aa % 11U);
  } while ((uint32_t)(HAL_LLD_GET_CNT_VALUE() - start) < US(ms * 1000U));
  return 0U;
}

static void events(uint32_t aa, uint32_t crc, unsigned second, uint32_t anchor,
                   bool retry, link_stats_t *s) {
  static const uint8_t empty[] = {1, 0};
  unsigned i, raw = 0U, expected = 0U;

  for (i = 0U; i < 6U; ++i) {
    radio_plan_t p = {
      .op = RADIO_RX_REPLY, .access = aa, .crc = crc, .scheduled = true,
      .timeout_us = i == 0U ? 4000U : 2000U,
      .reply = empty, .reply_size = sizeof empty,
      .select = {
        .pattern = {{.mask = 0xF3, .value = 1},
                    {.mask = 0xF3, .value = 3, .length = 2, .bytes = {2, 0x13}}},
        /* Index by NESN and SN. Return the peer's NESN as our SN and
           acknowledge its SN even when the peer repeated a packet. */
        .shift = 2, .headers = {5, 13, 1, 9}
      }
    };
    radio_result_t r;
    uint32_t delay;
    uint8_t header;
    bool drop = retry && (i == 1U);

    /* CSA #1 restricted to the two adjacent channels in the request. */
    raw = (raw + 5U + 2U * (aa % 6U)) % 37U;
    p.channel = ((raw == second - 1U) || (raw == second)) ?
                raw : second - 1U + raw % 2U;
    s->chan_bits |= (p.channel & 1U) << i;
    p.arm_at = anchor - US(i == 0U ? 1750U : 900U);
    p.arm_by = p.arm_at + US(125U);
    if (drop) {
      p.op = RADIO_RX;
      p.reply = NULL;
      p.reply_size = 0U;
    }
    exchange(&p, &r);
    s->events++;
    anchor += US(20000U);
    if (r.status == RADIO_LATE) {
      s->late++;
      s->misses++;
      continue;
    }
    delay = r.armed - p.arm_at;
    s->arms++;
    if (delay < s->min_delay) {
      s->min_delay = delay;
    }
    if (delay > s->max_delay) {
      s->max_delay = delay;
    }
    if (r.status == RADIO_EXPIRED) {
      s->misses++;
      continue;
    }
    if ((r.status == RADIO_BAD_CRC) || (r.status == RADIO_CRC_DISAGREE)) {
      s->crc++;
      continue;
    }
    if ((r.status != (drop ? RADIO_RECEIVED : RADIO_REPLIED)) ||
        (drop && ((r.length != 0U) || ((r.frame[0] & 0xF3U) != 1U)))) {
      s->bad++;
      continue;
    }
    header = r.frame[0];
    s->rx++;
    s->rx_bits |= (uint32_t)header << (4U * i);
    if (i == 0U) {
      anchor = r.rx_end - US(80U) + US(20000U);
    }
    if (((header >> 3) & 1U) != expected) {
      s->duplicates++;
    }
    else {
      expected ^= 1U;
    }
    if (!drop) {
      s->tx++;
      s->tx_bits |= (uint32_t)p.select.headers[(header >> 2) & 3U] << (4U * i);
      if ((header & 3U) == 3U) {
        s->closed = 1U;
        break;
      }
    }
  }
}

static void run(void) {

  print_text("CH592F paired link\r\n");
  while (true) {
    uint8_t b[14];
    link_stats_t s = {.min_delay = UINT32_MAX};
    uint32_t aa, crc, end;
    unsigned second, ms;

    command(b);
    memcpy(&aa, b + 7, sizeof aa);
    ms = b[5] + 256U * b[6];
    crc = b[4] | (b[11] << 8) | (b[12] << 16);
    if (((b[1] != 'L') && (b[1] != 'l')) || (b[3] > 16U) ||
        (ms < 100U) || (ms > 1600U) || !bleLlAccessValid(aa)) {
      print_text("invalid\r\n");
      continue;
    }
    second = b[2] == 37U ? 1U : (b[2] == 38U ? 11U : 36U);
    ready(b, aa);
    end = discover(aa, crc, b[2], b[3], second, ms, &s);
    if (s.connected) {
      events(aa, crc, second, end + US((2U + b[3]) * 1250U), b[1] == 'l', &s);
    }
    print_value("link ", aa);
    print_value(" ", s.ads);
    print_value(" ", s.connected);
    print_value(" ", s.events);
    print_value(" ", s.tx);
    print_value(" ", s.rx);
    print_value(" ", s.duplicates);
    print_value(" ", s.closed);
    print_value(" ", s.errors);
    print_value(" ", s.tx_bits);
    print_value(" ", s.rx_bits);
    print_value(" ", s.chan_bits);
    print_value(" ", s.misses);
    print_value(" ", s.crc);
    print_value(" ", s.bad);
    print_value("\r\nalarm ", aa);
    print_value(" ", s.arms);
    print_value(" ", s.arms == 0U ? 0U : s.min_delay);
    print_value(" ", s.max_delay);
    print_value(" ", s.late);
    print_text("\r\n");
  }
}
