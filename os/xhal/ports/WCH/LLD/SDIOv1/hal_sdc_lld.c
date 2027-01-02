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
 * @file    SDIOv1/hal_sdc_lld.c
 * @brief   WCH SDC subsystem low level driver source.
 *
 * @addtogroup SDC
 * @{
 */

#include "hal.h"

#if HAL_USE_SDC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define SDIO_ICR_ALL_FLAGS      (SDIO_ICR_CCRCFAILC | SDIO_ICR_DCRCFAILC |  \
                                 SDIO_ICR_CTIMEOUTC | SDIO_ICR_DTIMEOUTC |  \
                                 SDIO_ICR_TXUNDERRC | SDIO_ICR_RXOVERRC |   \
                                 SDIO_ICR_CMDRENDC  | SDIO_ICR_CMDSENTC |   \
                                 SDIO_ICR_DATAENDC  | SDIO_ICR_STBITERRC |  \
                                 SDIO_ICR_DBCKENDC  | SDIO_ICR_SDIOITC |    \
                                 SDIO_ICR_CEATAENDC)

#define SDIO_POWER_ON           (3U << SDIO_POWER_PWRCTRL_Pos)
#define SDIO_CLKCR_WIDBUS_4BIT  (1U << SDIO_CLKCR_WIDBUS_Pos)
#define SDIO_CLKCR_WIDBUS_8BIT  (2U << SDIO_CLKCR_WIDBUS_Pos)
#define SDIO_CLKCR_CLKDIV_MAX   255U
#define SDIO_CMD_RESP_SHORT     (1U << SDIO_CMD_WAITRESP_Pos)
#define SDIO_CMD_RESP_LONG      (3U << SDIO_CMD_WAITRESP_Pos)
#define SDIO_DCTRL_BLOCK_512    (9U << SDIO_DCTRL_DBLOCKSIZE_Pos)

/* Settings that do not depend on the clock frequency.*/
#if CH32_SDC_SDIO_NEGEDGE == TRUE
#define SDIO_CLKCR_COMMON       (SDIO_CLKCR_CLKEN | SDIO_CLKCR_NEGEDGE)
#else
#define SDIO_CLKCR_COMMON       SDIO_CLKCR_CLKEN
#endif

/* The DMA counter has 16 bits and counts words.*/
#define SDIO_MAX_BLOCKS         ((CH32_DMA_MAX_TRANSFER *                   \
                                  sizeof (uint32_t)) / MMCSD_BLOCK_SIZE)

#define MMCSD_BLOCK_SIZE        512U
#define MMCSD_R1_ERROR_MASK     0xFDFFE008U
#define MMCSD_STS_TRAN          4U
#define MMCSD_STS_DATA          5U
#define MMCSD_STS_RCV           6U
#define MMCSD_STS_PRG           7U
#define MMCSD_CMD_SEND_STATUS   13U
#define MMCSD_CMD_STOP_TRANSMISSION 12U
#define MMCSD_CMD_READ_SINGLE_BLOCK 17U
#define MMCSD_CMD_READ_MULTIPLE_BLOCK 18U
#define MMCSD_CMD_WRITE_BLOCK   24U
#define MMCSD_CMD_WRITE_MULTIPLE_BLOCK 25U

#define MMCSD_R1_ERROR(resp)    (((resp) & MMCSD_R1_ERROR_MASK) != 0U)

#define SDIO_STA_ERROR_MASK                                                 \
  (SDIO_STA_CCRCFAIL | SDIO_STA_DCRCFAIL |                                  \
   SDIO_STA_CTIMEOUT | SDIO_STA_DTIMEOUT |                                  \
   SDIO_STA_TXUNDERR | SDIO_STA_RXOVERR |                                   \
   SDIO_STA_STBITERR)

#define SDIO_STA_RESP_MASK                                                  \
  (SDIO_STA_CMDREND | SDIO_STA_CTIMEOUT | SDIO_STA_CCRCFAIL)

/* Limit for a command, in card clocks. The longest one takes about 250: 48
   for the command, 64 for the response to begin and 136 for a long one.*/
#define SDIO_CMD_MAX_CLOCKS     1024U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

#if CH32_SDC_USE_SDIO || defined(__DOXYGEN__)
hal_sdc_driver_c SDCD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

static const hal_sdc_config_t sdc_default_cfg = {
  SDC_MODE_4BIT,
  0U
};

#if CH32_SDC_USE_SDIO || defined(__DOXYGEN__)
static uint32_t sd1_buf[MMCSD_BLOCK_SIZE / sizeof (uint32_t)];
static uint32_t sd1_resp[1];
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Calculates the clock divider field.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] f         maximum card clock frequency in Hz
 * @return              The value of the CLKDIV field.
 */
static uint32_t sdc_lld_clkdiv(hal_sdc_driver_c *sdcp, uint32_t f) {
  const hal_sdc_config_t *config = (const hal_sdc_config_t *)sdcp->config;
  uint32_t div;

  /* The division factor is CLKDIV + 2, the bypass of the divider is not
     used. Low frequencies are limited by the size of the field, see the
     note in the header.*/
  div = config->slowdown + ((sdcp->clkfreq + f - 1U) / f);
  if (div < 2U) {
    div = 2U;
  }
  if (div > SDIO_CLKCR_CLKDIV_MAX + 2U) {
    div = SDIO_CLKCR_CLKDIV_MAX + 2U;
  }

  return div - 2U;
}

/**
 * @brief   Waits for the card to be ready for a transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 * @retval HAL_SUCCESS  if the card is in the transfer state.
 * @retval HAL_FAILED   if the card reported an error, is in an unexpected
 *                      state or is still busy after the write timeout.
 */
static bool sdc_lld_wait_for_transfer_state(hal_sdc_driver_c *sdcp) {
  systime_t start = chVTGetSystemTimeX();
  uint32_t resp[1];
  bool expired;

  while (true) {
    expired = (bool)(chVTTimeElapsedSinceX(start) >
                     TIME_MS2I(CH32_SDC_SDIO_WRITE_TIMEOUT));
    if (sdc_lld_send_cmd_short_crc(sdcp, MMCSD_CMD_SEND_STATUS, sdcp->rca,
                                   resp)) {
      return HAL_FAILED;
    }
    if (MMCSD_R1_ERROR(resp[0])) {
      return HAL_FAILED;
    }
    switch ((resp[0] >> 9U) & 0xFU) {
    case MMCSD_STS_TRAN:
      return HAL_SUCCESS;
    case MMCSD_STS_DATA:
    case MMCSD_STS_RCV:
    case MMCSD_STS_PRG:
      if (expired) {
        sdcp->errors |= SDC_DATA_TIMEOUT;
        return HAL_FAILED;
      }
#if SDC_NICE_WAITING == TRUE
      chThdSleepMilliseconds(1);
#endif
      continue;
    default:
      /* The card should have been initialized so any other state is not
         valid and is reported as an error.*/
      return HAL_FAILED;
    }
  }
}

/**
 * @brief   Converts a time in card clocks, the unit of the data timer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] ms        time in milliseconds
 * @return              The number of card clocks.
 */
static uint32_t sdc_lld_get_timeout(hal_sdc_driver_c *sdcp, uint32_t ms) {
  uint32_t div = (sdcp->sdio->CLKCR & SDIO_CLKCR_CLKDIV_Msk) + 2U;
  return ((sdcp->clkfreq / div) / 1000U) * ms;
}

/**
 * @brief   Adds the errors in a status register value to the driver errors.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] sta       value of the STA register
 */
static void sdc_lld_collect_errors(hal_sdc_driver_c *sdcp, uint32_t sta) {
  uint32_t errors = SDC_NO_ERROR;

  if ((sta & SDIO_STA_CCRCFAIL) != 0U) {
    errors |= SDC_CMD_CRC_ERROR;
  }
  if ((sta & SDIO_STA_DCRCFAIL) != 0U) {
    errors |= SDC_DATA_CRC_ERROR;
  }
  if ((sta & SDIO_STA_CTIMEOUT) != 0U) {
    errors |= SDC_COMMAND_TIMEOUT;
  }
  if ((sta & SDIO_STA_DTIMEOUT) != 0U) {
    errors |= SDC_DATA_TIMEOUT;
  }
  if ((sta & SDIO_STA_TXUNDERR) != 0U) {
    errors |= SDC_TX_UNDERRUN;
  }
  if ((sta & SDIO_STA_RXOVERR) != 0U) {
    errors |= SDC_RX_OVERRUN;
  }
  if ((sta & SDIO_STA_STBITERR) != 0U) {
    errors |= SDC_STARTBIT_ERROR;
  }

  sdcp->errors |= errors;
}

/**
 * @brief   Waits for the end of a command.
 * @details The flags that ended the command are cleared, the other ones are
 *          left alone.
 * @note    With the CMD line low, for example without a pull-up resistor, the
 *          unit does not signal the end of a command with a short response,
 *          not even a timeout. The wait has a limit for this reason, it is
 *          reported as a timeout of the command.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] flags     flags of the STA register that end the command
 * @return              The flags, among @p flags, that ended the command or
 *                      @p SDIO_STA_CTIMEOUT if the limit has been reached.
 */
static uint32_t sdc_lld_wait_command(hal_sdc_driver_c *sdcp, uint32_t flags) {
  rtcnt_t start = chSysGetRealtimeCounterX();
  rtcnt_t limit;
  uint32_t sta;
  bool expired;

  /* The realtime counter and the SDIO unit are both clocked by HCLK.*/
  limit = (rtcnt_t)(((sdcp->sdio->CLKCR & SDIO_CLKCR_CLKDIV_Msk) + 2U) *
                    SDIO_CMD_MAX_CLOCKS);

  do {
    /* The time is checked before the flags, the thread could be preempted
       between the two.*/
    expired = (bool)((rtcnt_t)(chSysGetRealtimeCounterX() - start) > limit);
    sta = sdcp->sdio->STA & flags;
    if (sta != 0U) {
      sdcp->sdio->ICR = sta;
      return sta;
    }
  } while (!expired);

  /* The command is abandoned, the next one can be sent.*/
  sdcp->sdio->CMD = 0U;

  return SDIO_STA_CTIMEOUT;
}

/**
 * @brief   Stops the data path and the DMA stream.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 */
static void sdc_lld_end_data_path(hal_sdc_driver_c *sdcp) {

  sdcp->sdio->MASK  = 0U;
  sdcp->sdio->DCTRL = 0U;
  dmaStreamDisable(sdcp->dma);
}

/**
 * @brief   Returns the card to the transfer state after a failed transfer.
 * @note    The errors of this sequence are not reported. A card that is not
 *          transferring anymore does not respond to the stop command.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] blocks    number of blocks of the transfer
 */
static void sdc_lld_abort_transfer(hal_sdc_driver_c *sdcp, uint32_t blocks) {
  uint32_t errors = sdcp->errors;
  uint32_t resp[1];
  uint32_t state;

  if (blocks > 1U) {
    (void)sdc_lld_send_cmd_short_crc(sdcp, MMCSD_CMD_STOP_TRANSMISSION, 0U,
                                     resp);
  }

  /* The card could have missed the command or still be transferring a single
     block. Reading the status also clears the error bits of the card.*/
  if (!sdc_lld_send_cmd_short_crc(sdcp, MMCSD_CMD_SEND_STATUS, sdcp->rca,
                                  resp)) {
    state = (resp[0] >> 9U) & 0xFU;
    if ((state == MMCSD_STS_DATA) || (state == MMCSD_STS_RCV)) {
      (void)sdc_lld_send_cmd_short_crc(sdcp, MMCSD_CMD_STOP_TRANSMISSION, 0U,
                                       resp);
    }
  }

  sdcp->errors = errors;
}

/**
 * @brief   Prepares the DMA stream for a transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] buf       pointer to the data buffer, word aligned
 * @param[in] bytes     number of bytes, multiple of four
 * @param[in] dir       direction bits of the DMA mode
 */
static void sdc_lld_start_dma(hal_sdc_driver_c *sdcp, const uint8_t *buf,
                              uint32_t bytes, uint32_t dir) {

  dmaStreamSetMemory0(sdcp->dma, buf);
  dmaStreamSetTransactionSize(sdcp->dma, bytes / sizeof (uint32_t));
  dmaStreamSetMode(sdcp->dma, CH32_DMA_CR_PL(CH32_SDC_SDIO_DMA_PRIORITY) |
                              CH32_DMA_CR_PSIZE_WORD |
                              CH32_DMA_CR_MSIZE_WORD |
                              CH32_DMA_CR_MINC | dir);
  dmaStreamEnable(sdcp->dma);
}

/**
 * @brief   Waits for the words still in the FIFO after the end of a read.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 * @retval HAL_SUCCESS  if all the words are in the buffer.
 * @retval HAL_FAILED   if the DMA has been stopped by a bus error.
 */
static bool sdc_lld_drain_dma(hal_sdc_driver_c *sdcp) {
  size_t n;

  /* The FIFO holds 32 words, this is a short time. A bus error in the last
     words stops the DMA without an overrun of the FIFO, the unit does not
     report it. The flag is read last because it can come with the last word.*/
  do {
    n = dmaStreamGetTransactionSize(sdcp->dma);
    if (((*sdcp->dma->intfr >> sdcp->dma->shift) & CH32_DMA_ISR_TEIF) != 0U) {
      sdcp->errors |= SDC_RX_OVERRUN;
      return HAL_FAILED;
    }
  } while (n > 0U);

  return HAL_SUCCESS;
}

/**
 * @brief   Prepares the data path for a polled read.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[out] buf      pointer to the data buffer, word aligned
 * @param[in] bytes     number of bytes, a power of two from 4 to 16384
 * @return              The operation status.
 */
static bool sdc_lld_prepare_read_bytes(hal_sdc_driver_c *sdcp,
                                       uint8_t *buf, uint32_t bytes) {
  uint32_t size = 0U;

  /* Blocks of a power of two, up to 16kB.*/
  while ((1U << size) < bytes) {
    size++;
  }
  chDbgCheck((bytes >= 4U) && ((1U << size) == bytes) && (size <= 14U));

  sdcp->sdio->DTIMER = sdc_lld_get_timeout(sdcp, CH32_SDC_SDIO_READ_TIMEOUT);

  if (sdc_lld_wait_for_transfer_state(sdcp)) {
    return HAL_FAILED;
  }

  sdc_lld_start_dma(sdcp, buf, bytes, CH32_DMA_CR_DIR_P2M);

  /* The transfer is polled, data interrupts are left disabled because the
     ISR would consume the flags being polled.*/
  sdcp->sdio->ICR  = SDIO_ICR_ALL_FLAGS;
  sdcp->sdio->DLEN = bytes;

  sdcp->sdio->DCTRL = SDIO_DCTRL_DTDIR |
                      (size << SDIO_DCTRL_DBLOCKSIZE_Pos) |
                      SDIO_DCTRL_DMAEN |
                      SDIO_DCTRL_DTEN;

  return HAL_SUCCESS;
}

/**
 * @brief   Sends the command that begins a blocks transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block
 * @param[in] blocks    number of blocks
 * @param[in] readop    true for a read
 * @return              The operation status.
 */
static bool sdc_lld_send_transfer_cmd(hal_sdc_driver_c *sdcp,
                                      uint32_t startblk, uint32_t blocks,
                                      bool readop) {
  uint32_t *resp = sdcp->resp;
  uint8_t cmd;

  if (readop) {
    cmd = (blocks > 1U) ? MMCSD_CMD_READ_MULTIPLE_BLOCK :
                          MMCSD_CMD_READ_SINGLE_BLOCK;
  }
  else {
    cmd = (blocks > 1U) ? MMCSD_CMD_WRITE_MULTIPLE_BLOCK :
                          MMCSD_CMD_WRITE_BLOCK;
  }

  /* Standard capacity cards use addresses in bytes.*/
  if ((sdcp->cardmode & SDC_MODE_HIGH_CAPACITY) == 0U) {
    startblk *= MMCSD_BLOCK_SIZE;
  }

  if (sdc_lld_send_cmd_short_crc(sdcp, cmd, startblk, resp) ||
      MMCSD_R1_ERROR(resp[0])) {
    return HAL_FAILED;
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Ends a transfer that could not be started or completed.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] blocks    number of blocks of the transfer
 */
static void sdc_lld_error_cleanup(hal_sdc_driver_c *sdcp,
                                  uint32_t blocks) {
  uint32_t sta = sdcp->sdio->STA;

  sdc_lld_end_data_path(sdcp);
  sdcp->sdio->ICR = SDIO_ICR_ALL_FLAGS;
  sdc_lld_collect_errors(sdcp, sta);
  sdc_lld_abort_transfer(sdcp, blocks);
}

/**
 * @brief   Waits for the end of a polled read.
 * @note    The wait is limited by the data timer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status, on failure the flags are left to
 *                      the error cleanup.
 */
static bool sdc_lld_wait_read_end(hal_sdc_driver_c *sdcp) {
  uint32_t sta;

  while (((sta = sdcp->sdio->STA) &
          (SDIO_STA_DATAEND | SDIO_STA_ERROR_MASK)) == 0U) {
  }

  if (((sta & SDIO_STA_DATAEND) == 0U) ||
      ((sta & SDIO_STA_ERROR_MASK) != 0U)) {
    return HAL_FAILED;
  }

  if (sdc_lld_drain_dma(sdcp)) {
    return HAL_FAILED;
  }
  sdc_lld_end_data_path(sdcp);
  sdcp->sdio->ICR = SDIO_ICR_ALL_FLAGS;

  return HAL_SUCCESS;
}

/**
 * @brief   Starts a blocks transfer, the end is signaled by the interrupt.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block
 * @param[in] buf       pointer to the data buffer, word aligned
 * @param[in] blocks    number of blocks
 * @param[in] readop    true for a read
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS     if the transfer has been started.
 * @retval HAL_RET_INV_ARG     if the buffer is not aligned or if the number of
 *                             blocks exceeds the DMA transfer limit.
 * @retval HAL_RET_HW_FAILURE  if the card is not ready or refused the command.
 */
static msg_t sdc_lld_start_transfer(hal_sdc_driver_c *sdcp, uint32_t startblk,
                                    const uint8_t *buf, uint32_t blocks,
                                    bool readop) {

  if (((((uintptr_t)buf) & 3U) != 0U) || (blocks > SDIO_MAX_BLOCKS)) {
    return HAL_RET_INV_ARG;
  }

  sdcp->sdio->DTIMER = sdc_lld_get_timeout(sdcp, readop ?
                                           CH32_SDC_SDIO_READ_TIMEOUT :
                                           CH32_SDC_SDIO_WRITE_TIMEOUT);

  if (sdc_lld_wait_for_transfer_state(sdcp)) {
    return HAL_RET_HW_FAILURE;
  }

  sdc_lld_start_dma(sdcp, buf, blocks * MMCSD_BLOCK_SIZE,
                    readop ? CH32_DMA_CR_DIR_P2M : CH32_DMA_CR_DIR_M2P);

  sdcp->sdio->ICR  = SDIO_ICR_ALL_FLAGS;
  sdcp->sdio->DLEN = blocks * MMCSD_BLOCK_SIZE;

  /* Written before the start because the ISR uses it.*/
  sdcp->transfer_blocks = blocks;

  if (readop) {
    /* The card can begin to send before the end of its response, the data
       path must be already waiting for it.*/
    sdcp->sdio->DCTRL = SDIO_DCTRL_DTDIR |
                        SDIO_DCTRL_BLOCK_512 |
                        SDIO_DCTRL_DMAEN |
                        SDIO_DCTRL_DTEN;
  }

  if (sdc_lld_send_transfer_cmd(sdcp, startblk, blocks, readop)) {
    sdc_lld_error_cleanup(sdcp, blocks);
    sdcp->transfer_blocks = 0U;
    return HAL_RET_HW_FAILURE;
  }

  if (!readop) {
    sdcp->sdio->DCTRL = SDIO_DCTRL_BLOCK_512 |
                        SDIO_DCTRL_DMAEN |
                        SDIO_DCTRL_DTEN;
  }

  /* Enabled after the command because the ISR clears all the flags, the one
     of the response included. Events already occurred are served now.*/
  sdcp->sdio->MASK = SDIO_MASK_DCRCFAILIE |
                     SDIO_MASK_DTIMEOUTIE |
                     SDIO_MASK_STBITERRIE |
                     SDIO_MASK_TXUNDERRIE |
                     SDIO_MASK_RXOVERRIE |
                     SDIO_MASK_DATAENDIE;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Completes a transfer, from ISR.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The transfer status.
 */
static msg_t sdc_lld_finish_transfer(hal_sdc_driver_c *sdcp) {
  uint32_t sta = sdcp->sdio->STA;
  uint32_t blocks = sdcp->transfer_blocks;
  msg_t msg = HAL_RET_SUCCESS;

  if (((sta & SDIO_STA_DATAEND) == 0U) ||
      ((sta & SDIO_STA_ERROR_MASK) != 0U) ||
      ((sdcp->state == SDC_READING) && sdc_lld_drain_dma(sdcp))) {
    sdc_lld_error_cleanup(sdcp, blocks);
    msg = HAL_RET_HW_FAILURE;
  }
  else {
    sdc_lld_end_data_path(sdcp);
    sdcp->sdio->ICR = SDIO_ICR_ALL_FLAGS;

    if ((blocks > 1U) &&
        sdc_lld_send_cmd_short_crc(sdcp, MMCSD_CMD_STOP_TRANSMISSION, 0U,
                                   sdcp->resp)) {
      sdc_lld_abort_transfer(sdcp, 1U);
      msg = HAL_RET_HW_FAILURE;
    }
  }

  sdcp->transfer_blocks = 0U;
  return msg;
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level SDC driver initialization.
 *
 * @notapi
 */
void sdc_lld_init(void) {

#if CH32_SDC_USE_SDIO
  sdcObjectInit(&SDCD1);
  SDCD1.sdio = SDIO;
  SDCD1.clkfreq = CH32_SDIO_CLOCK;
  SDCD1.resp = sd1_resp;
  SDCD1.transfer_blocks = 0U;
  SDCD1.buf = (uint8_t *)sd1_buf;
#endif
}

/**
 * @brief   Configures and activates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start(hal_sdc_driver_c *sdcp) {
  const hal_sdc_config_t *config;

  config = (const hal_sdc_config_t *)sdcp->config;
  if (config == NULL) {
    config = sdc_lld_selcfg(sdcp, 0U);
    if (config == NULL) {
      config = &sdc_default_cfg;
    }
    sdcp->config = config;
  }

  sdcp->dma = dmaStreamAlloc(CH32_SDIO_DMA_STREAM, CH32_IRQ_SDIO_PRIORITY,
                             NULL, NULL);
  if (sdcp->dma == NULL) {
    return HAL_RET_NO_RESOURCE;
  }
  dmaStreamSetPeripheral(sdcp->dma, &sdcp->sdio->FIFO);

  rccEnableSDIO(true);

  sdcp->sdio->DCTRL  = 0U;
  sdcp->sdio->POWER  = 0U;
  sdcp->sdio->CLKCR  = 0U;
  sdcp->sdio->DTIMER = 0U;
  sdcp->sdio->ICR    = SDIO_ICR_ALL_FLAGS;
  sdcp->transfer_blocks = 0U;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the SDC peripheral.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_stop(hal_sdc_driver_c *sdcp) {

  if (sdcp->state != HAL_DRV_STATE_STOP) {
    sdc_lld_end_data_path(sdcp);
    sdcp->sdio->POWER  = 0U;
    sdcp->sdio->CLKCR  = 0U;
    sdcp->sdio->DTIMER = 0U;
    sdcp->sdio->ICR    = SDIO_ICR_ALL_FLAGS;
    sdcp->transfer_blocks = 0U;

    rccDisableSDIO();

    dmaStreamFree(sdcp->dma);
    sdcp->dma = NULL;
  }
}

/**
 * @brief   SDC configuration.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] config    pointer to the @p hal_sdc_config_t structure
 * @return              A pointer to the current configuration structure.
 *
 * @notapi
 */
const hal_sdc_config_t *sdc_lld_setcfg(hal_sdc_driver_c *sdcp,
                                       const hal_sdc_config_t *config) {
  (void)sdcp;

  if (config == NULL) {
    return sdc_lld_selcfg(sdcp, 0U);
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined SDC configurations.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_sdc_config_t *sdc_lld_selcfg(hal_sdc_driver_c *sdcp,
                                       unsigned cfgnum) {
  (void)sdcp;

#if SDC_USE_CONFIGURATIONS == TRUE
  extern const sdc_configurations_t sdc_configurations;

  if (cfgnum < sdc_configurations.cfgsnum) {
    return &sdc_configurations.cfgs[cfgnum];
  }
#else
  (void)cfgnum;
#endif

  return NULL;
}

/**
 * @brief   Changes the driver callback.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cb        callback function
 *
 * @notapi
 */
void sdc_lld_set_callback(hal_sdc_driver_c *sdcp, drv_cb_t cb) {
  (void)sdcp;
  (void)cb;
}

/**
 * @brief   Starts the card clock at the identification frequency.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_start_clk(hal_sdc_driver_c *sdcp) {

  /* Flags left by an operation before a disconnection.*/
  sdcp->sdio->ICR   = SDIO_ICR_ALL_FLAGS;

  sdcp->sdio->CLKCR = sdc_lld_clkdiv(sdcp, 400000U) | SDIO_CLKCR_COMMON;
  sdcp->sdio->POWER = SDIO_POWER_ON;
  chThdSleep(TIME_MS2I(CH32_SDC_SDIO_CLOCK_DELAY));
}

/**
 * @brief   Sets the card clock for the data transfers.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] clk       the clock mode
 *
 * @notapi
 */
void sdc_lld_set_data_clk(hal_sdc_driver_c *sdcp, sdcbusclk_t clk) {
  uint32_t clkcr;

  clkcr = sdcp->sdio->CLKCR & ~(SDIO_CLKCR_PWRSAV | SDIO_CLKCR_CLKDIV);
#if CH32_SDC_SDIO_PWRSAV == TRUE
  clkcr |= SDIO_CLKCR_PWRSAV;
#endif

  sdcp->sdio->CLKCR = clkcr |
                      sdc_lld_clkdiv(sdcp, clk == SDC_CLK_50MHz ? 50000000U :
                      25000000U);
}

/**
 * @brief   Stops the card clock.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_stop_clk(hal_sdc_driver_c *sdcp) {
  sdcp->sdio->CLKCR = 0U;
  sdcp->sdio->POWER = 0U;
}

/**
 * @brief   Switches the bus width.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] mode      bus mode
 *
 * @notapi
 */
void sdc_lld_set_bus_mode(hal_sdc_driver_c *sdcp, sdcbusmode_t mode) {
  uint32_t clk = sdcp->sdio->CLKCR & ~SDIO_CLKCR_WIDBUS;

  switch (mode) {
  case SDC_MODE_1BIT:
    sdcp->sdio->CLKCR = clk;
    break;
  case SDC_MODE_4BIT:
    sdcp->sdio->CLKCR = clk | SDIO_CLKCR_WIDBUS_4BIT;
    break;
  case SDC_MODE_8BIT:
    sdcp->sdio->CLKCR = clk | SDIO_CLKCR_WIDBUS_8BIT;
    break;
  default:
    break;
  }
}

/**
 * @brief   Sends a command with no response expected.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command
 * @param[in] arg       command argument
 *
 * @notapi
 */
void sdc_lld_send_cmd_none(hal_sdc_driver_c *sdcp, uint8_t cmd, uint32_t arg) {

  sdcp->sdio->ARG = arg;
  sdcp->sdio->CMD = (uint32_t)cmd | SDIO_CMD_CPSMEN;
  (void)sdc_lld_wait_command(sdcp, SDIO_STA_CMDSENT);
}

/**
 * @brief   Sends a command with a short response expected.
 * @note    The CRC of the response is not checked.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command
 * @param[in] arg       command argument
 * @param[out] resp     pointer to the response buffer
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short(hal_sdc_driver_c *sdcp, uint8_t cmd,
                            uint32_t arg, uint32_t *resp) {
  uint32_t sta;

  sdcp->sdio->ARG = arg;
  sdcp->sdio->CMD = (uint32_t)cmd | SDIO_CMD_RESP_SHORT | SDIO_CMD_CPSMEN;
  sta = sdc_lld_wait_command(sdcp, SDIO_STA_RESP_MASK);
  if ((sta & SDIO_STA_CTIMEOUT) != 0U) {
    sdc_lld_collect_errors(sdcp, sta);
    return HAL_FAILED;
  }
  *resp = sdcp->sdio->RESP[0];
  return HAL_SUCCESS;
}

/**
 * @brief   Sends a command with a short response expected and CRC.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command
 * @param[in] arg       command argument
 * @param[out] resp     pointer to the response buffer
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_short_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                                uint32_t arg, uint32_t *resp) {
  uint32_t sta;

  sdcp->sdio->ARG = arg;
  sdcp->sdio->CMD = (uint32_t)cmd | SDIO_CMD_RESP_SHORT | SDIO_CMD_CPSMEN;
  sta = sdc_lld_wait_command(sdcp, SDIO_STA_RESP_MASK);
  if ((sta & (SDIO_STA_CTIMEOUT | SDIO_STA_CCRCFAIL)) != 0U) {
    sdc_lld_collect_errors(sdcp, sta);
    return HAL_FAILED;
  }
  *resp = sdcp->sdio->RESP[0];
  return HAL_SUCCESS;
}

/**
 * @brief   Sends a command with a long response expected and CRC.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] cmd       card command
 * @param[in] arg       command argument
 * @param[out] resp     pointer to the response buffer, four words
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_send_cmd_long_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                               uint32_t arg, uint32_t *resp) {
  uint32_t sta;

  sdcp->sdio->ARG = arg;
  sdcp->sdio->CMD = (uint32_t)cmd | SDIO_CMD_RESP_LONG |
                    SDIO_CMD_CPSMEN;
  sta = sdc_lld_wait_command(sdcp, SDIO_STA_RESP_MASK);
  if ((sta & (SDIO_STA_CTIMEOUT | SDIO_STA_CCRCFAIL)) != 0U) {
    sdc_lld_collect_errors(sdcp, sta);
    return HAL_FAILED;
  }
  resp[0] = sdcp->sdio->RESP[3];
  resp[1] = sdcp->sdio->RESP[2];
  resp[2] = sdcp->sdio->RESP[1];
  resp[3] = sdcp->sdio->RESP[0];

  /* With the CMD line low the unit receives zeros, whose CRC is valid. The
     registers of a card are never zero.*/
  if ((resp[0] | resp[1] | resp[2] | resp[3]) == 0U) {
    sdcp->errors |= SDC_COMMAND_TIMEOUT;
    return HAL_FAILED;
  }

  return HAL_SUCCESS;
}

/**
 * @brief   Reads special registers using the data bus.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[out] buf      pointer to the read buffer, word aligned
 * @param[in] bytes     number of bytes, a power of two from 4 to 16384
 * @param[in] cmd       card command
 * @param[in] arg       command argument
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_read_special(hal_sdc_driver_c *sdcp, uint8_t *buf, size_t bytes,
                          uint8_t cmd, uint32_t arg) {

  if (sdc_lld_prepare_read_bytes(sdcp, buf, bytes)) {
    goto error;
  }

  if (sdc_lld_send_cmd_short_crc(sdcp, cmd, arg, sdcp->resp) ||
      MMCSD_R1_ERROR(sdcp->resp[0])) {
    goto error;
  }

  if (sdc_lld_wait_read_end(sdcp)) {
    goto error;
  }

  return HAL_SUCCESS;

error:
  sdc_lld_error_cleanup(sdcp, 1U);
  return HAL_FAILED;
}

/**
 * @brief   Starts a blocks read.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block to read
 * @param[out] buf      pointer to the read buffer, word aligned
 * @param[in] blocks    number of blocks to read
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start_read(hal_sdc_driver_c *sdcp, uint32_t startblk,
                         uint8_t *buf, uint32_t blocks) {
  return sdc_lld_start_transfer(sdcp, startblk, buf, blocks, true);
}

/**
 * @brief   Starts a blocks write.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @param[in] startblk  first block to write
 * @param[in] buf       pointer to the write buffer, word aligned
 * @param[in] blocks    number of blocks to write
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_start_write(hal_sdc_driver_c *sdcp, uint32_t startblk,
                          const uint8_t *buf, uint32_t blocks) {
  return sdc_lld_start_transfer(sdcp, startblk, buf, blocks, false);
}

/**
 * @brief   Stops the ongoing transfer.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t sdc_lld_stop_transfer(hal_sdc_driver_c *sdcp) {

  sdc_lld_end_data_path(sdcp);
  sdcp->sdio->ICR = SDIO_ICR_ALL_FLAGS;
  sdc_lld_abort_transfer(sdcp, sdcp->transfer_blocks);
  sdcp->transfer_blocks = 0U;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Waits for the card to complete the pending operations.
 * @note    There is nothing to do, each operation first waits for the card.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
bool sdc_lld_sync(hal_sdc_driver_c *sdcp) {
  (void)sdcp;
  return HAL_SUCCESS;
}

/**
 * @brief   SDIO interrupt handler.
 *
 * @param[in] sdcp      pointer to the @p hal_sdc_driver_c object
 *
 * @notapi
 */
void sdc_lld_serve_interrupt(hal_sdc_driver_c *sdcp) {
  msg_t msg;

  chSysLockFromISR();
  if ((sdcp->state == SDC_READING) || (sdcp->state == SDC_WRITING)) {
    msg = sdc_lld_finish_transfer(sdcp);
    if (msg == HAL_RET_SUCCESS) {
      _sdc_isr_complete_code_i(sdcp);
    }
    else {
      _sdc_isr_error_code_i(sdcp);
    }
  }
  else {
    /* No transfer running, for example while stopping: the sources are
       disabled and the flags are left to the polled operations.*/
    sdcp->sdio->MASK = 0U;
  }
  chSysUnlockFromISR();
}

#endif /* HAL_USE_SDC */

/** @} */
