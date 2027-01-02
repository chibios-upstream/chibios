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
 * @file    SDIOv1/hal_sdc_lld.h
 * @brief   WCH SDC subsystem low level driver header.
 * @note    The card clock is the clock of the unit divided by 257 at most.
 *          Above 102.8MHz the cards are identified with a clock that is higher
 *          than the 400kHz of the specification, about 780kHz at 200MHz.
 *
 * @addtogroup SDC
 * @{
 */

#ifndef HAL_SDC_LLD_H
#define HAL_SDC_LLD_H

#if HAL_USE_SDC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   SDCD1 driver enable switch.
 * @details If set to @p TRUE the support for SDIO is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH32_SDC_USE_SDIO) || defined(__DOXYGEN__)
#define CH32_SDC_USE_SDIO                   FALSE
#endif

/**
 * @brief   Support for unaligned buffers in the synchronous API.
 * @details The data goes through a 512 bytes buffer, a block at a time.
 */
#if !defined(CH32_SDC_SDIO_UNALIGNED_SUPPORT) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_UNALIGNED_SUPPORT     TRUE
#endif

/**
 * @brief   Write timeout in milliseconds.
 */
#if !defined(CH32_SDC_SDIO_WRITE_TIMEOUT) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_WRITE_TIMEOUT         1000
#endif

/**
 * @brief   Read timeout in milliseconds.
 */
#if !defined(CH32_SDC_SDIO_READ_TIMEOUT) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_READ_TIMEOUT          1000
#endif

/**
 * @brief   Card clock activation delay in milliseconds.
 */
#if !defined(CH32_SDC_SDIO_CLOCK_DELAY) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_CLOCK_DELAY           10
#endif

/**
 * @brief   Card clock power saving mode.
 */
#if !defined(CH32_SDC_SDIO_PWRSAV) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_PWRSAV                TRUE
#endif

/**
 * @brief   Generates the card clock on the falling edge of the unit clock.
 */
#if !defined(CH32_SDC_SDIO_NEGEDGE) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_NEGEDGE               TRUE
#endif

/**
 * @brief   SDIO DMA priority (0..3|lowest..highest).
 */
#if !defined(CH32_SDC_SDIO_DMA_PRIORITY) || defined(__DOXYGEN__)
#define CH32_SDC_SDIO_DMA_PRIORITY          3
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(CH32_HAS_SDIO)
#error "CH32_HAS_SDIO not defined in registry"
#endif

#if CH32_SDC_USE_SDIO && (CH32_HAS_SDIO == FALSE)
#error "SDIO not present in the selected device"
#endif

#if CH32_SDC_USE_SDIO &&                                                    \
    (!defined(CH32_SDIO_CLOCK) || !defined(CH32_SDIO_DMA_STREAM))
#error "CH32_SDIO_xxx attributes not defined in registry"
#endif

#if !CH32_SDC_USE_SDIO
#error "SDC driver activated but no SDIO peripheral assigned"
#endif

#if !CH32_DMA_IS_VALID_PRIORITY(CH32_SDC_SDIO_DMA_PRIORITY)
#error "Invalid DMA priority assigned to SDIO"
#endif

/* The data timer has 32 bits and counts card clocks.*/
#if (CH32_SDC_SDIO_WRITE_TIMEOUT < 1) || (CH32_SDC_SDIO_WRITE_TIMEOUT > 40000)
#error "invalid CH32_SDC_SDIO_WRITE_TIMEOUT value"
#endif
#if (CH32_SDC_SDIO_READ_TIMEOUT < 1) || (CH32_SDC_SDIO_READ_TIMEOUT > 40000)
#error "invalid CH32_SDC_SDIO_READ_TIMEOUT value"
#endif

#if !defined(CH32_DMA_REQUIRED)
#define CH32_DMA_REQUIRED
#endif

/**
 * @brief   Support for unaligned buffers in the synchronous API.
 */
#define SDC_LLD_UNALIGNED_SUPPORT           CH32_SDC_SDIO_UNALIGNED_SUPPORT

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Low level fields of the SDC configuration structure.
 */
#define sdc_lld_config_fields                                               \
  /* No platform-specific configuration fields.*/

/**
 * @brief   Low level fields of the SDC driver structure.
 */
#define sdc_lld_driver_fields                                               \
  /* Block buffer, card registers and unaligned transfers.*/                \
  uint8_t                   *buf;                                           \
  /* Buffer for the internal commands responses.*/                          \
  uint32_t                  *resp;                                          \
  /* Number of blocks of the current transfer.*/                            \
  uint32_t                  transfer_blocks;                                \
  /* DMA stream.*/                                                          \
  const ch32_dma_stream_t   *dma;                                           \
  /* Pointer to the SDIO registers block.*/                                 \
  SDIO_TypeDef              *sdio;                                          \
  /* Clock of the SDIO unit.*/                                              \
  uint32_t                  clkfreq

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  void sdc_lld_init(void);
  msg_t sdc_lld_start(hal_sdc_driver_c *sdcp);
  void sdc_lld_stop(hal_sdc_driver_c *sdcp);
  const hal_sdc_config_t *sdc_lld_setcfg(hal_sdc_driver_c *sdcp,
                                         const hal_sdc_config_t *config);
  const hal_sdc_config_t *sdc_lld_selcfg(hal_sdc_driver_c *sdcp,
                                         unsigned cfgnum);
  void sdc_lld_set_callback(hal_sdc_driver_c *sdcp, drv_cb_t cb);
  void sdc_lld_start_clk(hal_sdc_driver_c *sdcp);
  void sdc_lld_set_data_clk(hal_sdc_driver_c *sdcp, sdcbusclk_t clk);
  void sdc_lld_stop_clk(hal_sdc_driver_c *sdcp);
  void sdc_lld_set_bus_mode(hal_sdc_driver_c *sdcp, sdcbusmode_t mode);
  void sdc_lld_send_cmd_none(hal_sdc_driver_c *sdcp, uint8_t cmd,
                             uint32_t arg);
  bool sdc_lld_send_cmd_short(hal_sdc_driver_c *sdcp, uint8_t cmd,
                              uint32_t arg, uint32_t *resp);
  bool sdc_lld_send_cmd_short_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                                  uint32_t arg, uint32_t *resp);
  bool sdc_lld_send_cmd_long_crc(hal_sdc_driver_c *sdcp, uint8_t cmd,
                                 uint32_t arg, uint32_t *resp);
  bool sdc_lld_read_special(hal_sdc_driver_c *sdcp, uint8_t *buf, size_t bytes,
                            uint8_t cmd, uint32_t arg);
  msg_t sdc_lld_start_read(hal_sdc_driver_c *sdcp, uint32_t startblk,
                           uint8_t *buf, uint32_t blocks);
  msg_t sdc_lld_start_write(hal_sdc_driver_c *sdcp, uint32_t startblk,
                            const uint8_t *buf, uint32_t blocks);
  msg_t sdc_lld_stop_transfer(hal_sdc_driver_c *sdcp);
  bool sdc_lld_sync(hal_sdc_driver_c *sdcp);
  bool sdc_lld_is_card_inserted(hal_sdc_driver_c *sdcp);
  bool sdc_lld_is_write_protected(hal_sdc_driver_c *sdcp);
  void sdc_lld_serve_interrupt(hal_sdc_driver_c *sdcp);

#if CH32_SDC_USE_SDIO || defined(__DOXYGEN__)
  extern hal_sdc_driver_c SDCD1;
#endif
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_SDC */

#endif /* HAL_SDC_LLD_H */

/** @} */
