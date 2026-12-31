/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * CH572D and experimental CH570D. UART1 PA3 TX, PA2 RX.
 * WeAct CH592F. UART0 PB7 TX, PB4 RX, 115200 8N1. No USB required.
 */
#include "ble_radio_xhal.h"
#include <string.h>

#if defined(CH570D) && (!defined(DEMO_CH572) || defined(DEMO_CH572_HW_AES))
#error "CH570D requires the CH57x radio path and software AES"
#endif

#if defined(DEMO_CH572)
#define RADIO_UART SIOD1
#else
#define RADIO_UART SIOD0
#endif

#ifndef RADIO_BENCH
#define RADIO_BENCH 0
#endif

#if defined(RADIO_NUS)
#if defined(NUS_GENERAL)
#if defined(BLE_KEYBOARD)
#include "hid_app.h"
#else
#include "uart_app.h"
#endif
#if defined(NUS_SECURE)
#include "ble_secure.h"
#endif
#else
#include "nus_link.h"
#endif
#if NUS_SOAK
#include "nus_pattern.h"
#endif
#if defined(NUS_SECURE) && defined(DEMO_CH572)
/* One HID diagnostic line group fits without blocking the event owner.*/
static uint8_t rxq[SC_QUEUE_SIZE], txq[256];
#elif defined(NUS_SECURE)
static uint8_t rxq[SC_QUEUE_SIZE], txq[512];
#else
static uint8_t rxq[512], txq[512];
#endif

/* Interrupts do not nest on this port, a long UART handler makes the replies
   of the radio late. The one of hal_buffered_sio_c moves single octets until
   the FIFOs are empty and full. On a CH570D that took up to 978us in one piece,
   a link under load at 7.5ms lost 7 to 24% of its events and the UART lost
   octets. This one moves a block in each direction, 80 to 153us. It is still
   more than the radio driver allows for. With a check for late replies in the
   driver as well the same link lost 1.7 to 4.4% of its events.*/
#define SERIAL_BURST 8U
static input_queue_t rx_queue;
static output_queue_t tx_queue;
/* Octets out of the queue that the FIFO has not taken yet.*/
static uint8_t tx_data[SERIAL_BURST];
static size_t tx_next, tx_left;

static void serial_callback(void *ip) {
  hal_sio_driver_c *siop = ip;
  uint8_t data[SERIAL_BURST];
  size_t n;

  chSysLockFromISR();
  /* Always read, the receive interrupt stays off until then. What does not
     fit into the queue is lost.*/
  n = sioAsyncReadX(siop, data, sizeof data);
  if (n != 0U) {
    (void)qWriteI(&rx_queue.q_queue, data, n);
    chThdDequeueNextI(&rx_queue.q_waiting, MSG_OK);
  }
  if ((sioGetEnableFlagsX(siop) & SIO_EV_TX_NOTFULL) != 0U) {
    if (tx_left == 0U) {
      tx_next = 0U;
      tx_left = qReadI(&tx_queue.q_queue, tx_data, sizeof tx_data);
    }
    if (tx_left == 0U) {
      sioClearEnableFlagsX(siop, SIO_EV_TX_NOTFULL);
    }
    else {
      n = sioAsyncWriteX(siop, tx_data + tx_next, tx_left);
      tx_next += n;
      tx_left -= n;
      chThdDequeueNextI(&tx_queue.q_waiting, MSG_OK);
    }
  }
  chSysUnlockFromISR();
}

/* The caller holds the system lock, the handler fills the FIFO.*/
static void serial_notify(io_queue_t *qp) {

  (void)qp;
  sioSetEnableFlagsX(&RADIO_UART, SIO_EV_TX_NOTFULL);
}

static msg_t serial_start(void) {
  msg_t msg;

  iqObjectInit(&rx_queue, rxq, sizeof rxq, NULL, NULL);
  oqObjectInit(&tx_queue, txq, sizeof txq, serial_notify, NULL);
  msg = drvStart(&RADIO_UART, NULL);
  if (msg == HAL_RET_SUCCESS) {
    drvSetCallbackX(&RADIO_UART, serial_callback);
    sioWriteEnableFlags(&RADIO_UART, SIO_EV_RX_NOTEMPTY);
  }
  return msg;
}

static inline size_t serial_read(uint8_t *data, size_t n,
                                 sysinterval_t timeout) {

  return iqReadTimeout(&rx_queue, data, n, timeout);
}

static inline size_t serial_write(const uint8_t *data, size_t n,
                                  sysinterval_t timeout) {

  return oqWriteTimeout(&tx_queue, data, n, timeout);
}
#else
static inline msg_t serial_start(void) {

  return drvStart(&RADIO_UART, NULL);
}

static inline size_t serial_write(const uint8_t *data, size_t n,
                                  sysinterval_t timeout) {

  return chnWriteTimeout(&RADIO_UART.chn, data, n, timeout);
}
#endif

/* The bench needs no range. NUS_0DBM is a paired bench experiment only.*/
static const hal_ble_radio_config_t radio_config = {
#if defined(NUS_0DBM) && NUS_SOAK
  .tx_power = 0
#else
  .tx_power = -10
#endif
};

static void print_text(const char *s) {
#if defined(RADIO_NUS) && !NUS_SOAK && !defined(NUS_SECURE)
  /* Live UART is binary transparent, including during startup. */

  (void)s;
#else
  size_t remaining = strlen(s);

  /* Each call takes only the bytes that fit. */
  while (remaining != 0U) {
    size_t sent = serial_write((const uint8_t *)s, remaining, TIME_MS2I(50));

    if (sent == 0U) {
      return;
    }
    s += sent;
    remaining -= sent;
  }
#endif
}

#if !defined(RADIO_NUS) || NUS_SOAK || defined(NUS_SECURE)
static void print_value(const char *name, uint32_t value) {
  char buf[11];
  char *s = &buf[10];

  *s = '\0';
  do {
    *--s = (char)('0' + value % 10U);
    value /= 10U;
  } while (value != 0U);
  print_text(name);
  print_text(s);
}

#endif

#if defined(NUS_SECURE)
void scPrint(const char *s) {

  print_text(s);
}

void scValue(const char *name, uint32_t value) {

  print_value(name, value);
}

size_t scRead(uint8_t *data, size_t count, bool wait) {

  return serial_read(data, count, wait ? TIME_MS2I(1000U) : TIME_IMMEDIATE);
}
#endif

static void fail(const char *s) {

  print_text(s);
#if defined(RADIO_NUS)
  /* Allow buffered fault diagnostics to leave the UART before halt.*/
  chThdSleepMilliseconds(50U);
#else
  (void)sioSynchronizeTXEnd(&RADIO_UART, TIME_MS2I(50));
#endif
  chSysHalt(s);
}

#if defined(NUS_GENERAL)
/* The owner closes the active link and leaves no operation in progress
   before returning. Never restart a configuration error. Limit retries on
   a broken board.
   A minute without a fault shows that the last restart worked, isolated
   faults must not add up over the whole uptime.*/
static void serve(ble_controller_t *controller,
                  const ble_peripheral_config_t *cfg, void *app) {
  unsigned attempt;

  for (attempt = 0U; attempt < 4U; attempt++) {
    systime_t started = chVTGetSystemTimeX();
    msg_t msg = blePeripheralRun(&BLERADIOD1, controller, cfg, app);

    if (chVTTimeElapsedSinceX(started) >= TIME_S2I(60U)) {
      attempt = 0U;
    }
    drvStop(&BLERADIOD1);
    if ((msg != HAL_RET_HW_FAILURE) || (attempt == 3U)) {
      break;
    }
#if defined(NUS_SECURE)
    print_value("RF restart ", attempt + 1U);
    print_text("\r\n");
#endif
    chThdSleepMilliseconds(20U);
    if (drvStart(&BLERADIOD1, &radio_config) != HAL_RET_SUCCESS) {
      break;
    }
  }
  fail("FAIL BLE radio\r\n");
}
#endif

#if !defined(NUS_GENERAL)
static ble_radio_event_t event;

static inline uint32_t now_us(void) {

  return bleradioGetTimeX(&BLERADIOD1);
}

static void exchange(void) {

  if (bleRadioExchange(&BLERADIOD1, &event) != MSG_OK) {
    drvStop(&BLERADIOD1);
    fail("FAIL radio\r\n");
  }
}
#endif

#if defined(RADIO_TRIAL) || defined(RADIO_LINK)
/* The binary UART fixture sends exactly 14 bytes with a trailing XOR. */
static void command(uint8_t *b) {
  size_t pos = 0U;

  for (;;) {
    uint8_t sum = 0U;
    unsigned i;

    if (chnReadTimeout(&RADIO_UART.chn, b + pos, 1U, TIME_MS2I(50)) != 1U) {
      pos = 0U;
      continue;
    }
    if ((pos == 0U) && (b[0] != 0xA5U)) {
      continue;
    }
    if (++pos < 14U) {
      continue;
    }
    for (i = 0U; i < 14U; ++i) {
      sum ^= b[i];
    }
    if ((sum == 0U) && (b[2] >= 37U) && (b[2] <= 39U)) {
      return;
    }
    pos = 0U;
  }
}

static void ready(const uint8_t *b, uint32_t tag) {

  print_value("ready ", tag);
  print_value(" ", b[1]);
  print_value(" ", b[2]);
  print_value(" ", b[3]);
  print_value(" ", b[4]);
  print_value(" ", b[5] + 256U * b[6]);
  print_value(" ", b[11] + 256U * b[12]);
  print_text("\r\n");
}
#endif

#if defined(RADIO_TRIAL)
#include "advertiser.h"

static void run(void) {
  static const ble_event_outcome_t fields[] = {
    BLE_EVENT_REPLIED, BLE_EVENT_MISSED, BLE_EVENT_RECEIVED,
    BLE_EVENT_BAD_CRC, BLE_EVENT_LATE
  };
  uint32_t seed = 1U;

  print_text("CH592F trial\r\n");
  while (true) {
    uint32_t tag, start, n = 0U, counts[BLE_EVENT_LATE + 1U] = {0};
    uint8_t b[14];
    unsigned i;

    command(b);
    memcpy(&tag, b + 7, sizeof tag);
    if ((b[1] != 'A') || (b[3] != 1U) || (b[4] != 0U) ||
        (b[5] + 256U * b[6] != 1900U) || (b[11] != 0U) || (b[12] != 0U)) {
      print_text("invalid\r\n");
      continue;
    }
    ready(b, tag);
    start = now_us();
    do {
      uint32_t elapsed, delay;

      scannable(&event, b[2], true);
      exchange();
      counts[event.outcome]++;
      n++;
      seed = 1664525U * seed + 1013904223U;
      elapsed = (now_us() - start) / 1000U;
      delay = 100U + seed % 11U;
      if (elapsed >= 1900U) {
        break;
      }
      chThdSleepMilliseconds(delay < 1900U - elapsed ? delay : 1900U - elapsed);
    } while ((uint32_t)(now_us() - start) < 1900000U);
    print_value("trial ", tag);
    print_value(" ", n);
    for (i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
      print_value(" ", counts[fields[i]]);
    }
    print_text("\r\n");
  }
}
#elif defined(BLE_KEYBOARD)
#if defined(DEMO_CH572)
#define KEY_LINE LINE_BUTTON
#else
#define KEY_LINE PAL_LINE(GPIOB, 22U)
#endif
static bool button_pressed(void) {

  return palReadLine(KEY_LINE) == PAL_LOW;
}

static void run(void) {
  static hid_app_t app;
  ble_peripheral_config_t cfg;

  palSetLineMode(KEY_LINE, PAL_MODE_INPUT_PULLUP);
  scInit();
  app.pressed = button_pressed;
  if (!hidAppConfig(&cfg)) {
    scFatal("HID profile");
  }
  serve(&app.controller, &cfg, &app);
}
#elif defined(NUS_GENERAL)
/* UART callbacks run on the owner thread, outside the radio ISR. */
#if defined(SC_SOAK)
static uint8_t record[NUS_CAPACITY];
static size_t have;
#endif

static size_t uart_read(void *io, uint8_t out[NUS_CAPACITY]) {

  (void)io;
#if defined(SC_SOAK)
  have += serial_read(record + have, sizeof record - have, TIME_IMMEDIATE);
  if (have < sizeof record) {
    return 0U;
  }
  memcpy(out, record, sizeof record);
  have = 0U;
  return sizeof record;
#else
  return serial_read(out, NUS_CAPACITY, TIME_IMMEDIATE);
#endif
}

static bool uart_write(void *io, const uint8_t *data, size_t n) {

  (void)io;
  return serial_write(data, n, TIME_IMMEDIATE) == n;
}

static void uart_reset(void *io) {
#if !defined(NUS_SECURE)
  uint8_t scratch[NUS_CAPACITY];
  size_t drained = 0U;
#endif

  (void)io;
#if defined(SC_SOAK)
  have = 0U;
  memset(record, 0, sizeof record);
#elif !defined(NUS_SECURE)
  while (drained < sizeof rxq && uart_read(NULL, scratch)) {
    drained += sizeof scratch;
  }
#endif
}

static void run(void) {
  static uart_app_t app;
  ble_peripheral_config_t cfg;

#if defined(NUS_SECURE)
  scInit();
#endif
  app.read = uart_read;
  app.write = uart_write;
  app.reset = uart_reset;
  uartAppConfig(&cfg);
  serve(&app.controller, &cfg, &app);
}
#elif defined(RADIO_NUS)
/* One owner. The SIO queues are serviced asynchronously, including while
   this thread sleeps on a scheduled RX or is disconnected. */
static void run(void) {
  static nus_link_t link;
  uint32_t seed = now_us();

  print_text("NUS peripheral\r\n");
  while (true) {
#if NUS_SOAK
    uint32_t received = 0U, prepared = 0U, sent = 0U;
#endif

    nusAdvertise(&event);
    exchange();
    if (!nusConnect(&link, &event)) {
      seed = 1664525U * seed + 1013904223U;
      chThdSleepMilliseconds(100U + (seed >> 16) % 11U);
      continue;
    }
    print_text("link 6\r\n");
    while (!nusExpired(&link, now_us())) {
      uint8_t out[NUS_CAPACITY], in[NUS_CAPACITY];
      size_t count = 0U;
      int n;
#if NUS_SOAK
      unsigned previous = link.ll.current;
#endif

      if (nusCanSend(&link)) {
#if NUS_SOAK
        if (prepared < received) {
          nus_pattern(out, prepared++, 0U);
          count = NUS_BYTES;
        }
#else
        count = serial_read(out, sizeof out, TIME_IMMEDIATE);
#endif
      }
      nusNext(&link, &event, out, count);
      exchange();
      n = nusComplete(&link, &event, in);
      if (n < 0) {
        print_text("bad ATT\r\n");
        break;
      }
#if NUS_SOAK
      if (n > 0) {
        if ((received >= NUS_COUNT) || !nus_match(in, n, received, 1U)) {
          fail("bad sequence\r\n");
        }
        received++;
      }
      if ((event.outcome == BLE_EVENT_REPLIED) &&
          (previous != link.ll.current)) {
        const uint8_t *frame = link.ll.slot[link.ll.current].frame;

        if ((frame[1] != 0U) && (frame[6] == 0x1BU)) {
          if (!nus_match(frame + 9, frame[1] - 7U, sent, 0U)) {
            fail("bad TX sequence\r\n");
          }
          if (++sent % 1000U == 0U) {
            print_value("server ", received);
            print_value(" ", sent);
            print_value(" 0 ", link.ll.events);
            print_value(" ", link.ll.replies);
            print_value(" ", link.ll.duplicates);
            print_value(" ", link.ll.misses);
            print_value(" ", link.ll.crc_errors);
            print_value(" ", link.ll.late);
            print_text("\r\n");
          }
        }
      }
#else
      if ((n > 0) &&
          (serial_write(in, (size_t)n, TIME_IMMEDIATE) != (size_t)n)) {
        fail("UART queue overflow");
      }
#endif
    }
    print_text("down link\r\n");
  }
}
#elif defined(RADIO_LINK)
#include "link.h"
#elif RADIO_ECHO
/* Only echo complete, verified FUN1 pings. Avoid the bitwise
   complement of the BLE advertising access address. */
static void run(void) {
  uint8_t frame[12];
  uint32_t count = 0U, crc = 0U, idle = 0U;

  print_text("CH592F BASIC echo ch=39 1M FUN1\r\n");
  while (true) {
    const uint8_t *rx = bleRadioRxFrame(&event);
    uint32_t seq;

    bleRadioPrepareListen(&event, 39U, 15000U, bleRadioAnswerNone);
    event.operation.access_address = 0xA5BE895AU;
    event.operation.start = now_us() + BLE_RADIO_START_LEAD_TIME;
    exchange();
    if (event.outcome != BLE_EVENT_RECEIVED) {
      if (event.outcome == BLE_EVENT_BAD_CRC) {
        crc++;
      }
      if ((++idle % 128U) == 0U) {
        print_value("listen echo=", count);
        print_value(" crc=", crc);
        print_text("\r\n");
      }
      continue;
    }
    if ((rx[1] != 10U) || (rx[0] != 0x55U) ||
        (memcmp(rx + 2, "FUN1", 4U) != 0)) {
      continue;
    }
    memcpy(&seq, rx + 6, sizeof seq);
    if ((rx[10] != (uint8_t)(seq + 8U)) || (rx[11] != (uint8_t)(seq + 9U))) {
      continue;
    }
    memcpy(frame, rx, sizeof frame);
    frame[0] = 0xAAU;
    chThdSleepMilliseconds(2);
    bleRadioPrepareSend(&event, 39U, frame, NULL);
    event.operation.access_address = 0xA5BE895AU;
    exchange();
    if (event.outcome != BLE_EVENT_SENT) {
      fail("FAIL echo TX\r\n");
    }
    count++;
    print_value("echo seq=", seq);
    print_text("\r\n");
  }
}
#else
#include "advertiser.h"

static void run(void) {
  static uint32_t counts[3][BLE_EVENT_LATE + 1U], peak[3];
  uint32_t seed = HAL_LLD_GET_CNT_VALUE(), rounds = 0U;
  unsigned i;

  if (RADIO_BENCH) {
    print_text("CH572 peer filter enabled\r\n");
  }
  print_text("CH592F ADV_SCAN_IND 37/38/39 fun-592c0d73\r\n");
  while (true) {
    for (i = 0U; i < 3U; i++) {
      scannable(&event, 37U + i, RADIO_BENCH);
      exchange();
      counts[i][event.outcome]++;
      if (event.outcome == BLE_EVENT_REPLIED) {
        uint32_t delay = event.decided - bleRadioRxEnd(&event);

        if (delay > peak[i]) {
          peak[i] = delay;
        }
      }
    }
    if ((++rounds % 20U) == 0U) {
      for (i = 0U; i < 3U; i++) {
        const uint32_t *c = counts[i];

        print_value("ch=", 37U + i);
        print_value(" n=", rounds);
        print_value(" quiet=", c[BLE_EVENT_MISSED]);
        print_value(" rsp=", c[BLE_EVENT_REPLIED]);
        print_value(" filter=", c[BLE_EVENT_RECEIVED]);
        print_value(" crc=", c[BLE_EVENT_BAD_CRC]);
        print_value(" late=", c[BLE_EVENT_LATE]);
        print_value(" decision_us=", peak[i]);
        print_text("\r\n");
      }
    }
    seed = 1664525U * seed + 1013904223U;
    chThdSleepMilliseconds(100U + seed % 11U);
  }
}
#endif

int main(void) {

  halInit();
  chSysInit();
  if (serial_start() != HAL_RET_SUCCESS) {
    chSysHalt("UART");
  }
#if defined(RADIO_NUS) && !defined(BLE_KEYBOARD)
  if (!nusProfileInit()) {
    chSysHalt("GATT profile");
  }
#endif
  drvLock(&BLERADIOD1);
#if defined(DEMO_CH572)
  /* Select the clock before the AES self-test, preserving other gates.*/
  chSysDisable();
  CH5_SAFE_ACCESS = 0x57U;
  CH5_SAFE_ACCESS = 0xA8U;
  asm volatile ("nop\nnop" ::: "memory");
/* SLP_CLK_OFF1[1] is active high for clock disable. The banner
   reports availability to the application, so gate=on means a
   clear bit. Readback and the later block self-test check different
   things. A successful write alone says nothing about AES output. */
#if defined(DEMO_CH572_HW_AES)
  CH5_SLP_CLK_OFF1 &= ~CH5_CLK_OFF_AESCCM;
#else
  CH5_SLP_CLK_OFF1 |= CH5_CLK_OFF_AESCCM;
#endif
  CH5_SAFE_ACCESS = 0U;
  chSysEnable();
#if defined(DEMO_CH572_HW_AES)
  if ((CH5_SLP_CLK_OFF1 & CH5_CLK_OFF_AESCCM) != 0U) {
    scFatal("AES clock");
  }
  print_text("CH572D RT/XHAL RADIO 60 MHz hardware AES gate=on\r\n");
#elif defined(CH570D)
  /* The CH570D sample reads zero even after a protected disable write.
     Only the software provider is linked. Report what was observed. */
  if ((CH5_SLP_CLK_OFF1 & CH5_CLK_OFF_AESCCM) == 0U) {
    print_text("CH570D RT/XHAL RADIO 60 MHz software AES gate=unconfirmed\r\n");
  }
  else {
    print_text("CH570D RT/XHAL RADIO 60 MHz software AES gate=off\r\n");
  }
#else
  if ((CH5_SLP_CLK_OFF1 & CH5_CLK_OFF_AESCCM) == 0U) {
    scFatal("AES clock");
  }
  print_text("CH572D RT/XHAL RADIO 60 MHz software AES gate=off\r\n");
#endif
#else
  /* The CH572 port checks the ID before it switches the clock.*/
  if (CH5_CHIP_ID != 0x92U) {
    fail("FAIL chip ID\r\n");
  }
  print_text("CH592F RT/XHAL RADIO 60 MHz\r\n");
#endif
  if (drvStart(&BLERADIOD1, &radio_config) != HAL_RET_SUCCESS) {
    fail("FAIL RF start\r\n");
  }
  run();
  return 0;
}
