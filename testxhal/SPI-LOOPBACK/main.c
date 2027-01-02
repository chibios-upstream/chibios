/*
    ChibiOS - Copyright (C) 2006-2026 Giovanni Di Sirio.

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

/*
 * SPI test of the CH5xx devices. It starts on its own and reports on the UART
 * of the board at 115200 baud, 8N1.
 * Connect MOSI and MISO: PA7 and PA6 on the CH572 and CH570, PA14 and PA15 on
 * the other devices. Leave SCK, PA5 or PA13, and SCS, PA4 or PA12, open.
 */

#include <string.h>

#include "ch.h"
#include "hal.h"

#include "oop_chprintf.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#if CH5_SIO_USE_UART1 == TRUE
#define TEST_SIO                SIOD1
#define SCS_PAD                 4U
#define SCK_PAD                 5U
#define MISO_PAD                6U
#define MOSI_PAD                7U
#else
#define TEST_SIO                SIOD0
#define SCS_PAD                 12U
#define SCK_PAD                 13U
#define MOSI_PAD                14U
#define MISO_PAD                15U
#endif

/* Last byte received by the unit.*/
#if CH5_SPI_TYPE == 587U
#define SPI0_DATA               (SPI0->RD_BUFFER)
#else
#define SPI0_DATA               (SPI0->BUFFER)
#endif

/* Divider of the transfers that are checked by software, bit by bit.*/
#define SLOW                    254U

/* The code runs from flash, its speed depends on HCLK and on the flash timing for
   it. Before a start function returns the unit has sent up to MISSED bits, which
   the software does not see. LATENCY is the time of a transfer besides the bits
   with the debug checks, FIFO_CYCLES the one of each byte that does not use the
   DMA, in cycles.*/
#if (CH5_HCLK >= 60000000U) && (CH5_HCLK <= 78000000U)
#define MISSED                  7U
#define LATENCY                 24000U
#define FIFO_CYCLES             600U
#else
#define MISSED                  15U
#define LATENCY                 40000U
#define FIFO_CYCLES             1000U
#endif

/* More than the 4095 bytes that the unit counts.*/
#define LONG_SIZE               4100U

/* Guard bytes around a received buffer.*/
#define GUARD                   4U
#define GUARD_BYTE              0xA7U

/* Code in flash is too slow for following the clock.*/
#define RAM_CODE                __attribute__((section(".ramtext"), noinline))

#define CHECK(c)                check((c), __LINE__)

/*===========================================================================*/
/* Test code.                                                                */
/*===========================================================================*/

static hal_buffered_sio_c bsio1;
static uint8_t bsio1_ib[16];
static uint8_t bsio1_ob[128];
static BaseSequentialStream *chp;
static unsigned failures, checks;

static uint8_t buf[LONG_SIZE + (2U * GUARD)];
static uint8_t txbuf[300];
static const uint8_t flash_data[] = {
  0x00U, 0xFFU, 0x01U, 0x80U, 0x55U, 0xAAU, 0x12U, 0x34U, 0x56U, 0x78U, 0x9AU,
  0xBCU, 0xDEU, 0xF0U, 0x0FU, 0x1EU, 0x2DU, 0x3CU, 0x4BU, 0x5AU, 0x69U, 0x87U,
  0x96U, 0xA5U, 0xB4U, 0xC3U, 0xD2U, 0xE1U, 0x31U
};

/* The end of it is not equal to the previous bytes.*/
static const uint8_t long_data[5000] = {
  [4095] = 0x11U, [4996] = 0x35U, [4997] = 0x36U, [4998] = 0x37U,
  [4999] = 0x38U
};

static bool check(bool ok, unsigned line) {

  checks++;
  if (!ok) {
    failures++;
    chprintf(chp, "FAILED line %u\r\n", line);
    chThdSleepMilliseconds(20);
  }
  return ok;
}

CC_FORCE_INLINE static inline uint32_t counter(void) {

  return (uint32_t)HAL_LLD_GET_CNT_VALUE();
}

/* Pseudo random bytes, each transfer has other data.*/
static uint32_t seed = 1U;

static void fill_random(uint8_t *p, size_t n) {

  while (n > 0U) {
    seed = (seed * 1103515245U) + 12345U;
    *p++ = (uint8_t)(seed >> 16);
    n--;
  }
}

static uint8_t reversed(uint8_t b) {
  uint32_t i, r = 0U;

  for (i = 0U; i < 8U; i++) {
    r = (r << 1) | ((b >> i) & 1U);
  }

  return (uint8_t)r;
}

static hal_spi_config_t config = {
  .mode         = SPI_MODE_FSIZE_8,
  .ssline       = PAL_LINE(GPIOA, SCS_PAD)
};

/* The CH587W runs the tests a second time with SCK inverted, SPI modes 2 and
   1.*/
#if CH5_SPI_TYPE == 587U
#define POLARITIES              2U
#else
#define POLARITIES              1U
#endif

static uint32_t inverted;

static bool set_config(uint8_t divider, uint8_t ctrl_mod, uint8_t ctrl_cfg) {

  config.divider  = divider;
  config.ctrl_mod = ctrl_mod;
  config.ctrl_cfg = ctrl_cfg;
#if CH5_SPI_TYPE == 587U
  config.ctrl_mod2 = inverted != 0U ? CH5_SPI_SCK_INVERT : 0U;
#endif

  return drvSetCfgX(&SPID0, &config) == HAL_RET_SUCCESS;
}

static bool is_idle(void) {
  bool high = (config.ctrl_mod & CH5_SPI_SCK_MODE3) != 0U;

  return (palReadPad(GPIOA, SCK_PAD) == PAL_HIGH) == (high != (inverted != 0U));
}

/* Exchange with guard bytes, the received data is the sent one.*/
static bool exchange(size_t n, unsigned offset) {
  uint8_t *rxp = &buf[GUARD + offset];
  size_t i;
  msg_t msg;

  fill_random(txbuf, n + offset);
  memset(buf, GUARD_BYTE, n + offset + (2U * GUARD));
  spiSelectX(&SPID0);
  msg = spiExchange(&SPID0, n, &txbuf[offset], rxp);
  spiUnselectX(&SPID0);
  for (i = 0U; i < GUARD; i++) {
    if ((buf[offset + i] != GUARD_BYTE) || (rxp[n + i] != GUARD_BYTE)) {
      return false;
    }
  }

  return (msg == MSG_OK) && (memcmp(rxp, &txbuf[offset], n) == 0) &&
         is_idle();
}

/* Reads MOSI at the rising edges of SCK, where it is valid in all the modes, at
   the falling ones when SCK is inverted.
   The transfer is started with the system locked. Returns the number of bits
   until the clock stops.*/
RAM_CODE static unsigned sniff(uint8_t *p, size_t size) {
  uint32_t last = ((GPIOA->PIN >> SCK_PAD) & 1U) ^ inverted;
  uint32_t start = counter();
  unsigned bits = 0U;

  while ((counter() - start) < (SLOW * 4U)) {
    uint32_t pins = GPIOA->PIN, sck = ((pins >> SCK_PAD) & 1U) ^ inverted;

    if (sck != last) {
      last  = sck;
      start = counter();
      if (sck != 0U) {
        if ((((pins >> MOSI_PAD) & 1U) != 0U) && (bits < (size * 8U))) {
          p[bits / 8U] |= (uint8_t)(0x80U >> (bits & 7U));
        }
        bits++;
      }
    }
  }

  return bits;
}

/* Starts a transfer and compares the bits on the pads, counted from the
   end.*/
static bool sniffed(msg_t msg, const uint8_t *p, size_t n, bool lsb) {
  static uint8_t data[24];
  unsigned i, bits, missed;

  memset(data, 0, sizeof data);
  bits   = sniff(data, sizeof data);
  missed = ((unsigned)n * 8U) - bits;
  if ((msg != HAL_RET_SUCCESS) || (missed > MISSED)) {
    return false;
  }
  for (i = 0U; i < bits; i++) {
    unsigned k = i + missed;
    uint8_t b = lsb ? reversed(p[k / 8U]) : p[k / 8U];

    if ((((b << (k & 7U)) ^ (data[i / 8U] << (i & 7U))) & 0x80U) != 0U) {
      return false;
    }
  }

  return true;
}

CC_FORCE_INLINE static inline bool wait_sck(uint32_t level) {
  uint32_t start = counter();

  while ((((GPIOA->PIN >> SCK_PAD) & 1U) ^ inverted) != level) {
    if ((counter() - start) > (SLOW * 4U)) {
      return false;
    }
  }

  return true;
}

/* Drives MISO through the jumper, the unit does not drive MOSI. All the bits of
   the first byte are the same and already on the pad. The counter of the unit
   changes at the end of each byte, then the following bits change at the
   falling edges. In mode 3 the first of them is at the end of the byte.*/
RAM_CODE static void serve(const uint8_t *p, size_t size) {
  uint32_t start = counter();
  size_t bit;

  while (SPI0->TOTAL_CNT >= size) {
    if ((counter() - start) > (SLOW * 16U)) {
      return;
    }
  }
  for (bit = 8U; bit < (size * 8U); bit++) {
    if (((p[bit / 8U] >> (7U - (bit & 7U))) & 1U) != 0U) {
      GPIOA->OUT |= 1U << MOSI_PAD;
    }
    else {
      GPIOA->CLR = 1U << MOSI_PAD;
    }
    if (!wait_sck(0U) || !wait_sck(1U) || !wait_sck(0U)) {
      return;
    }
  }
}

/* Starts a transfer by its number.*/
static msg_t start_transfer(unsigned i, size_t n) {

  switch (i) {
  case 0U:
    return spiStartIgnore(&SPID0, n);
  case 1U:
    /* No received byte looks as an empty one.*/
    memset(txbuf, 0x3CU, n);
    return spiStartExchange(&SPID0, n, txbuf, buf);
  case 2U:
    return spiStartSend(&SPID0, n, long_data);
  case 3U:
    return spiStartSend(&SPID0, n, txbuf);
  default:
    return spiStartReceive(&SPID0, n, buf);
  }
}

/* Waits for the end of a transfer, without the help of the driver.*/
static bool wait_ready(void) {
  systime_t start = chVTGetSystemTime();

  while (drvGetStateX(&SPID0) != HAL_DRV_STATE_READY) {
    if (chVTTimeElapsedSinceX(start) > TIME_MS2I(2000)) {
      return false;
    }
    chThdSleep(1);
  }

  return true;
}

static const uint8_t dividers[] = {2U, 3U, 4U, 5U, 7U, 8U, 9U, 16U, 33U, 128U,
                                   254U};

static void test_config(void) {
  static const hal_spi_config_t good = {
    .mode     = SPI_MODE_FSIZE_8,
    .ssline   = PAL_LINE(GPIOA, SCS_PAD),
    .divider  = SLOW,
    .ctrl_mod = CH5_SPI_SCK_MODE3,
    .ctrl_cfg = CH5_SPI_LSB_FIRST | CH5_SPI_INPUT_DELAY
  };
  hal_spi_config_t bad;
  unsigned i;

  for (i = 0U; i < (9U + POLARITIES); i++) {
    bad = good;
    switch (i) {
    case 0U:
      bad.divider = 0U;
      break;
    case 1U:
      bad.divider = 1U;
      break;
    case 9U:
      bad.divider = 255U;
      break;
#if CH5_SPI_TYPE == 587U
    case 10U:
      bad.ctrl_mod2 = 1U;
      break;
#endif
    case 2U:
      bad.mode = SPI_MODE_FSIZE_16;
      break;
    case 3U:
      bad.mode = SPI_MODE_FSIZE_32;
      break;
    case 4U:
      bad.mode = SPI_MODE_FSIZE_8 | SPI_MODE_CIRCULAR;
      break;
    case 5U:
      bad.mode = SPI_MODE_FSIZE_8 | SPI_MODE_SLAVE;
      break;
    case 6U:
      bad.ctrl_mod |= CH5_SPI_DIR_IN;
      break;
    case 7U:
      bad.ctrl_cfg |= CH5_SPI_DMA_EN;
      break;
    default:
      bad.ctrl_mod |= CH5_SPI_CLEAR;
      break;
    }
    CHECK(drvStart(&SPID0, &bad) == HAL_RET_CONFIG_ERROR);
    CHECK(drvGetStateX(&SPID0) == HAL_DRV_STATE_STOP);
    CHECK(drvStart(&SPID0, &good) == HAL_RET_SUCCESS);
    CHECK(drvSetCfgX(&SPID0, &bad) != HAL_RET_SUCCESS);
    CHECK(SPI0->CLOCK_DIV == SLOW);
    drvStop(&SPID0);
  }

  /* The default configuration, by start and by number.*/
  CHECK(drvStart(&SPID0, NULL) == HAL_RET_SUCCESS);
  CHECK(SPI0->CLOCK_DIV == CH5_SPI_DEFAULT_DIVIDER);
  CHECK(drvSetCfgX(&SPID0, &good) == HAL_RET_SUCCESS);
  CHECK(palReadPad(GPIOA, SCK_PAD) == PAL_HIGH);
  CHECK(drvSelectCfgX(&SPID0, 0U) != NULL);
  CHECK(SPI0->CLOCK_DIV == CH5_SPI_DEFAULT_DIVIDER);
  CHECK(palReadPad(GPIOA, SCK_PAD) == PAL_LOW);
  CHECK(drvSelectCfgX(&SPID0, 1U) == NULL);

  /* The pads belong to the port when the driver is stopped.*/
  drvStop(&SPID0);
  for (i = 0U; i < 4U; i++) {
    palWritePad(GPIOA, SCK_PAD, i & 1U);
    palWritePad(GPIOA, MOSI_PAD, i >> 1);
    chThdSleepMilliseconds(1);
    CHECK(palReadPad(GPIOA, SCK_PAD) == (i & 1U));
    CHECK(palReadPad(GPIOA, MOSI_PAD) == (i >> 1));
    CHECK(palReadPad(GPIOA, MISO_PAD) == (i >> 1));
  }
  palSetPad(GPIOA, MOSI_PAD);
}

/* Bits on the pads, in all the modes.*/
static void test_bits(void) {
  static uint8_t data[24], ones[24];
  unsigned i, k, n;
  msg_t msg;

  memset(ones, 0xFF, sizeof ones);
  for (i = 0U; i < 4U; i++) {
    bool mode3 = (i & 1U) != 0U, lsb = (i & 2U) != 0U, ok;

    CHECK(set_config(SLOW, mode3 ? CH5_SPI_SCK_MODE3 : 0U,
                     lsb ? CH5_SPI_LSB_FIRST : 0U));

    /* Sending from SRAM at any address, idle bytes and a short transfer from
       flash. The transfer ends when the system is unlocked.*/
    for (n = 1U; n <= 20U; n += n < 9U ? 1U : 11U) {
      fill_random(txbuf, n + 3U);
      for (k = 0U; k < 6U; k++) {
        const uint8_t *p = k < 4U ? &txbuf[k] : k == 4U ? flash_data : ones;

        if ((k == 4U) && (n > CH5_SPI_FIFO_SIZE)) {
          continue;
        }
        chSysLock();
        msg = k < 5U ? spiStartSendI(&SPID0, n, p) :
                       spiStartIgnoreI(&SPID0, n);
        ok  = sniffed(msg, p, n, lsb);
        chSysUnlock();
        if (!CHECK(ok)) {
          chprintf(chp, "  mode %u, %u bytes, case %u\r\n", i, n, k);
        }
        CHECK(wait_ready());
        CHECK(is_idle());
      }

      /* One byte of an exchange.*/
      chSysLock();
      msg = spiStartExchangeI(&SPID0, 1U, txbuf, buf);
      ok  = sniffed(msg, txbuf, 1U, lsb);
      chSysUnlock();
      CHECK(ok);
      CHECK(wait_ready());
      CHECK(buf[0] == txbuf[0]);

      /* Receiving at any address.*/
      for (k = 0U; k < 4U; k++) {
        size_t j;

        ok = true;
        fill_random(data, n);
        data[0] = (k & 1U) != 0U ? 0xFFU : 0U;
        memset(buf, GUARD_BYTE, n + k + (2U * GUARD));
        SPI0->CTRL_MOD &= (uint8_t)~CH5_SPI_MOSI_OE;
        palWritePad(GPIOA, MOSI_PAD, data[0] >> 7);
        chSysLock();
        msg = spiStartReceiveI(&SPID0, n, &buf[GUARD + k]);
        serve(data, n);
        chSysUnlock();
        CHECK(wait_ready());
        palSetPad(GPIOA, MOSI_PAD);
        for (j = 0U; j < n + k + (2U * GUARD); j++) {
          uint8_t b = GUARD_BYTE;

          if ((j >= GUARD + k) && (j < GUARD + k + n)) {
            b = data[j - GUARD - k];
            b = lsb ? reversed(b) : b;
          }
          ok = ok && (buf[j] == b);
        }
        if (!CHECK((msg == HAL_RET_SUCCESS) && ok)) {
          chprintf(chp, "  mode %u, %u bytes at %u: %02x, sent %02x\r\n", i, n,
                   k, buf[GUARD + k], data[0]);
        }
        CHECK(set_config(SLOW, config.ctrl_mod, config.ctrl_cfg));
      }
    }
  }
}

/* The same data at all the speeds.*/
static void test_exchange(void) {
  unsigned i, k, n;

  for (i = 0U; i < 2U; i++) {
    for (k = 2U; k <= 254U; k++) {
      CHECK(set_config(k, i != 0U ? CH5_SPI_SCK_MODE3 : 0U, 0U));
      if (!CHECK(exchange(16U, 0U))) {
        chprintf(chp, "  mode %u, divider %u\r\n", i, k);
      }
    }
  }

  for (i = 0U; i < 8U; i++) {
    for (k = 0U; k < sizeof dividers; k++) {
      CHECK(set_config(dividers[k], (i & 1U) != 0U ? CH5_SPI_SCK_MODE3 : 0U,
                       ((i & 2U) != 0U ? CH5_SPI_LSB_FIRST : 0U) |
                       ((i & 4U) != 0U ? CH5_SPI_INPUT_DELAY : 0U)));
      for (n = 1U; n < 290U; n = n < 10U ? n + 1U : n * 3U) {
        if (!CHECK(exchange(n, n & 3U))) {
          chprintf(chp, "  settings %u, divider %u, %u bytes\r\n", i,
                   dividers[k], n);
          break;
        }
      }
    }
  }
}

/* The unit receives while it sends. The last byte tells that the data is in
   step with the count, the time tells the number of bytes.*/
static bool send(const uint8_t *p, size_t n, uint32_t margin) {
  uint32_t t, wire = (uint32_t)n * 8U * config.divider;
  uint8_t last = p == NULL ? 0xFFU : p[n - 1U];
  msg_t msg;

  t   = counter();
  msg = p == NULL ? spiIgnore(&SPID0, n) : spiSend(&SPID0, n, p);
  t   = counter() - t;
  if ((msg != MSG_OK) || (SPI0_DATA != last) || (t < (wire - config.divider)) ||
      (t > (wire + margin)) || !is_idle()) {
    chprintf(chp, "  divider %u, %u bytes, last %02x, expected %02x, "
             "%u cycles of %u\r\n", config.divider, n, SPI0_DATA, last, t,
             wire);
    return false;
  }

  return true;
}

static void test_send(void) {
  unsigned i, n;

  for (i = 0U; i < sizeof dividers; i++) {
    CHECK(set_config(dividers[i], (i & 1U) != 0U ? CH5_SPI_SCK_MODE3 : 0U, 0U));
    for (n = 1U; n <= 40U; n++) {
      fill_random(txbuf, n);
      CHECK(send(txbuf, n, LATENCY + (n * 4U)));
      if (n <= sizeof flash_data) {
        CHECK(send(flash_data, n, LATENCY + (n * FIFO_CYCLES)));
      }
    }
    CHECK(send(NULL, n, LATENCY + (n * 4U)));
  }

  /* More than the counter of the unit holds.*/
  fill_random(buf, LONG_SIZE);
  for (i = 2U; i <= 8U; i += 3U) {
    CHECK(set_config((uint8_t)i, 0U, 0U));
    for (n = 4094U; n <= LONG_SIZE; n++) {
      CHECK(send(buf, n, (2U * LATENCY) + (n * 4U)));
      CHECK(send(NULL, n, (2U * LATENCY) + (n * 4U)));
    }
    CHECK(send(long_data, sizeof long_data, (sizeof long_data * FIFO_CYCLES) +
               (2U * LATENCY)));
  }
}

/* The level of MISO changes in the middle.*/
static void test_receive(void) {
  unsigned i, k;
  size_t j, n;
  bool ok;

  for (i = 0U; i < sizeof dividers; i++) {
    for (k = 0U; k < 4U; k++) {
      n = (k & 1U) != 0U ? LONG_SIZE : dividers[i] > 9U ? 300U : 1200U;
      if ((n == LONG_SIZE) && (dividers[i] > 9U)) {
        continue;
      }
      CHECK(set_config(dividers[i],
                       (k & 2U) != 0U ? CH5_SPI_SCK_MODE3 : 0U, 0U));
      memset(buf, GUARD_BYTE, n + (2U * GUARD));
      SPI0->CTRL_MOD &= (uint8_t)~CH5_SPI_MOSI_OE;
      palClearPad(GPIOA, MOSI_PAD);
      CHECK(spiStartReceive(&SPID0, n, &buf[GUARD]) == HAL_RET_SUCCESS);
      while (((volatile uint8_t *)buf)[GUARD + (n / 2U)] == GUARD_BYTE) {
      }
      palSetPad(GPIOA, MOSI_PAD);
      CHECK(wait_ready());
      ok = is_idle();
      for (j = 0U; j < GUARD; j++) {
        ok = ok && (buf[j] == GUARD_BYTE) && (buf[GUARD + n + j] == GUARD_BYTE);
      }
      for (j = 0U; (j < n) && (buf[GUARD + j] == 0U); j++) {
      }
      ok = ok && (j > (n / 2U)) && (j < n);
      for (j++; j < n; j++) {
        ok = ok && (buf[GUARD + j] == 0xFFU);
      }
      if (!CHECK(ok)) {
        chprintf(chp, "  divider %u, case %u\r\n", dividers[i], k);
      }

      /* MOSI stays high, as SD cards require.*/
      CHECK(set_config(dividers[i], config.ctrl_mod, 0U));
      memset(buf, 0, 40U);
      memset(txbuf, 0, 20U);
      CHECK(spiSend(&SPID0, 20U, txbuf) == MSG_OK);
      CHECK(spiReceive(&SPID0, 40U, buf) == MSG_OK);
      for (j = 0U, ok = true; j < 40U; j++) {
        ok = ok && (buf[j] == 0xFFU);
      }
      CHECK(ok);
    }
  }
}

/* A long exchange in place.*/
static void test_long_exchange(void) {
  uint32_t start, t;
  unsigned i;
  size_t j;
  bool ok;

  for (i = 0U; i < 5U; i++) {
    CHECK(set_config(dividers[i], 0U, 0U));
    start = seed;
    fill_random(buf, LONG_SIZE);
    t = counter();
    CHECK(spiExchange(&SPID0, LONG_SIZE, buf, buf) == MSG_OK);
    t    = counter() - t;
    seed = start;
    for (j = 0U, ok = true; j < LONG_SIZE; j++) {
      uint8_t b;

      fill_random(&b, 1U);
      ok = ok && (buf[j] == b);
    }
    CHECK(ok);
    chprintf(chp, "  exchange with divider %u, %u cycles per byte\r\n",
             dividers[i], t / LONG_SIZE);
    chThdSleepMilliseconds(20);
  }
}

static volatile unsigned calls;
static volatile driver_state_t call_state;

static void callback(void *ip) {

  call_state = drvGetStateX(ip);
  calls++;
}

/* Asynchronous transfers, the callback and the end by a stop.*/
static void test_async(void) {
  unsigned i;
  size_t n, left, sent, j;
  uint32_t t;
  bool ok;

  drvSetCallbackX(&SPID0, callback);
  CHECK(set_config(SLOW, 0U, 0U));
  for (i = 0U; i < 5U; i++) {
    n = (i == 2U) ? sizeof long_data : 250U;

    /* Once to the end and once stopped.*/
    calls = 0U;
    CHECK(start_transfer(i, n) == HAL_RET_SUCCESS);
    CHECK((i == 1U) || (drvGetStateX(&SPID0) == HAL_DRV_STATE_ACTIVE));
    CHECK(wait_ready());
    CHECK((calls == 1U) && (call_state == HAL_DRV_STATE_COMPLETE));
    chThdSleepMilliseconds(2);
    CHECK(calls == 1U);

    memset(buf, GUARD_BYTE, 300U);
    calls = 0U;
    left  = 0U;
    t     = counter();
    CHECK(start_transfer(i, n) == HAL_RET_SUCCESS);
    chThdSleepMicroseconds(1000);
    while ((counter() - t) < (20U * 8U * SLOW)) {
    }
    t = counter() - t;

    /* With a fast HCLK the interrupts of an exchange can take all the time, so
       that it is over when this thread runs again.*/
    if (drvGetStateX(&SPID0) == HAL_DRV_STATE_READY) {
      CHECK(i == 1U);
      continue;
    }
    CHECK(spiStopTransfer(&SPID0, &left) == HAL_RET_SUCCESS);
    CHECK(drvGetStateX(&SPID0) == HAL_DRV_STATE_READY);
    CHECK(is_idle());

    /* An exchange waits for an interrupt now and then.*/
    sent = n - left;
    if (!CHECK((left < n) &&
               (sent <= (((t + LATENCY) / (8U * SLOW)) + 1U)) &&
               (((sent * (i == 1U ? 3U : 1U)) + 2U +
                 (LATENCY / (8U * SLOW))) >= (t / (8U * SLOW))))) {
      chprintf(chp, "  case %u, %u bytes left of %u after %u cycles\r\n", i,
               left, n, t);
    }
    if ((i == 1U) || (i == 4U)) {
      for (j = 0U, ok = true; j < n; j++) {
        ok = ok && ((buf[j] != GUARD_BYTE) == (j < (n - left)));
      }
      CHECK(ok);
    }
    chThdSleepMilliseconds(2);
    CHECK(calls == 0U);
    CHECK(SPI0->TOTAL_CNT == 0U);

    /* The unit works after the stop.*/
    CHECK(exchange(33U, 0U));
  }
  drvSetCallbackX(&SPID0, NULL);

  /* Stops with the fastest clock, there can be a byte on its way to the memory.
     The rest must be exact.*/
  CHECK(set_config(2U, 0U, 0U));
  n = 2000U;
  for (i = 0U; i < 200U; i++) {
    memset(buf, GUARD_BYTE, n);
    left = 0U;
    ok   = spiStartReceive(&SPID0, n, buf) == HAL_RET_SUCCESS;
    t    = counter();
    while ((counter() - t) < (i * 37U)) {
    }
    ok   = ok && (spiStopTransfer(&SPID0, &left) == HAL_RET_SUCCESS);
    sent = 0U;
    while ((sent < n) && (buf[sent] != GUARD_BYTE)) {
      sent++;
    }
    for (j = sent; j < n; j++) {
      ok = ok && (buf[j] == GUARD_BYTE);
    }
    if (!CHECK(ok && (left > 0U) && ((sent + left) == n))) {
      chprintf(chp, "  stop %u, %u bytes received, %u left\r\n", i, sent,
               left);
    }
  }

  /* Waiting threads wake up.*/
  CHECK(set_config(SLOW, 0U, 0U));
  CHECK(spiStartIgnore(&SPID0, 100U) == HAL_RET_SUCCESS);
  CHECK(spiSynchronizeState(&SPID0, HAL_DRV_STATE_COMPLETE, TIME_US2I(100)) ==
        MSG_TIMEOUT);
  CHECK(spiSynchronizeState(&SPID0, HAL_DRV_STATE_COMPLETE, TIME_S2I(1)) ==
        MSG_OK);
}

int main(void) {
  unsigned i;

  halInit();
  chSysInit();

  bsioObjectInit(&bsio1, &TEST_SIO, bsio1_ib, sizeof bsio1_ib,
                 bsio1_ob, sizeof bsio1_ob);
  (void)drvStart(&bsio1, NULL);
  chp = (BaseSequentialStream *)&bsio1.chn;
  chThdSleepMilliseconds(500);
  chprintf(chp, "\r\n=== SPI test, " PLATFORM_NAME ", HCLK %u\r\n", CH5_HCLK);

  /* Pads of the unit.*/
  palSetPad(GPIOA, SCS_PAD);
  palSetPadMode(GPIOA, SCS_PAD, PAL_MODE_OUTPUT_PUSHPULL);
  palSetPadMode(GPIOA, SCK_PAD, PAL_MODE_OUTPUT_PUSHPULL);
  palSetPadMode(GPIOA, MISO_PAD, PAL_MODE_INPUT_PULLUP);

  /* The wire.*/
  for (i = 0U; i < 4U; i++) {
    palWritePad(GPIOA, MOSI_PAD, i & 1U);
    palSetPadMode(GPIOA, MOSI_PAD, PAL_MODE_OUTPUT_PUSHPULL);
    chThdSleepMilliseconds(1);
    if (!CHECK(palReadPad(GPIOA, MISO_PAD) == (i & 1U))) {
      chprintf(chp, "MOSI and MISO are not connected\r\n");
      break;
    }
  }

  if (failures == 0U) {
    test_config();
    config.divider = SLOW;
    (void)drvStart(&SPID0, &config);
    for (inverted = 0U; inverted < POLARITIES; inverted++) {
      chprintf(chp, "Bits\r\n");
      chThdSleepMilliseconds(20);
      test_bits();
      chprintf(chp, "Exchange\r\n");
      chThdSleepMilliseconds(20);
      test_exchange();
      test_long_exchange();
      chprintf(chp, "Send\r\n");
      chThdSleepMilliseconds(20);
      test_send();
      chprintf(chp, "Receive\r\n");
      chThdSleepMilliseconds(20);
      test_receive();
      chprintf(chp, "Asynchronous\r\n");
      chThdSleepMilliseconds(20);
      test_async();
    }
    drvStop(&SPID0);
  }

  chprintf(chp, "%u checks, %u failures\r\n", checks, failures);
  chprintf(chp, "=== SPI test %s\r\n", failures == 0U ? "PASS" : "FAIL");

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
