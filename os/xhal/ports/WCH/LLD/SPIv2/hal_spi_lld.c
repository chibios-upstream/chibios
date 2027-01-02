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
 * @file    SPIv2/hal_spi_lld.c
 * @brief   CH5xx SPI subsystem low level driver source.
 *
 * @addtogroup HAL_SPI
 * @{
 */

#include "hal.h"

#if HAL_USE_SPI || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* The DMA address registers hold offsets into the SRAM, on the CH587W
   addresses.*/
#if CH5_SPI_TYPE == 587U
#define SPI_DMA_ADDRESS(addr)       (addr)
#else
#define SPI_DMA_ADDRESS(addr)       ((uint16_t)(addr))
#endif

/* Base address of the SRAM.*/
#define SPI_SRAM_BASE               0x20000000U

/* Largest value of the 12 bits byte counter.*/
#define SPI_MAX_COUNT               4095U

/* With 255 the data on MOSI changes two times in each clock period in
   mode 0.*/
#define SPI_MAX_DIVIDER             254U

/* Largest clock divider with CH5_SPI_EXCHANGE_BURST bytes in an interrupt.*/
#define SPI_BURST_DIVIDER           8U

/* Settings that the application can select.*/
#define SPI_CTRL_MOD_USER           CH5_SPI_SCK_MODE3
#define SPI_CTRL_CFG_USER           (CH5_SPI_LSB_FIRST | CH5_SPI_INPUT_DELAY)

/* The flash has no cache, a loop in it is many times slower than in RAM.*/
#define SPI_RAM_CODE                __attribute__((section(".ramtext"), noinline))

/* All the interrupt flags, the remaining bit is a status.*/
#define SPI_INT_ALL                 0xBFU

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   SPID0 driver identifier.
 */
#if CH5_SPI_USE_SPI0 || defined(__DOXYGEN__)
hal_spi_driver_c SPID0;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_spi_config_t spi_default_config = SPI_DEFAULT_CONFIGURATION;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Validates a configuration.
 *
 * @param[in] config    pointer to the @p hal_spi_config_t structure
 * @return              The configuration validity.
 */
static bool spi_lld_is_valid(const hal_spi_config_t *config) {

  return (config->mode == SPI_MODE_FSIZE_8) &&
         (config->divider >= 2U) &&
         (config->divider <= SPI_MAX_DIVIDER) &&
         ((config->ctrl_mod & ~SPI_CTRL_MOD_USER) == 0U) &&
#if CH5_SPI_TYPE == 587U
         ((config->ctrl_mod2 & ~CH5_SPI_SCK_INVERT) == 0U) &&
#endif
         ((config->ctrl_cfg & ~SPI_CTRL_CFG_USER) == 0U);
}

/**
 * @brief   Puts the unit in its idle state with a configuration.
 * @details The FIFO and the counter are cleared, a transfer is aborted.
 * @note    The DMA has to be off before the unit is cleared. Clearing it with
 *          the DMA running stops the whole device, the debug interface
 *          included, until the next power cycle.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] config    pointer to the @p hal_spi_config_t structure
 */
static void spi_lld_idle(hal_spi_driver_c *spip,
                         const hal_spi_config_t *config) {
  uint32_t mod = CH5_SPI_SCK_OE | CH5_SPI_MOSI_OE | config->ctrl_mod;

  spip->spi->INTER_EN  = 0U;
  spip->spi->CTRL_CFG  = (uint8_t)(CH5_SPI_AUTO_IF | config->ctrl_cfg);
  spip->spi->CTRL_MOD  = (uint8_t)(mod | CH5_SPI_CLEAR);
#if CH5_SPI_TYPE == 587U
  spip->spi->CTRL_MOD2 = config->ctrl_mod2;
#endif
  spip->spi->CLOCK_DIV = config->divider;
  spip->spi->INT_FLAG  = SPI_INT_ALL;
  spip->spi->CTRL_MOD  = (uint8_t)mod;
}

/**
 * @brief   Checks if the DMA can reach a buffer.
 *
 * @param[in] buf       pointer to the buffer
 * @param[in] n         size of the buffer
 * @return              The check result.
 */
static bool spi_lld_is_sram(const void *buf, size_t n) {
  uint32_t offset = (uint32_t)buf - SPI_SRAM_BASE;

  return (offset < CH5_SPI_SRAM_SIZE) && (n <= (CH5_SPI_SRAM_SIZE - offset));
}

/**
 * @brief   Writes the FIFO until it is full or the count is complete.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 */
static void spi_lld_fill(hal_spi_driver_c *spip) {

  while ((spip->fill > 0U) && (spip->spi->FIFO_CNT < CH5_SPI_FIFO_SIZE)) {
    spip->spi->FIFO = *spip->txptr++;
    spip->fill--;
  }
}

/**
 * @brief   Reads the received byte of an exchange and sends the next one.
 * @details The function waits for the following bytes, up to a limit.
 *
 * @param[in] spi       pointer to the SPI registers block
 * @param[in] txptr     byte sent while the received one came in
 * @param[out] rxptr    place of the received byte
 * @param[in] n         bytes to be received, at least one
 * @param[in] limit     limit of the bytes to be received now, at least one
 * @return              The number of received bytes.
 */
SPI_RAM_CODE static size_t spi_lld_burst(CH5_SPI_TypeDef *spi,
                                         const uint8_t *txptr, uint8_t *rxptr,
                                         size_t n, size_t limit) {
  size_t i = 0U;

  while (true) {
    rxptr[i] = spi->BUFFER;
    spi->INT_FLAG = CH5_SPI_INT_BYTE;
    if ((i + 1U) < n) {
      spi->FIFO = txptr[i + 1U];
    }
    i++;
    if ((i == n) || (i == limit)) {
      return i;
    }
    while ((spi->INT_FLAG & CH5_SPI_INT_BYTE) == 0U) {
    }
  }
}

/**
 * @brief   Prepares the unit for receiving.
 * @details The first byte on MOSI comes from the memory of the FIFO, the
 *          following ones are 0xFF. So the FIFO is filled with 0xFF, which is
 *          not sent while the counter is zero.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 */
static void spi_lld_prepare_receive(hal_spi_driver_c *spip) {
  uint32_t mod = spip->spi->CTRL_MOD & ~CH5_SPI_DIR_IN;
  unsigned i;

  spip->spi->CTRL_MOD = (uint8_t)mod;
  for (i = 0U; i < CH5_SPI_FIFO_SIZE; i++) {
    spip->spi->FIFO = 0xFFU;
  }
  spip->spi->CTRL_MOD = (uint8_t)(mod | CH5_SPI_CLEAR);
  spip->spi->CTRL_MOD = (uint8_t)(mod | CH5_SPI_DIR_IN);
}

/**
 * @brief   Starts the next part of a transfer, up to the limit of the counter.
 * @pre     The DMA is off.
 * @note    Receiving starts with the write of the counter. The end flag is set
 *          as long as the counter is zero, so it is cleared after that.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 */
static void spi_lld_next(hal_spi_driver_c *spip) {
  CH5_SPI_TypeDef *spi = spip->spi;
  size_t n = spip->left;
  uint32_t beg, end, dma = CH5_SPI_DMA_EN;

  if (n > SPI_MAX_COUNT) {
    n = SPI_MAX_COUNT;
  }
  spip->left -= n;

  if (spip->op == CH5_SPI_OP_EXCHANGE) {
    /* The unit waits for each byte, so the next one is written when the
       received one has been read.*/
    spip->fill     = n;
    spi->TOTAL_CNT = (uint16_t)n;
    spi->INT_FLAG  = CH5_SPI_INT_CNT | CH5_SPI_INT_BYTE;
    spi->INTER_EN  = CH5_SPI_INT_BYTE;
    spi->FIFO      = *spip->txptr;
    return;
  }

  if (spip->op == CH5_SPI_OP_SEND_FIFO) {
    spip->fill = n;
    spi_lld_fill(spip);
    spi->TOTAL_CNT = (uint16_t)n;
    spi->INT_FLAG  = CH5_SPI_INT_CNT | CH5_SPI_INT_HALF;
    spi->INTER_EN  = spip->fill > 0U ? CH5_SPI_INT_CNT | CH5_SPI_INT_HALF :
                                       CH5_SPI_INT_CNT;
    return;
  }

  if (spip->op == CH5_SPI_OP_SEND) {
    beg = (uint32_t)spip->txptr;
    end = beg + n;
    spip->txptr += n;
  }
  else {
    spi_lld_prepare_receive(spip);
    if (spip->op == CH5_SPI_OP_RECEIVE) {
      beg = (uint32_t)spip->rxptr;
      end = beg + n;
      spip->rxptr += n;
    }
    else {
      /* The DMA writes the same word again and again.*/
      beg = (uint32_t)&spip->sink;
      end = beg + sizeof spip->sink;
      dma |= CH5_SPI_DMA_LOOP;
    }
  }
  spi->DMA_BEG   = SPI_DMA_ADDRESS(beg);
  spi->DMA_END   = SPI_DMA_ADDRESS(end);
  spi->CTRL_CFG |= (uint8_t)dma;
  spi->TOTAL_CNT = (uint16_t)n;
  spi->INT_FLAG  = CH5_SPI_INT_CNT;
  spi->INTER_EN  = CH5_SPI_INT_CNT;
}

/**
 * @brief   Starts a transfer that is controlled by the counter.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] op        type of the transfer
 * @param[in] n         number of bytes
 */
static void spi_lld_run(hal_spi_driver_c *spip, ch5_spi_op_t op, size_t n) {

  spip->op   = op;
  spip->left = n;
  spi_lld_next(spip);
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH5_SPI_USE_SPI0 || defined(__DOXYGEN__)
/**
 * @brief   SPI0 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_SPI0_HANDLER) {

  CH_IRQ_PROLOGUE();

  spi_lld_serve_interrupt(&SPID0);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level SPI driver initialization.
 *
 * @notapi
 */
void spi_lld_init(void) {

#if CH5_SPI_USE_SPI0
  spiObjectInit(&SPID0);
  SPID0.spi = SPI0;
#endif
}

/**
 * @brief   Configures and activates the SPI peripheral.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_start(hal_spi_driver_c *spip) {
  const hal_spi_config_t *config = (const hal_spi_config_t *)spip->config;

  if (config == NULL) {
    config = &spi_default_config;
  }
  if (!spi_lld_is_valid(config)) {
    return HAL_RET_CONFIG_ERROR;
  }
  spip->config = config;

  spi_lld_idle(spip, config);
  pficEnableVector(CH5_SPI0_NUMBER, CH5_IRQ_SPI0_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the SPI peripheral.
 * @note    The pads of the unit are driven by PAL again.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 *
 * @notapi
 */
void spi_lld_stop(hal_spi_driver_c *spip) {

  pficDisableVector(CH5_SPI0_NUMBER);
  spip->spi->INTER_EN = 0U;
  spip->spi->CTRL_CFG = 0U;
  spip->spi->CTRL_MOD = CH5_SPI_CLEAR;
  spip->spi->INT_FLAG = SPI_INT_ALL;
}

/**
 * @brief   SPI configuration.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] config    pointer to the @p hal_spi_config_t structure
 * @return              A pointer to the current configuration structure.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_spi_config_t *spi_lld_setcfg(hal_spi_driver_c *spip,
                                       const hal_spi_config_t *config) {

  chDbgAssert(spip->state == HAL_DRV_STATE_READY, "not ready");

  if (config == NULL) {
    config = &spi_default_config;
  }
  if (!spi_lld_is_valid(config)) {
    return NULL;
  }
  spi_lld_idle(spip, config);

  return config;
}

/**
 * @brief   Selects one of the pre-defined SPI configurations.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_spi_config_t *spi_lld_selcfg(hal_spi_driver_c *spip,
                                       unsigned cfgnum) {
#if SPI_USE_CONFIGURATIONS == TRUE
  extern const spi_configurations_t spi_configurations;

  if (cfgnum >= spi_configurations.cfgsnum) {
    return NULL;
  }

  return spi_lld_setcfg(spip, &spi_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return spi_lld_setcfg(spip, NULL);
#endif
}

/**
 * @brief   Ignores data on the SPI bus.
 * @details This asynchronous function sends a series of idle bytes, 0xFF, on
 *          the SPI bus and ignores the received data.
 * @post    At the end of the operation the configured callback is invoked.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] n         number of bytes to be ignored
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_ignore(hal_spi_driver_c *spip, size_t n) {

  spi_lld_run(spip, CH5_SPI_OP_IGNORE, n);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Exchanges data on the SPI bus.
 * @details This asynchronous function starts a simultaneous transmit/receive
 *          operation.
 * @post    At the end of the operation the configured callback is invoked.
 * @note    The FIFO has one direction, so the bytes are sent one by one and
 *          each received byte is read from the data buffer. The unit waits for
 *          the interrupt service between them, no data is lost when it is
 *          late.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] n         number of bytes to be exchanged
 * @param[in] txbuf     the pointer to the transmit buffer
 * @param[out] rxbuf    the pointer to the receive buffer
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_exchange(hal_spi_driver_c *spip, size_t n,
                       const void *txbuf, void *rxbuf) {

  spip->txptr = txbuf;
  spip->rxptr = rxbuf;
  spip->spi->CTRL_MOD &= (uint8_t)~CH5_SPI_DIR_IN;
  spi_lld_run(spip, CH5_SPI_OP_EXCHANGE, n);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Sends data over the SPI bus.
 * @details This asynchronous function starts a transmit operation.
 * @post    At the end of the operation the configured callback is invoked.
 * @note    The DMA cannot read the flash. Data that is not in SRAM is written
 *          in the FIFO by the interrupt service.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] n         number of bytes to send
 * @param[in] txbuf     the pointer to the transmit buffer
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_send(hal_spi_driver_c *spip, size_t n, const void *txbuf) {

  spip->txptr = txbuf;
  spip->spi->CTRL_MOD &= (uint8_t)~CH5_SPI_DIR_IN;
  spi_lld_run(spip, spi_lld_is_sram(txbuf, n) ? CH5_SPI_OP_SEND :
                                                CH5_SPI_OP_SEND_FIFO, n);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Receives data from the SPI bus.
 * @details This asynchronous function starts a receive operation.
 * @post    At the end of the operation the configured callback is invoked.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[in] n         number of bytes to receive
 * @param[out] rxbuf    the pointer to the receive buffer
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_receive(hal_spi_driver_c *spip, size_t n, void *rxbuf) {

  chDbgCheck(spi_lld_is_sram(rxbuf, n));

  spip->rxptr = rxbuf;
  spi_lld_run(spip, CH5_SPI_OP_RECEIVE, n);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Aborts the ongoing SPI operation, if any.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 * @param[out] sizep    pointer to the counter of frames not yet transferred
 *                      or @p NULL
 * @return              The operation status.
 *
 * @notapi
 */
msg_t spi_lld_stop_transfer(hal_spi_driver_c *spip, size_t *sizep) {
  CH5_SPI_TypeDef *spi = spip->spi;
  size_t n = spip->left;

  /* The memory does not change any more. The counter and the FIFO belong to
     the started part only.*/
  spi->CTRL_CFG &= (uint8_t)~CH5_SPI_DMA_EN;
  if (spip->op == CH5_SPI_OP_RECEIVE) {
    uint32_t count, bytes;

    do {
      count = spi->TOTAL_CNT;
      bytes = spi->FIFO_CNT;
    } while (spi->TOTAL_CNT != count);
    n += count + bytes;
  }
  else if (spip->op == CH5_SPI_OP_EXCHANGE) {
    n += spip->fill;
  }
  else {
    n += spi->TOTAL_CNT;
  }
  spi_lld_idle(spip, __spi_getconf(spip));

  if (sizep != NULL) {
    *sizep = n;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Shared interrupt service routine.
 * @note    It runs with the system lock, a transfer cannot be stopped in the
 *          middle of it.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 *
 * @notapi
 */
void spi_lld_serve_interrupt(hal_spi_driver_c *spip) {
  CH5_SPI_TypeDef *spi = spip->spi;
  uint32_t flags;

  chSysLockFromISR();

  flags = spi->INT_FLAG & spi->INTER_EN;

  if ((flags & CH5_SPI_INT_BYTE) != 0U) {
    uint32_t divider = __spi_getfield(spip, divider);
    size_t n, limit = CH5_SPI_EXCHANGE_BURST;

    /* A slow clock has fewer bytes in the same time.*/
    if (divider > SPI_BURST_DIVIDER) {
      limit = ((limit * SPI_BURST_DIVIDER) / divider) + 1U;
    }
    n = spi_lld_burst(spi, spip->txptr, spip->rxptr, spip->fill, limit);
    spip->txptr += n;
    spip->rxptr += n;
    spip->fill  -= n;
    if (spip->fill == 0U) {
      /* The last clock period ends with the counter.*/
      spi->INTER_EN = CH5_SPI_INT_CNT;
      flags = spi->INT_FLAG & CH5_SPI_INT_CNT;
    }
  }

  if ((flags & CH5_SPI_INT_HALF) != 0U) {
    spi_lld_fill(spip);
    spi->INT_FLAG = CH5_SPI_INT_HALF;
    if (spip->fill == 0U) {
      spi->INTER_EN = CH5_SPI_INT_CNT;
    }
  }

  if ((flags & CH5_SPI_INT_CNT) != 0U) {
    /* Also before a change of the direction.*/
    spi->CTRL_CFG &= (uint8_t)~(CH5_SPI_DMA_EN | CH5_SPI_DMA_LOOP);
    if (spip->left > 0U) {
      spi_lld_next(spip);
    }
    else {
      spi->INTER_EN = 0U;
      _spi_isr_complete_code_i(spip);
    }
  }

  chSysUnlockFromISR();
}

#endif /* HAL_USE_SPI */

/** @} */
