/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Controlled two-board LE 1M peripheral. Match every CONNECT_IND octet
 * against the trial agreed over UART. No arbitrary peer or host traffic.
 */
#include "advertiser.h"
#include "ble_ll_access.h"

/* The first window is centered on the transmit window of the central. The
   anchor is exact after its first packet.*/
#define FIRST_EARLY_US  1750U
#define FIRST_WINDOW_US 3500U
#define NEXT_EARLY_US   900U
#define NEXT_WINDOW_US  1800U
#define INTERVAL_US     20000U

typedef struct {
  uint32_t ads, connected, events, tx, rx, duplicates, closed, errors;
  uint32_t tx_bits, rx_bits, chan_bits, misses, crc, bad;
  /* Start of a packet after the opening of its window, in microseconds.*/
  uint32_t heard, min_offset, max_offset, late;
} link_stats_t;

static uint32_t discover(uint32_t aa, uint32_t crc, unsigned channel,
                         unsigned offset, unsigned second, unsigned ms,
                         link_stats_t *s) {
  static const uint8_t adv[] = {0x40, 19, DEMO_ADVA, DEMO_DATA};
  uint8_t request[36] = {
    0xC5, 34, 0xE1, 0x0D, 0x2C, 0x59, 0x72, 0xD6, DEMO_ADVA,
    [21] = 2, [24] = 16, [28] = 100
  };
  uint32_t start = now_us();
  unsigned ch;

  memcpy(request + 14, &aa, 4);
  memcpy(request + 18, &crc, 3);
  request[22] = offset;
  for (ch = second - 1U; ch <= second; ++ch) {
    request[30U + ch / 8U] |= 1U << (ch % 8U);
  }
  request[35] = 5U + 2U * (aa % 6U);
  do {
    bleRadioPrepareSend(&event, (uint8_t)channel, adv, bleRadioAnswerNone);
    exchange();
    s->ads++;
    if ((event.outcome == BLE_EVENT_RECEIVED) &&
        (memcmp(bleRadioRxFrame(&event), request, sizeof request) == 0)) {
      s->connected = 1U;
      return bleRadioRxEnd(&event);
    }
    chThdSleepMilliseconds(100U + aa % 11U);
  } while ((uint32_t)(now_us() - start) < ms * 1000U);
  return 0U;
}

/* An empty packet or LL_TERMINATE_IND with the reason of the fixture.*/
static bool expected_packet(const uint8_t *p) {

  if ((p[0] & 0xF3U) == 1U) {
    return p[1] == 0U;
  }
  return ((p[0] & 0xF3U) == 3U) && (p[1] == 2U) && (p[2] == 2U) &&
         (p[3] == 0x13U);
}

static void events(uint32_t aa, uint32_t crc, unsigned second, uint32_t anchor,
                   bool retry, link_stats_t *s) {
  static const uint8_t empty[] = {1, 0};
  /* Index by NESN and SN. Return the peer's NESN as our SN and
     acknowledge its SN even when the peer repeated a packet. */
  static const ble_event_select_t select = {
    .mask = 0xF0, .maximum = 2, .headers = {5, 13, 1, 9}
  };
  const uint8_t *rx = bleRadioRxFrame(&event);
  unsigned i, raw = 0U, expected = 0U, channel;

  for (i = 0U; i < 6U; ++i) {
    uint32_t offset;
    uint8_t header;
    bool drop = retry && (i == 1U);

    /* CSA #1 restricted to the two adjacent channels in the request. */
    raw = (raw + 5U + 2U * (aa % 6U)) % 37U;
    channel = ((raw == second - 1U) || (raw == second)) ?
              raw : second - 1U + raw % 2U;
    s->chan_bits |= (channel & 1U) << i;
    bleRadioPrepareListen(&event, (uint8_t)channel,
                          i == 0U ? FIRST_WINDOW_US : NEXT_WINDOW_US,
                          drop ? bleRadioAnswerNone : bleRadioAnswerData);
    event.operation.start = anchor - (i == 0U ? FIRST_EARLY_US : NEXT_EARLY_US);
    event.operation.access_address = aa;
    event.operation.crc_init = crc;
    event.select = select;
    memcpy(event.tx[0], empty, sizeof empty);
    memcpy(event.tx[1], empty, sizeof empty);
    exchange();
    s->events++;
    anchor += INTERVAL_US;
    if (event.outcome == BLE_EVENT_LATE) {
      s->late++;
      s->misses++;
      continue;
    }
    if (event.outcome == BLE_EVENT_MISSED) {
      s->misses++;
      continue;
    }
    offset = event.start - event.operation.start;
    /* The receiver can open before the window.*/
    if ((int32_t)offset < 0) {
      offset = 0U;
    }
    s->heard++;
    if (offset < s->min_offset) {
      s->min_offset = offset;
    }
    if (offset > s->max_offset) {
      s->max_offset = offset;
    }
    if (event.outcome == BLE_EVENT_BAD_CRC) {
      s->crc++;
      continue;
    }
    header = rx[0];
    if ((event.outcome != (drop ? BLE_EVENT_RECEIVED : BLE_EVENT_REPLIED)) ||
        !expected_packet(rx) || (drop && ((header & 3U) != 1U))) {
      s->bad++;
      continue;
    }
    s->rx++;
    s->rx_bits |= (uint32_t)header << (4U * i);
    if (i == 0U) {
      anchor = event.start + INTERVAL_US;
    }
    if (((header >> 3) & 1U) != expected) {
      s->duplicates++;
    }
    else {
      expected ^= 1U;
    }
    if (!drop) {
      s->tx++;
      s->tx_bits |= (uint32_t)select.headers[(header >> 2) & 3U] << (4U * i);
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
    link_stats_t s = {.min_offset = UINT32_MAX};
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
      events(aa, crc, second, end + (2U + b[3]) * 1250U, b[1] == 'l', &s);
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
    print_value("\r\noffset ", aa);
    print_value(" ", s.heard);
    print_value(" ", s.heard == 0U ? 0U : s.min_offset);
    print_value(" ", s.max_offset);
    print_value(" ", s.late);
    print_text("\r\n");
  }
}
