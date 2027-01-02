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
 * @file    test_event.c
 * @brief   Receive windows, supervision and parameters with an instant.
 */

#include <string.h>

#include "support.h"

/* Times of a packet, the clock wraps during or soon after the last two.*/
static const uint32_t clocks[] = {
  1000U, 0x7FFFFFF0U, 0xFFFFFF00U, 0xFFFFFFFFU
};

typedef struct {
  const char                *name;
  uint16_t                  interval;
  unsigned                  misses;
  uint32_t                  lead;
} lead_row_t;

/* The lead is 700 us and 600 ppm of the time since the last packet, but not
   more than half of the interval less 150 us.*/
static const lead_row_t lead_rows[] = {
  {"lead, 7.5 ms",                       6U,   0U,   704U},
  {"lead, 132.5 ms",                   106U,   0U,   779U},
  {"lead, 4 s",                       3200U,   0U,  3100U},
  {"lead, 100 ms, 30 packets lost",     80U,  30U,  2560U},
  {"lead, 4 s, 7 packets lost",       3200U,   7U, 19907U},
  {"lead, 7.5 ms, below the limit",      6U, 640U,  3585U},
  {"lead, 7.5 ms, at the limit",         6U, 650U,  3600U},
  {"lead, 7.5 ms, far above the limit",  6U, 999U,  3600U}
};

typedef struct {
  const char                *name;
  uint16_t                  interval;
  uint16_t                  drift_ppm;
  uint16_t                  update;
  uint16_t                  instant;
  unsigned                  misses;
} drift_row_t;

/* Events without a packet until the drift reaches half of the interval less
   150 us and less 16 us of jitter, that is 3584 us for 7.5 ms and 14834 us for
   30 ms. The case with 250 ppm reaches it exactly. The last rows have an update
   that waits, with its interval and its instant. A shorter interval is the
   limit in the event of the instant, but not before. The drift is 5420 us
   there, between the limits for 10 ms and 11.25 ms, 4834 us and 5459 us. An
   instant without an update has no effect.*/
static const drift_row_t drift_rows[] = {
  {"drift, 7.5 ms, 600 ppm",              6U, 600U,  0U,    0U,  796U},
  {"drift, 7.5 ms, 250 ppm",              6U, 250U,  0U,    0U, 1911U},
  {"drift, 30 ms",                       24U, 600U,  0U,  524U,  823U},
  {"drift before a shorter interval",    24U, 600U,  6U, 2000U,  823U},
  {"drift at a shorter interval",        24U, 600U,  6U,    1U,  300U},
  {"drift beyond the limit of 10 ms",    24U, 600U,  8U,    1U,  300U},
  {"drift below the limit of 11.25 ms",  24U, 600U,  9U,    1U,  823U},
  {"drift at a longer interval",          6U, 600U, 24U,  497U,  796U}
};

typedef struct {
  const char                *name;
  uint16_t                  timeout;
  uint32_t                  time;
} timeout_row_t;

/* The timeout as in a packet and in microseconds.*/
static const timeout_row_t timeout_rows[] = {
  {"timeout 100 ms",   10U,   100000U},
  {"timeout 1 s",     100U,  1000000U},
  {"timeout 32 s",   3200U, 32000000U}
};

typedef struct {
  const char                *name;
  uint32_t                  event;
  uint16_t                  instant;
  bool                      valid;
} instant_row_t;

/* Packets received in an event with an instant.*/
static const instant_row_t instant_rows[] = {
  {"instant in 6 events",               3U,     9U, true},
  {"instant in the next event",         3U,     4U, true},
  {"instant now",                       3U,     3U, true},
  {"instant now, before the wrap",  65535U, 65535U, true},
  {"instant in the past",               3U,     2U, false},
  {"instant 32766 events ahead",        3U, 32769U, true},
  {"instant 32767 events ahead",        3U, 32770U, false},
  {"instant 32768 events ahead",        3U, 32771U, false},
  {"instant after the wrap",        65533U,     3U, true},
  {"instant at the wrap",           65535U,     0U, true},
  {"instant at the second wrap",   131069U,     1U, true},
  {"instant before the wrap",           1U, 65534U, false}
};

/**
 * @brief   Begins a connection and receives a packet in its first event.
 * @details It uses channel selection algorithm #2.
 *
 * @param[out] conn     parameters of the connection
 * @param[out] link     state of the link
 * @param[in] interval  connection interval in units of 1.25 ms
 * @param[in] timeout   supervision timeout in units of 10 ms
 * @param[in] start     start of the packet, it is empty
 */
static void begin(ble_ll_connection_t *conn, ble_ll_link_t *link,
                  uint16_t interval, uint16_t timeout, uint32_t start) {
  timing_row_t row = {"", true, 2U, 0U, 0U, 0U, 0U};
  uint8_t frame[REQUEST_SIZE];

  row.interval = interval;
  row.timeout  = timeout;
  make_request(frame);
  frame[0] = 0xE5U;
  put_timing(&frame[21], &row);
  begin_connection(conn, link, frame, start - 5000U);
  link->slot[0].prepared = true;
  (void)bleLlNext(conn, link);
  CHECK(answer(conn, link, 0x01U, 0U, start) == 1);
}

/**
 * @brief   Compares a receive window with the expected one.
 *
 * @param[in] window    receive window
 * @param[in] anchor    anchor point of the event
 * @param[in] transmit_us transmit window of the central
 * @param[in] lead_us   time from the start of the window to the anchor point
 * @return              True if the window is the expected one.
 */
static bool window_is(const ble_ll_window_t *window, uint32_t anchor,
                      uint32_t transmit_us, uint32_t lead_us) {

  return (window->start == anchor - lead_us) &&
         (window->window_us == transmit_us + (2U * lead_us));
}

/**
 * @brief   Checks the receive windows of consecutive events.
 */
static void check_windows(void) {
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  ble_ll_window_t window;
  uint8_t frame[REQUEST_SIZE];
  uint32_t anchor;
  unsigned i, j, k;

  for (i = 0U; i < ELEMENTS(clocks); i++) {
    test_name("window of a new connection");
    make_request(frame);
    begin_connection(&conn, &link, frame, clocks[i]);
    anchor = clocks[i] + REQUEST_US + 8750U;
    window = bleLlNext(&conn, &link);
    CHECK(window_is(&window, anchor, 2500U, 705U));
    miss(&conn, &link);
    window = bleLlNext(&conn, &link);
    CHECK(window_is(&window, anchor + 30000U, 2500U, 723U));

    test_name("window after the first packet");
    link.slot[0].prepared = true;
    anchor = clocks[i] + 40000U;
    CHECK(answer(&conn, &link, 0x02U, 5U, anchor) == 1);
    CHECK(link.anchor == anchor + 30000U);
    /* A packet with 5 octets takes 120 us.*/
    CHECK(link.last_rx == anchor + 120U);
    window = bleLlNext(&conn, &link);
    CHECK(window_is(&window, anchor + 30000U, 0U, 717U));

    for (j = 0U; j < ELEMENTS(lead_rows); j++) {
      const lead_row_t *row = &lead_rows[j];
      uint32_t interval_us = row->interval * 1250U;

      test_name(row->name);
      begin(&conn, &link, row->interval, 3200U, clocks[i]);
      anchor = clocks[i] + interval_us;
      for (k = 0U; k < row->misses; k++) {
        (void)bleLlNext(&conn, &link);
        miss(&conn, &link);
        anchor += interval_us;
      }
      CHECK(link.anchor == anchor);
      window = bleLlNext(&conn, &link);
      CHECK(window_is(&window, anchor, 0U, row->lead));
    }
  }
}

/**
 * @brief   Checks when a connection is lost.
 */
static void check_supervision(void) {
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint8_t frame[REQUEST_SIZE];
  unsigned i, j, k;

  test_name("no packet in six events");
  make_request(frame);
  begin_connection(&conn, &link, frame, 0U);
  for (i = 0U; i < 6U; i++) {
    CHECK(!bleLlExpired(&conn, &link, 0x70000000U));
    miss(&conn, &link);
  }
  CHECK(bleLlExpired(&conn, &link, 0U));

  test_name("first packet in the sixth event");
  begin_connection(&conn, &link, frame, 0U);
  for (i = 0U; i < 5U; i++) {
    miss(&conn, &link);
  }
  link.slot[0].prepared = true;
  CHECK(answer(&conn, &link, 0x01U, 0U, 200000U) == 1);
  CHECK(!bleLlExpired(&conn, &link, 200000U));

  for (i = 0U; i < ELEMENTS(drift_rows); i++) {
    const drift_row_t *row = &drift_rows[i];

    test_name(row->name);
    for (j = 0U; j < ELEMENTS(clocks); j++) {
      begin(&conn, &link, row->interval, 3200U, clocks[j]);
      /* The event counter wraps after 299 of the events.*/
      link.events          = 65237U;
      link.drift_ppm       = row->drift_ppm;
      conn.new_time        = row->update != 0U;
      conn.update.interval = row->update;
      conn.time_instant    = row->instant;
      for (k = 0U; k < row->misses; k++) {
        CHECK(!bleLlExpired(&conn, &link, link.anchor));
        miss(&conn, &link);
      }
      CHECK(bleLlExpired(&conn, &link, link.anchor));
    }
  }

  for (i = 0U; i < ELEMENTS(timeout_rows); i++) {
    const timeout_row_t *row = &timeout_rows[i];

    test_name(row->name);
    for (j = 0U; j < ELEMENTS(clocks); j++) {
      uint32_t end = clocks[j] + EMPTY_US;

      begin(&conn, &link, 6U, row->timeout, clocks[j]);
      CHECK(!bleLlExpired(&conn, &link, end));
      CHECK(!bleLlExpired(&conn, &link, end + row->time - 1U));
      CHECK(bleLlExpired(&conn, &link, end + row->time));
      /* The check comes once in an interval, that is up to 4 s late.*/
      CHECK(bleLlExpired(&conn, &link, end + row->time + 4000000U));
      /* An event without a packet does not begin the time again.*/
      miss(&conn, &link);
      CHECK(bleLlExpired(&conn, &link, end + row->time));
    }
  }
}

/**
 * @brief   Checks a connection update that arrives in the event of its instant.
 * @details The packet with the update is the new anchor point.
 *
 * @param[in] event     event of the update and its instant
 * @param[in] start     start of the packet
 * @param[in] interval  new interval in units of 1.25 ms, the old one is 24
 */
static void check_time_now(uint32_t event, uint32_t start, uint16_t interval) {
  timing_row_t update = {"", true, 3U, 5U, 0U, 0U, 50U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  ble_ll_window_t window;
  uint8_t data[12] = {0U};
  uint32_t anchor, rx_end = start + EMPTY_US;

  begin(&conn, &link, 24U, 3200U, start);
  link.events = event + 1U;
  update.interval = interval;
  put_timing(&data[1], &update);
  data[10] = (uint8_t)(event & 0xFFU);
  data[11] = (uint8_t)((event >> 8) & 0xFFU);
  CHECK(bleLlControl(&conn, (uint16_t)event, data, sizeof data) == 0);

  anchor = start + (interval * 1250U);
  window = bleLlNext(&conn, &link);
  CHECK(window_is(&window, anchor, 0U, 700U + ((anchor - rx_end) / 1666U)));
  CHECK((conn.timing.interval == interval) && !conn.new_time);
  CHECK(window.channel == csa2_channel(map_rows[0].map, 0x5A3C964BU,
                                       (event + 1U) % 65536U));
  CHECK(!bleLlExpired(&conn, &link, rx_end + 499999U));
  CHECK(bleLlExpired(&conn, &link, rx_end + 500000U));

  miss(&conn, &link);
  anchor += interval * 1250U;
  window = bleLlNext(&conn, &link);
  CHECK(window_is(&window, anchor, 0U, 700U + ((anchor - rx_end) / 1666U)));
}

/**
 * @brief   Checks a connection update until after its instant.
 *
 * @param[in] row       event of the update and its instant
 * @param[in] start     start of the last packet before the instant
 */
static void check_time_instant(const instant_row_t *row, uint32_t start) {
  static const timing_row_t update = {"", true, 3U, 5U, 40U, 0U, 50U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  ble_ll_window_t window;
  uint8_t data[12] = {0U};
  uint32_t anchor, lead, rx_end = start + EMPTY_US;
  uint16_t instant = row->instant, event = (uint16_t)row->event;

  begin(&conn, &link, 24U, 3200U, start);
  link.events = row->event + 1U;
  put_timing(&data[1], &update);
  data[10] = (uint8_t)(instant & 0xFFU);
  data[11] = (uint8_t)(instant >> 8);
  CHECK(bleLlControl(&conn, event, data, sizeof data) ==
        (row->valid ? 0 : -1));
  CHECK(conn.new_time == row->valid);
  if (!row->valid) {
    return;
  }

  anchor = link.anchor;
  if ((uint16_t)(instant - event) > 100U) {
    /* A connection has not so many events, go to the end.*/
    link.events += (uint16_t)(instant - event) - 3U;
  }
  while ((uint16_t)link.events != instant) {
    window = bleLlNext(&conn, &link);
    lead   = 700U + ((anchor - rx_end) / 1666U);
    CHECK(window_is(&window, anchor, 0U, lead));
    CHECK((conn.timing.interval == 24U) && conn.new_time);
    /* The old timeout, 32 s, is valid until the instant.*/
    CHECK(!bleLlExpired(&conn, &link, rx_end + 31999999U));
    CHECK(bleLlExpired(&conn, &link, rx_end + 32000000U));
    miss(&conn, &link);
    anchor += 30000U;
  }

  /* The transmit window begins 5 units after the old anchor point and has 3
     units.*/
  window = bleLlNext(&conn, &link);
  lead   = 700U + ((anchor + 6250U - rx_end) / 1666U);
  CHECK(window_is(&window, anchor + 6250U, 3750U, lead));
  CHECK((conn.timing.interval == 40U) && !conn.new_time);
  CHECK(window.channel == csa2_channel(map_rows[0].map, 0x5A3C964BU, instant));

  /* The new timeout, 500 ms, begins with the transmit window.*/
  CHECK(!bleLlExpired(&conn, &link, anchor - 700U));
  CHECK(!bleLlExpired(&conn, &link, anchor + 6250U + 499999U));
  CHECK(bleLlExpired(&conn, &link, anchor + 6250U + 500000U));

  /* Without a packet the window comes again, then with the new interval.*/
  miss(&conn, &link);
  anchor += 6250U + 50000U;
  window = bleLlNext(&conn, &link);
  lead   = 700U + ((anchor - rx_end) / 1666U);
  CHECK(window_is(&window, anchor, 3750U, lead));

  /* A packet late in the window moves the anchor point, also a repeated one.*/
  link.slot[0].prepared = true;
  CHECK(answer(&conn, &link, 0x01U, 0U, anchor + 3700U) == 0);
  window = bleLlNext(&conn, &link);
  CHECK(window_is(&window, anchor + 3700U + 50000U, 0U, 729U));
}

/**
 * @brief   Checks that the limit of the lead follows the interval in use.
 */
static void check_shorter_interval(void) {
  static const timing_row_t update = {"", true, 1U, 0U, 6U, 0U, 3200U};
  static const timing_row_t long_offset = {
    "", true, 1U, 300U, 400U, 0U, 3200U
  };
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  ble_ll_window_t window;
  uint8_t data[12] = {0U};
  unsigned i;

  test_name("limit of the lead after an update");
  begin(&conn, &link, 3200U, 3200U, 0U);
  put_timing(&data[1], &update);
  data[10] = 3U;
  CHECK(bleLlControl(&conn, 0U, data, sizeof data) == 0);
  for (i = 0U; i < 2U; i++) {
    window = bleLlNext(&conn, &link);
    miss(&conn, &link);
  }
  /* The limit of the old interval is valid until the instant.*/
  CHECK(window_is(&window, 8000000U, 0U, 5501U));
  /* In the event of the instant the drift is beyond the new limit.*/
  CHECK(bleLlExpired(&conn, &link, link.anchor));
  /* With the transmit window it reaches into the next one. Every second window
     is cut, its length is the interval less 300 us.*/
  window = bleLlNext(&conn, &link);
  CHECK((window.start == 12000000U - 3600U) && (window.window_us == 7200U));
  miss(&conn, &link);
  /* It still is before the first packet.*/
  CHECK(bleLlExpired(&conn, &link, link.anchor));
  window = bleLlNext(&conn, &link);
  CHECK(window_is(&window, 12007500U, 1250U, 3600U));
  miss(&conn, &link);
  window = bleLlNext(&conn, &link);
  CHECK((window.start == 12015000U - 3600U) && (window.window_us == 7200U));

  test_name("long offset");
  begin(&conn, &link, 24U, 3200U, 0U);
  put_timing(&data[1], &long_offset);
  data[10] = 1U;
  CHECK(bleLlControl(&conn, 0U, data, sizeof data) == 0);
  window = bleLlNext(&conn, &link);
  CHECK(link.anchor == 30000U + (300U * 1250U));
  put_timing(&data[1], &update);

  test_name("long transmit window without a gap");
  begin(&conn, &link, 6U, 3200U, 0U);
  data[1]  = 5U;
  data[10] = 1U;
  CHECK(bleLlControl(&conn, 0U, data, sizeof data) == 0);
  window = bleLlNext(&conn, &link);
  CHECK((window.start == 7500U - 704U) && (window.window_us == 7200U));
  miss(&conn, &link);
  window = bleLlNext(&conn, &link);
  CHECK(window_is(&window, 15000U, 6250U, 708U));
}

/**
 * @brief   Checks a channel map update until after its instant.
 *
 * @param[in] row       event of the update and its instant
 * @param[in] csa2      true for channel selection algorithm #2
 */
static void check_map_instant(const instant_row_t *row, bool csa2) {
  static const uint8_t old_map[] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0x1FU};
  static const uint8_t new_map[] = {0x81U, 0x00U, 0x10U, 0x00U, 0xF0U};
  ble_ll_connection_t conn;
  ble_ll_link_t link;
  uint8_t data[8] = {1U}, frame[REQUEST_SIZE];
  uint16_t instant = row->instant, event = (uint16_t)row->event;
  uint32_t first = row->event + 1U;
  bool changed = instant == event;
  unsigned i;

  make_request(frame);
  frame[0] = csa2 ? 0xE5U : 0xC5U;
  begin_connection(&conn, &link, frame, 0U);
  link.events = first;
  memcpy(&data[1], new_map, sizeof new_map);
  data[6] = (uint8_t)(instant & 0xFFU);
  data[7] = (uint8_t)(instant >> 8);
  CHECK(bleLlControl(&conn, event, data, sizeof data) ==
        (row->valid ? 0 : -1));
  CHECK(conn.new_map == (row->valid && !changed));
  CHECK(conn.queued == 0U);
  if (!row->valid) {
    return;
  }

  /* All the events until the instant and some more.*/
  for (i = 0U; !changed || (i < 8U) || (i % 8U != 0U); i++) {
    unsigned channel = bleLlNext(&conn, &link).channel;
    const uint8_t *map;

    if ((uint16_t)link.events == instant) {
      changed = true;
    }
    map = changed ? new_map : old_map;
    if (csa2) {
      CHECK(channel == csa2_channel(map, 0x5A3C964BU,
                                    (first + i) % 65536U));
    }
    else {
      CHECK(channel == csa1_channel(map, 7U, i));
    }
    CHECK(conn.new_map == !changed);
    CHECK(link.supervision == REQUEST_US);
    miss(&conn, &link);
  }
}

/**
 * @brief   Time of the events and parameters with an instant.
 */
void test_event(void) {
  unsigned i, j;

  check_windows();
  check_supervision();
  check_shorter_interval();
  for (i = 0U; i < ELEMENTS(instant_rows); i++) {
    test_name(instant_rows[i].name);
    for (j = 0U; j < ELEMENTS(clocks); j++) {
      if (instant_rows[i].event == instant_rows[i].instant) {
        check_time_now(instant_rows[i].event, clocks[j], 40U);
        check_time_now(instant_rows[i].event, clocks[j], 6U);
      }
      else {
        check_time_instant(&instant_rows[i], clocks[j]);
      }
    }
    check_map_instant(&instant_rows[i], false);
    check_map_instant(&instant_rows[i], true);
  }
}
