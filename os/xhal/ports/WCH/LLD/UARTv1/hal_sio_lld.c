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

/**
 * @file    UARTv1/hal_sio_lld.c
 * @brief   CH5xx FIFO UART low level driver.
 *
 * @addtogroup SIO
 * @{
 */

#include "hal.h"

#if HAL_USE_SIO == TRUE

/* Keep the interrupt and FIFO paths in SRAM. At 6.4 MHz a 115200 baud
   character leaves only about 560 cycles for full duplex service.*/
#define UART_RAM                __attribute__((section(".ramtext")))

#define RX_ERRORS               (SIO_EV_ALL_ERRORS | SIO_EV_RX_BREAK)
#define RX_EVENTS               (SIO_EV_RX_NOTEMPTY | SIO_EV_RX_IDLE)

static const SIOConfig default_config = SIO_DEFAULT_CONFIGURATION;

#if CH5_SIO_USE_UART0
SIODriver SIOD0;

CH_IRQ_HANDLER(CH5_UART0_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD0);
  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_SIO_USE_UART1
SIODriver SIOD1;

CH_IRQ_HANDLER(CH5_UART1_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD1);
  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_SIO_USE_UART2
SIODriver SIOD2;

CH_IRQ_HANDLER(CH5_UART2_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD2);
  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_SIO_USE_UART3
SIODriver SIOD3;

CH_IRQ_HANDLER(CH5_UART3_HANDLER) {

  CH_IRQ_PROLOGUE();
  sio_lld_serve_interrupt(&SIOD3);
  CH_IRQ_EPILOGUE();
}
#endif

/* Keep event decoding off the per-byte path. Return the original status
   so that sample_status() can tail-call this function.*/
UART_RAM CC_NO_INLINE
static uint8_t latch_status(SIODriver *siop, uint8_t lsr, bool notify) {
  sioevents_t flags = 0U;

  if ((lsr & CH5_UART_LSR_OE) != 0U) {
    flags |= SIO_EV_OVERRUN_ERR;
  }
  if ((lsr & CH5_UART_LSR_PE) != 0U) {
    flags |= SIO_EV_PARITY_ERR;
  }
  if ((lsr & CH5_UART_LSR_FE) != 0U) {
    flags |= SIO_EV_FRAMING_ERR;
  }
  if ((lsr & CH5_UART_LSR_BI) != 0U) {
    flags |= SIO_EV_RX_BREAK;
  }
  if (((lsr & CH5_UART_LSR_TEMT) != 0U) && siop->tx_pending) {
    flags |= SIO_EV_TX_END;
    siop->tx_pending = false;
  }

  /* Polling can consume an error or TX completion before the ISR.
     The ISR itself is already about to deliver the sampled events.*/
  flags &= ~siop->latched;
  siop->latched |= flags;
  if (notify && (flags != 0U)) {
    sioevents_t wanted = siop->enabled;

#if SIO_USE_SYNCHRONIZATION == TRUE
    if ((siop->sync_rx != NULL) || (siop->sync_rxidle != NULL)) {
      wanted |= RX_ERRORS;
    }
#endif
    if ((flags & wanted) != 0U) {
      pficSetPending(siop->irq);
    }
  }
  return lsr;
}

/* Read the destructive LSR under the system lock. Polling for TX
   completion must preserve RX errors even if the hardware drops the IRQ.*/
UART_RAM
static uint8_t sample_status(SIODriver *siop, bool notify) {
  uint8_t lsr = siop->uart->LSR;

  if (((lsr & (CH5_UART_LSR_OE | CH5_UART_LSR_PE | CH5_UART_LSR_FE |
               CH5_UART_LSR_BI)) != 0U) ||
      (((lsr & CH5_UART_LSR_TEMT) != 0U) && siop->tx_pending)) {
    return latch_status(siop, lsr, notify);
  }
  return lsr;
}

/* Data interrupts are one-shot. A read or write arms the corresponding
   source again. THRE also starts the final shift-register check.*/
UART_RAM
static void set_irqs(SIODriver *siop) {
  sioevents_t armed = siop->enabled & ~siop->delivered;
  uint8_t ier = CH5_UART_IER_TXD_EN;

  if ((siop->enabled & RX_ERRORS) != 0U) {
    ier |= CH5_UART_IER_LINE;
  }
  if (((siop->enabled & RX_EVENTS) != 0U) && !siop->rx_seen) {
    ier |= CH5_UART_IER_RX;
  }
  if (((armed & SIO_EV_TX_NOTFULL) != 0U) ||
      (((armed & SIO_EV_TX_END) != 0U) && siop->tx_pending &&
       !chVTIsArmedI(&siop->txvt))) {
    ier |= CH5_UART_IER_TX;
  }
  siop->uart->IER = ier;
}

/* Both timer paths defer notification to the peripheral's own ISR.*/
static void tx_check(virtual_timer_t *vtp, void *arg) {
  SIODriver *siop = arg;

  (void)vtp;
  pficSetPending(siop->irq);
}

static void rx_check(virtual_timer_t *vtp, void *arg) {
  SIODriver *siop = arg;
  uint8_t count;

  chSysLockFromISR();
  count = siop->uart->RFC;
  if (count != siop->rxcount) {
    siop->rxcount = count;
    chVTSetI(vtp, siop->idle_delay, rx_check, arg);
  }
  else {
    siop->latched |= SIO_EV_RX_IDLE;
    if ((siop->enabled & SIO_EV_RX_IDLE) != 0U) {
      pficSetPending(siop->irq);
    }
  }
  chSysUnlockFromISR();
}

UART_RAM
static void rx_activity(SIODriver *siop) {

  siop->latched &= ~SIO_EV_RX_IDLE;
  siop->delivered &= ~SIO_EV_RX_IDLE;
  siop->rxcount = siop->uart->RFC;
  if ((siop->enabled & SIO_EV_RX_IDLE) != 0U) {
    chVTSetI(&siop->rxvt, siop->idle_delay, rx_check, siop);
  }
}

static void init_uart(SIODriver *siop, CH5_UART_TypeDef *uart, uint32_t irq) {

  sioObjectInit(siop);
  siop->uart = uart;
  siop->irq = irq;
  chVTObjectInit(&siop->rxvt);
  chVTObjectInit(&siop->txvt);
}

void sio_lld_init(void) {

#if CH5_SIO_USE_UART0
  init_uart(&SIOD0, UART0, CH5_UART0_NUMBER);
#endif
#if CH5_SIO_USE_UART1
  init_uart(&SIOD1, UART1, CH5_UART1_NUMBER);
#endif
#if CH5_SIO_USE_UART2
  init_uart(&SIOD2, UART2, CH5_UART2_NUMBER);
#endif
#if CH5_SIO_USE_UART3
  init_uart(&SIOD3, UART3, CH5_UART3_NUMBER);
#endif
}

msg_t sio_lld_start(SIODriver *siop) {

  siop->config = sio_lld_setcfg(siop, siop->config);
  if (siop->config == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }
  pficEnableVector(siop->irq, CH5_IRQ_UART_PRIORITY);
  return HAL_RET_SUCCESS;
}

static void reset_uart(SIODriver *siop) {

  siop->uart->MCR = 0U;
  siop->uart->IER = CH5_UART_IER_RESET;
  chVTResetI(&siop->rxvt);
  chVTResetI(&siop->txvt);
  pficClearPending(siop->irq);
  siop->latched = 0U;
  siop->delivered = 0U;
  siop->rx_seen = false;
  siop->tx_pending = false;
}

void sio_lld_stop(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();

  pficDisableVector(siop->irq);
  reset_uart(siop);
  chSysRestoreStatusX(sts);
}

const SIOConfig *sio_lld_setcfg(SIODriver *siop, const SIOConfig *config) {
  CH5_UART_TypeDef *u = siop->uart;
  const uint32_t clock = CH5_HCLK / 8U;
  uint32_t baud, div, step, dl, actual, error;
  syssts_t sts;

  if (config == NULL) {
    config = &default_config;
  }

  /* Baud = HCLK / (8 * DIV * DL). Keep the smallest prescaler and
     round the latch. Reject errors over 2.5% before touching a live UART.*/
  baud = config->baud;
  if ((baud == 0U) || (baud > clock) || (config->lcr > 0x3FU)) {
    return NULL;
  }
  div = (clock / baud) / 65536U + 1U;
  if (div > 127U) {
    return NULL;
  }
  step = div * baud;
  dl = (clock + step / 2U) / step;
  if ((dl == 0U) || (dl > 65535U)) {
    return NULL;
  }
  actual = step * dl;
  error = actual > clock ? actual - clock : clock - actual;
  if (error * 40U > actual) {
    return NULL;
  }

  sts = chSysGetStatusAndLockX();
  reset_uart(siop);
  u->DIV = (uint8_t)div;
  u->DL = (uint16_t)dl;
  u->LCR = (uint8_t)config->lcr;
  /* Coalesce RX interrupts. Short tails raise the receive timeout
     interrupt after four frame times even below the FIFO threshold.*/
  u->FCR = CH5_UART_FCR_ENABLE | CH5_UART_FCR_TRIG4 |
           CH5_UART_FCR_RX_CLR | CH5_UART_FCR_TX_CLR;
  /* Four maximum-length frames plus one tick for rounding.*/
  siop->idle_delay = (48U * CH_CFG_ST_FREQUENCY + baud - 1U) / baud + 1U;
  set_irqs(siop);
  u->MCR = CH5_UART_MCR_INT_OE;
  chSysRestoreStatusX(sts);
  return config;
}

const hal_sio_config_t *sio_lld_selcfg(SIODriver *siop,
                                       unsigned cfgnum) {

#if SIO_USE_CONFIGURATIONS == TRUE
  extern const sio_configurations_t sio_configurations;

  if (cfgnum >= sio_configurations.cfgsnum) {
    return NULL;
  }

  return (const void *)sio_lld_setcfg(siop, &sio_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return (const void *)sio_lld_setcfg(siop, NULL);
#endif
}

void sio_lld_update_enable_flags(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();

  siop->delivered &= siop->enabled;
  if ((siop->enabled & SIO_EV_RX_IDLE) == 0U) {
    chVTResetI(&siop->rxvt);
  }
  else if (siop->rx_seen && !chVTIsArmedI(&siop->rxvt) &&
           !sio_lld_is_rx_idle(siop)) {
    rx_activity(siop);
  }
  if ((siop->enabled & SIO_EV_TX_END) == 0U) {
    chVTResetI(&siop->txvt);
  }
  set_irqs(siop);
  if (((siop->enabled & siop->latched & ~siop->delivered) != 0U) ||
      (siop->rx_seen && ((siop->enabled & ~siop->delivered &
                          SIO_EV_RX_NOTEMPTY) != 0U))) {
    pficSetPending(siop->irq);
  }
  chSysRestoreStatusX(sts);
}

bool sio_lld_has_rx_errors(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();
  bool errors;

  (void)sample_status(siop, true);
  errors = (siop->latched & RX_ERRORS) != 0U;
  chSysRestoreStatusX(sts);
  return errors;
}

bool sio_lld_is_tx_ongoing(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();
  bool ongoing;

  ongoing = (sample_status(siop, true) & CH5_UART_LSR_TEMT) == 0U;
  chSysRestoreStatusX(sts);
  return ongoing;
}

static sioevents_t get_events(SIODriver *siop) {
  sioevents_t events;

  (void)sample_status(siop, true);
  events = siop->latched;
  if (!sio_lld_is_rx_empty(siop)) {
    events |= SIO_EV_RX_NOTEMPTY;
  }
  if (!sio_lld_is_tx_full(siop)) {
    events |= SIO_EV_TX_NOTFULL;
  }
  return events;
}

sioevents_t sio_lld_get_events(SIODriver *siop) {
  syssts_t sts = chSysGetStatusAndLockX();
  sioevents_t events = get_events(siop);

  chSysRestoreStatusX(sts);
  return events;
}

sioevents_t sio_lld_get_and_clear_events(SIODriver *siop, sioevents_t events) {
  syssts_t sts = chSysGetStatusAndLockX();
  sioevents_t pending = get_events(siop) & events;

  /* Data readiness is a level and cannot be acknowledged here.*/
  siop->latched &= ~pending;
  siop->delivered &= ~(pending & ~SIO_EV_ALL_DATA);
  chSysRestoreStatusX(sts);
  return pending;
}

sioevents_t sio_lld_get_and_clear_errors(SIODriver *siop) {

  return sio_lld_get_and_clear_events(siop, RX_ERRORS);
}

UART_RAM
size_t sio_lld_read(SIODriver *siop, uint8_t *buffer, size_t n) {
  syssts_t sts = chSysGetStatusAndLockX();
  size_t rd = 0U;

  while ((rd < n) && !sio_lld_is_rx_empty(siop)) {
    /* Capture the status of this frame before advancing the FIFO.*/
    (void)sample_status(siop, true);
    buffer[rd++] = siop->uart->DATA;
  }
  if (rd != 0U) {
    siop->rx_seen = false;
    siop->delivered &= ~SIO_EV_RX_NOTEMPTY;
    rx_activity(siop);
    set_irqs(siop);
  }
  chSysRestoreStatusX(sts);
  return rd;
}

UART_RAM
size_t sio_lld_write(SIODriver *siop, const uint8_t *buffer, size_t n) {
  syssts_t sts = chSysGetStatusAndLockX();
  size_t wr = 0U;

  while ((wr < n) && !sio_lld_is_tx_full(siop)) {
    siop->uart->DATA = buffer[wr++];
  }
  if (wr != 0U) {
    chVTResetI(&siop->txvt);
    siop->tx_pending = true;
    siop->latched &= ~SIO_EV_TX_END;
    siop->delivered &= ~(SIO_EV_TX_NOTFULL | SIO_EV_TX_END);
    set_irqs(siop);
  }
  chSysRestoreStatusX(sts);
  return wr;
}

msg_t sio_lld_get(SIODriver *siop) {
  uint8_t data;

  if (sio_lld_read(siop, &data, 1U) == 0U) {
    return MSG_TIMEOUT;
  }
  return (msg_t)data;
}

void sio_lld_put(SIODriver *siop, uint_fast16_t data) {
  uint8_t byte = (uint8_t)data;

  (void)sio_lld_write(siop, &byte, 1U);
}

msg_t sio_lld_control(SIODriver *siop, unsigned int operation, void *arg) {

  (void)siop;
  (void)operation;
  (void)arg;
  return MSG_OK;
}

UART_RAM
void sio_lld_serve_interrupt(SIODriver *siop) {
  sioevents_t events;
  uint8_t lsr;
  bool rx_errors;

  chSysLockFromISR();
  /* IIR acknowledges THRE. Sample all sources, including any event saved
     by a concurrent X-class status query, before rearming interrupts.*/
  (void)siop->uart->IIR;
  lsr = sample_status(siop, false);
  events = siop->latched;
  if ((lsr & CH5_UART_LSR_DATA) != 0U) {
    if (!siop->rx_seen) {
      siop->rx_seen = true;
      rx_activity(siop);
    }
    events = siop->latched | SIO_EV_RX_NOTEMPTY;
  }
  if ((lsr & CH5_UART_LSR_THRE) != 0U) {
    events |= SIO_EV_TX_NOTFULL;
    if (siop->tx_pending && ((siop->enabled & SIO_EV_TX_END) != 0U) &&
        !chVTIsArmedI(&siop->txvt)) {
      chVTSetI(&siop->txvt, 1U, tx_check, siop);
    }
  }
  /* RX waiters must see errors even when callbacks for them are masked.*/
  rx_errors = (events & RX_ERRORS) != 0U;
  events &= siop->enabled & ~siop->delivered;
  siop->delivered |= events;
  set_irqs(siop);
  chSysUnlockFromISR();

  if (rx_errors) {
    __sio_wakeup_errors(siop);
  }
  else {
    if ((events & SIO_EV_RX_NOTEMPTY) != 0U) {
      __sio_wakeup_rx(siop);
    }
    if ((events & SIO_EV_RX_IDLE) != 0U) {
      __sio_wakeup_rxidle(siop);
    }
  }
  if ((events & SIO_EV_TX_NOTFULL) != 0U) {
    __sio_wakeup_tx(siop);
  }
  if ((events & SIO_EV_TX_END) != 0U) {
    __sio_wakeup_txend(siop);
  }
  if (events != 0U) {
    __sio_callback(siop);
  }
}

#endif /* HAL_USE_SIO == TRUE */

/** @} */
