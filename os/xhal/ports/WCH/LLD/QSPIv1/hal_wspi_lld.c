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
 * @file    QSPIv1/hal_wspi_lld.c
 * @brief   WCH WSPI subsystem low level driver source.
 *
 * @addtogroup WSPI
 * @{
 */

#include "hal.h"

#if HAL_USE_WSPI || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define QSPI_FCR_ALL_FLAGS      (QSPI_FCR_CTEF | QSPI_FCR_CTCF |            \
                                 QSPI_FCR_CSMF | QSPI_FCR_CTOF)

#define QSPI_CCR_DUMMY_CYCLES(n) ((n) << QSPI_CCR_DCYC_Pos)
#define QSPI_CCR_FMODE_READ     (1U << QSPI_CCR_FMODE_Pos)
#define QSPI_CCR_FMODE_MAPPED   (3U << QSPI_CCR_FMODE_Pos)

/* DMA requests for each word instead of each byte.*/
#define QSPI_CR_FTHRES_WORD     (3U << QSPI_CR_FTHRES_Pos)

/* Time limit of an abort, one millisecond. It is also done by the interrupt
   handlers, they must not wait forever.*/
#define QSPI_ABORT_TIMEOUT      (CH32_HCLK / 1000U)

/* Time limit for the DMA to empty the FIFO, in reads of its counter.*/
#define QSPI_DRAIN_MAX_READS    10000U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief QSPI1 driver identifier.*/
#if CH32_WSPI_USE_QSPI1 || defined(__DOXYGEN__)
hal_wspi_driver_c WSPID1;
#endif

/** @brief QSPI2 driver identifier.*/
#if CH32_WSPI_USE_QSPI2 || defined(__DOXYGEN__)
hal_wspi_driver_c WSPID2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_wspi_config_t wspi_default_config = {
  .dcr = CH32_WSPI_DEFAULT_DCR
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Aborts the current operation, if any, and empties the FIFO.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 */
static void wspi_lld_abort(hal_wspi_driver_c *wspip) {

  wspip->qspi->CR &= ~(QSPI_CR_TCIE | QSPI_CR_TEIE | QSPI_CR_DMAEN);
  dmaStreamDisable(wspip->dma);
  wspip->qspi->CR |= QSPI_CR_ABORT;
  (void)halRegWaitAllClear32X(&wspip->qspi->CR, QSPI_CR_ABORT,
                              QSPI_ABORT_TIMEOUT, NULL);
  (void)halRegWaitAllClear32X((volatile uint32_t *)&wspip->qspi->SR,
                              QSPI_SR_BUSY, QSPI_ABORT_TIMEOUT, NULL);
  wspip->qspi->FCR = QSPI_FCR_ALL_FLAGS;
}

/**
 * @brief   Shared DMA service routine, only used for the errors.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] flags     pre-shifted content of the ISR register
 */
static void wspi_lld_serve_dma_interrupt(hal_wspi_driver_c *wspip,
                                         uint32_t flags) {

  if ((flags & CH32_DMA_ISR_TEIF) != 0U) {
    wspi_lld_abort(wspip);
    CH32_WSPI_DMA_ERROR_HOOK(wspip);
    _wspi_isr_error_code(wspip);
  }
}

/**
 * @brief   Prepares the DMA stream for a transfer.
 * @details The data is moved in words when possible, it takes a quarter of the
 *          bus accesses.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] n         number of bytes
 * @param[in] buf       pointer to the data buffer
 * @param[in] dir       direction bits of the DMA mode
 */
static void wspi_lld_start_dma(hal_wspi_driver_c *wspip, size_t n,
                               const uint8_t *buf, uint32_t dir) {
  uint32_t cr = wspip->qspi->CR & ~QSPI_CR_FTHRES;
  uint32_t mode = wspip->dmamode | dir;

  if ((((uint32_t)buf | n) & 3U) == 0U) {
    cr   |= QSPI_CR_FTHRES_WORD;
    mode |= CH32_DMA_CR_PSIZE_WORD | CH32_DMA_CR_MSIZE_WORD;
    n    /= 4U;
  }

  chDbgAssert(n <= CH32_DMA_MAX_TRANSFER, "transfer too large");

  dmaStreamSetMemory0(wspip->dma, buf);
  dmaStreamSetTransactionSize(wspip->dma, n);
  dmaStreamSetMode(wspip->dma, mode);
  dmaStreamEnable(wspip->dma);
  wspip->qspi->CR = cr | QSPI_CR_DMAEN;
}

/**
 * @brief   Writes the registers of a command and starts it.
 * @note    The unit does not start by itself, the start bit is required.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] fmode     functional mode bits of the CCR register
 */
static void wspi_lld_start_command(hal_wspi_driver_c *wspip,
                                   const wspi_command_t *cmdp,
                                   uint32_t fmode) {

  wspip->qspi->FCR = QSPI_FCR_ALL_FLAGS;
  wspip->qspi->ABR = cmdp->alt;
  wspip->qspi->CCR = cmdp->cmd | cmdp->cfg |
                     QSPI_CCR_DUMMY_CYCLES(cmdp->dummy) | fmode;
  wspip->qspi->AR  = cmdp->addr;
  wspip->qspi->CR |= QSPI_CR_TCIE | QSPI_CR_TEIE | QSPI_CR_START;
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level WSPI driver initialization.
 *
 * @notapi
 */
void wspi_lld_init(void) {

#if CH32_WSPI_USE_QSPI1
  wspiObjectInit(&WSPID1);
  WSPID1.qspi    = QSPI1;
  WSPID1.dma     = NULL;
  WSPID1.dmamode = CH32_DMA_CR_PL(CH32_WSPI_QSPI1_DMA_PRIORITY) |
                   CH32_DMA_CR_MINC | CH32_DMA_CR_TEIE;
#endif

#if CH32_WSPI_USE_QSPI2
  wspiObjectInit(&WSPID2);
  WSPID2.qspi    = QSPI2;
  WSPID2.dma     = NULL;
  WSPID2.dmamode = CH32_DMA_CR_PL(CH32_WSPI_QSPI2_DMA_PRIORITY) |
                   CH32_DMA_CR_MINC | CH32_DMA_CR_TEIE;
#endif
}

/**
 * @brief   Configures and activates the WSPI peripheral.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t wspi_lld_start(hal_wspi_driver_c *wspip) {
  uint32_t prescaler = 1U;

  if (wspip->config == NULL) {
    wspip->config = wspi_lld_setcfg(wspip, NULL);
  }

#if CH32_WSPI_USE_QSPI1
  if (&WSPID1 == wspip) {
    wspip->dma = dmaStreamAlloc(CH32_QSPI1_DMA_STREAM,
                                CH32_IRQ_QSPI1_PRIORITY,
                                (ch32_dmaisr_t)wspi_lld_serve_dma_interrupt,
                                (void *)wspip);
    if (wspip->dma == NULL) {
      return HAL_RET_NO_RESOURCE;
    }
    rccEnableQSPI1(true);
    rccResetQSPI1();
    prescaler = CH32_WSPI_QSPI1_PRESCALER_VALUE;
  }
#endif
#if CH32_WSPI_USE_QSPI2
  if (&WSPID2 == wspip) {
    wspip->dma = dmaStreamAlloc(CH32_QSPI2_DMA_STREAM,
                                CH32_IRQ_QSPI2_PRIORITY,
                                (ch32_dmaisr_t)wspi_lld_serve_dma_interrupt,
                                (void *)wspip);
    if (wspip->dma == NULL) {
      return HAL_RET_NO_RESOURCE;
    }
    rccEnableQSPI2(true);
    rccResetQSPI2();
    prescaler = CH32_WSPI_QSPI2_PRESCALER_VALUE;
  }
#endif

  dmaStreamSetPeripheral(wspip->dma, &wspip->qspi->DR);

  wspip->qspi->DCR = __wspi_getfield(wspip, dcr);
  wspip->qspi->CR  = ((prescaler - 1U) << QSPI_CR_PRESCALER_Pos) |
                     QSPI_CR_SIOXEN | QSPI_CR_EN;
  wspip->qspi->FCR = QSPI_FCR_ALL_FLAGS;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the WSPI peripheral.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_stop(hal_wspi_driver_c *wspip) {

  if (wspip->dma != NULL) {
    wspi_lld_abort(wspip);
    wspip->qspi->CR = 0U;
    dmaStreamFree(wspip->dma);
    wspip->dma = NULL;

#if CH32_WSPI_USE_QSPI1
    if (&WSPID1 == wspip) {
      rccDisableQSPI1();
    }
#endif
#if CH32_WSPI_USE_QSPI2
    if (&WSPID2 == wspip) {
      rccDisableQSPI2();
    }
#endif
  }
}

/**
 * @brief   Applies a WSPI configuration.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] config    pointer to the configuration structure
 * @return              The current configuration pointer.
 *
 * @notapi
 */
const hal_wspi_config_t *wspi_lld_setcfg(hal_wspi_driver_c *wspip,
                                         const hal_wspi_config_t *config) {

  if (config == NULL) {
    config = &wspi_default_config;
  }

  /* While stopped the register is written by the start function.*/
  if (wspip->state == HAL_DRV_STATE_READY) {
    wspip->qspi->DCR = config->dcr;
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined WSPI configurations.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_wspi_config_t *wspi_lld_selcfg(hal_wspi_driver_c *wspip,
                                         unsigned cfgnum) {

  if (cfgnum > 0U) {
    return NULL;
  }

  return wspi_lld_setcfg(wspip, NULL);
}

/**
 * @brief   Serves the QSPI interrupt.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_serve_interrupt(hal_wspi_driver_c *wspip) {
  uint32_t sr = wspip->qspi->SR;
  unsigned i = 0U;

  if ((wspip->state != WSPI_STATE_COMMAND) &&
      (wspip->state != WSPI_STATE_SEND) &&
      (wspip->state != WSPI_STATE_RECEIVE)) {
    return;
  }

  if ((sr & QSPI_SR_TEF) != 0U) {
    wspi_lld_abort(wspip);
    _wspi_isr_error_code(wspip);
    return;
  }

  if ((sr & QSPI_SR_TCF) == 0U) {
    return;
  }

  /* The last bytes of a read, up to 32, can still be in the FIFO. A bus error
     stops the DMA, it is left to its own handler.*/
  if (wspip->state == WSPI_STATE_RECEIVE) {
    while (dmaStreamGetTransactionSize(wspip->dma) > 0U) {
      if (((*wspip->dma->intfr >> wspip->dma->shift) &
           CH32_DMA_ISR_TEIF) != 0U) {
        wspip->qspi->CR &= ~QSPI_CR_TCIE;
        return;
      }
      if (++i > QSPI_DRAIN_MAX_READS) {
        wspi_lld_abort(wspip);
        _wspi_isr_error_code(wspip);
        return;
      }
    }
  }

  wspip->qspi->CR &= ~(QSPI_CR_TCIE | QSPI_CR_TEIE | QSPI_CR_DMAEN);
  wspip->qspi->FCR = QSPI_FCR_ALL_FLAGS;
  dmaStreamDisable(wspip->dma);

  /* Notify completion only after DMA and peripheral cleanup.*/
  _wspi_isr_complete_code(wspip);
}

/**
 * @brief   Sends a command without data phase.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 *
 * @notapi
 */
void wspi_lld_command(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp) {

  wspip->qspi->DLR = 0U;
  wspi_lld_start_command(wspip, cmdp, 0U);
}

/**
 * @brief   Sends a command with data over the WSPI bus.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to send
 * @param[in] txbuf     the pointer to the transmit buffer
 *
 * @notapi
 */
void wspi_lld_send(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                   size_t n, const uint8_t *txbuf) {

  wspip->qspi->DLR = n - 1U;
  wspi_lld_start_dma(wspip, n, txbuf, CH32_DMA_CR_DIR_M2P);
  wspi_lld_start_command(wspip, cmdp, 0U);
}

/**
 * @brief   Sends a command then receives data over the WSPI bus.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[in] n         number of bytes to receive
 * @param[out] rxbuf    the pointer to the receive buffer
 *
 * @notapi
 */
void wspi_lld_receive(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                      size_t n, uint8_t *rxbuf) {

  wspip->qspi->DLR = n - 1U;
  wspi_lld_start_dma(wspip, n, rxbuf, CH32_DMA_CR_DIR_P2M);
  wspi_lld_start_command(wspip, cmdp, QSPI_CCR_FMODE_READ);
}

#if (WSPI_SUPPORTS_MEMMAP == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Maps in memory space a WSPI flash device.
 * @note    The chips whose lot number has a fifth digit below 3 cannot run
 *          code from the mapped memory, only read data.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 * @param[in] cmdp      pointer to the command descriptor
 * @param[out] addrp    pointer to the mapped flash base address or @p NULL
 *
 * @notapi
 */
void wspi_lld_map_flash(hal_wspi_driver_c *wspip,
                        const wspi_command_t *cmdp,
                        uint8_t **addrp) {

  wspip->qspi->DLR = 0U;
  wspip->qspi->ABR = cmdp->alt;
  wspip->qspi->CCR = cmdp->cmd | cmdp->cfg |
                     QSPI_CCR_DUMMY_CYCLES(cmdp->dummy) |
                     QSPI_CCR_FMODE_MAPPED;

  if (addrp != NULL) {
#if CH32_WSPI_USE_QSPI1
    if (&WSPID1 == wspip) {
      *addrp = (uint8_t *)CH32_QSPI1_MAPPED_BASE;
    }
#endif
#if CH32_WSPI_USE_QSPI2
    if (&WSPID2 == wspip) {
      *addrp = (uint8_t *)CH32_QSPI2_MAPPED_BASE;
    }
#endif
  }
}

/**
 * @brief   Unmaps from memory space a WSPI flash device.
 *
 * @param[in] wspip     pointer to the @p hal_wspi_driver_c object
 *
 * @notapi
 */
void wspi_lld_unmap_flash(hal_wspi_driver_c *wspip) {

  wspi_lld_abort(wspip);
}
#endif /* WSPI_SUPPORTS_MEMMAP == TRUE */

#endif /* HAL_USE_WSPI */

/** @} */
