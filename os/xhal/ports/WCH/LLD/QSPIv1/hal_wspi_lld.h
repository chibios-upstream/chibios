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
 * @file    QSPIv1/hal_wspi_lld.h
 * @brief   WCH WSPI subsystem low level driver header.
 *
 * @addtogroup WSPI
 * @{
 */

#ifndef HAL_WSPI_LLD_H
#define HAL_WSPI_LLD_H

#if HAL_USE_WSPI || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    WSPI implementation capabilities
 * @{
 */
#define WSPI_SUPPORTS_MEMMAP                TRUE
#define WSPI_LLD_SUPPORTS_STATUS_POLL       FALSE
#define WSPI_DEFAULT_CFG_MASKS              FALSE
/** @} */

/**
 * @name    Transfer options
 * @{
 */
#define WSPI_CFG_CMD_MODE_MASK              (3U << 8)
#define WSPI_CFG_CMD_MODE_NONE              (0U << 8)
#define WSPI_CFG_CMD_MODE_ONE_LINE          (1U << 8)
#define WSPI_CFG_CMD_MODE_TWO_LINES         (2U << 8)
#define WSPI_CFG_CMD_MODE_FOUR_LINES        (3U << 8)
#define WSPI_CFG_CMD_MODE_EIGHT_LINES       0U

#define WSPI_CFG_CMD_DTR                    (1U << 31)

#define WSPI_CFG_CMD_SIZE_MASK              0U
#define WSPI_CFG_CMD_SIZE_8                 0U
#define WSPI_CFG_CMD_SIZE_16                0U
#define WSPI_CFG_CMD_SIZE_24                0U
#define WSPI_CFG_CMD_SIZE_32                0U

#define WSPI_CFG_ADDR_MODE_MASK             (3U << 10)
#define WSPI_CFG_ADDR_MODE_NONE             (0U << 10)
#define WSPI_CFG_ADDR_MODE_ONE_LINE         (1U << 10)
#define WSPI_CFG_ADDR_MODE_TWO_LINES        (2U << 10)
#define WSPI_CFG_ADDR_MODE_FOUR_LINES       (3U << 10)
#define WSPI_CFG_ADDR_MODE_EIGHT_LINES      0U

#define WSPI_CFG_ADDR_DTR                   (1U << 31)

#define WSPI_CFG_ADDR_SIZE_MASK             (3U << 12)
#define WSPI_CFG_ADDR_SIZE_8                (0U << 12)
#define WSPI_CFG_ADDR_SIZE_16               (1U << 12)
#define WSPI_CFG_ADDR_SIZE_24               (2U << 12)
#define WSPI_CFG_ADDR_SIZE_32               (3U << 12)

#define WSPI_CFG_ALT_MODE_MASK              (3U << 14)
#define WSPI_CFG_ALT_MODE_NONE              (0U << 14)
#define WSPI_CFG_ALT_MODE_ONE_LINE          (1U << 14)
#define WSPI_CFG_ALT_MODE_TWO_LINES         (2U << 14)
#define WSPI_CFG_ALT_MODE_FOUR_LINES        (3U << 14)
#define WSPI_CFG_ALT_MODE_EIGHT_LINES       0U

#define WSPI_CFG_ALT_DTR                    (1U << 31)

#define WSPI_CFG_ALT_SIZE_MASK              (3U << 16)
#define WSPI_CFG_ALT_SIZE_8                 (0U << 16)
#define WSPI_CFG_ALT_SIZE_16                (1U << 16)
#define WSPI_CFG_ALT_SIZE_24                (2U << 16)
#define WSPI_CFG_ALT_SIZE_32                (3U << 16)

#define WSPI_CFG_DATA_MODE_MASK             (3U << 24)
#define WSPI_CFG_DATA_MODE_NONE             (0U << 24)
#define WSPI_CFG_DATA_MODE_ONE_LINE         (1U << 24)
#define WSPI_CFG_DATA_MODE_TWO_LINES        (2U << 24)
#define WSPI_CFG_DATA_MODE_FOUR_LINES       (3U << 24)
#define WSPI_CFG_DATA_MODE_EIGHT_LINES      0U

#define WSPI_CFG_DATA_DTR                   (1U << 31)

#define WSPI_CFG_DQS_ENABLE                 0U

#define WSPI_CFG_SIOO                       (1U << 28)

#define WSPI_CFG_ALL_DTR                    (WSPI_CFG_CMD_DTR   |           \
                                             WSPI_CFG_ADDR_DTR  |           \
                                             WSPI_CFG_ALT_DTR   |           \
                                             WSPI_CFG_DATA_DTR)
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    WCH WSPI configuration options
 * @{
 */
/**
 * @brief   WSPID1 driver enable switch.
 * @details If set to @p TRUE the support for QSPI1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH32_WSPI_USE_QSPI1) || defined(__DOXYGEN__)
#define CH32_WSPI_USE_QSPI1                 FALSE
#endif

/**
 * @brief   WSPID2 driver enable switch.
 * @details If set to @p TRUE the support for QSPI2 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH32_WSPI_USE_QSPI2) || defined(__DOXYGEN__)
#define CH32_WSPI_USE_QSPI2                 FALSE
#endif

/**
 * @brief   QSPI1 prescaler, the clock is HCLK divided by this value, 1..256.
 */
#if !defined(CH32_WSPI_QSPI1_PRESCALER_VALUE) || defined(__DOXYGEN__)
#define CH32_WSPI_QSPI1_PRESCALER_VALUE     4
#endif

/**
 * @brief   QSPI2 prescaler, the clock is HCLK divided by this value, 1..256.
 */
#if !defined(CH32_WSPI_QSPI2_PRESCALER_VALUE) || defined(__DOXYGEN__)
#define CH32_WSPI_QSPI2_PRESCALER_VALUE     4
#endif

/**
 * @brief   QSPI1 DMA priority (0..3|lowest..highest).
 */
#if !defined(CH32_WSPI_QSPI1_DMA_PRIORITY) || defined(__DOXYGEN__)
#define CH32_WSPI_QSPI1_DMA_PRIORITY        1
#endif

/**
 * @brief   QSPI2 DMA priority (0..3|lowest..highest).
 */
#if !defined(CH32_WSPI_QSPI2_DMA_PRIORITY) || defined(__DOXYGEN__)
#define CH32_WSPI_QSPI2_DMA_PRIORITY        1
#endif

/**
 * @brief   Value of the DCR register in the default configuration.
 * @details Flash size of 16MB, chip select high for 8 clocks, mode 0.
 */
#if !defined(CH32_WSPI_DEFAULT_DCR) || defined(__DOXYGEN__)
#define CH32_WSPI_DEFAULT_DCR               ((23U << QSPI_DCR_FSIZE_Pos) |  \
                                             (7U << QSPI_DCR_CSHT_Pos))
#endif

/**
 * @brief   WSPI DMA error hook.
 * @note    The default action for DMA errors is a system halt because DMA
 *          error can only happen because programming errors.
 */
#if !defined(CH32_WSPI_DMA_ERROR_HOOK) || defined(__DOXYGEN__)
#define CH32_WSPI_DMA_ERROR_HOOK(wspip)     chSysHalt("DMA failure")
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/* Registry checks.*/
#if !defined(CH32_HAS_QSPI1) || !defined(CH32_HAS_QSPI2)
#error "CH32_HAS_QSPIx not defined in registry"
#endif

#if CH32_WSPI_USE_QSPI1 && !CH32_HAS_QSPI1
#error "QSPI1 not present in the selected device"
#endif

#if CH32_WSPI_USE_QSPI2 && !CH32_HAS_QSPI2
#error "QSPI2 not present in the selected device"
#endif

#if !CH32_WSPI_USE_QSPI1 && !CH32_WSPI_USE_QSPI2
#error "WSPI driver activated but no QSPI peripheral assigned"
#endif

#if CH32_WSPI_USE_QSPI1
#if !defined(CH32_QSPI1_CLOCK) || !defined(CH32_QSPI1_DMA_STREAM) ||          \
    !defined(CH32_QSPI1_MAPPED_BASE)
#error "CH32_QSPI1_xxx attributes not defined in registry"
#endif
#if !CH32_DMA_IS_VALID_PRIORITY(CH32_WSPI_QSPI1_DMA_PRIORITY)
#error "Invalid DMA priority assigned to QSPI1"
#endif
#if (CH32_WSPI_QSPI1_PRESCALER_VALUE < 1) ||                                \
    (CH32_WSPI_QSPI1_PRESCALER_VALUE > 256)
#error "CH32_WSPI_QSPI1_PRESCALER_VALUE not within 1..256"
#endif
#if (CH32_QSPI1_CLOCK / CH32_WSPI_QSPI1_PRESCALER_VALUE) > CH32_QSPI_SCK_MAX
#error "QSPI1 clock above maximum rated frequency (CH32_QSPI_SCK_MAX)"
#endif
#endif

#if CH32_WSPI_USE_QSPI2
#if !defined(CH32_QSPI2_CLOCK) || !defined(CH32_QSPI2_DMA_STREAM) ||          \
    !defined(CH32_QSPI2_MAPPED_BASE)
#error "CH32_QSPI2_xxx attributes not defined in registry"
#endif
#if !CH32_DMA_IS_VALID_PRIORITY(CH32_WSPI_QSPI2_DMA_PRIORITY)
#error "Invalid DMA priority assigned to QSPI2"
#endif
#if (CH32_WSPI_QSPI2_PRESCALER_VALUE < 1) ||                                \
    (CH32_WSPI_QSPI2_PRESCALER_VALUE > 256)
#error "CH32_WSPI_QSPI2_PRESCALER_VALUE not within 1..256"
#endif
#if (CH32_QSPI2_CLOCK / CH32_WSPI_QSPI2_PRESCALER_VALUE) > CH32_QSPI_SCK_MAX
#error "QSPI2 clock above maximum rated frequency (CH32_QSPI_SCK_MAX)"
#endif
#endif

#if !defined(CH32_DMA_REQUIRED)
#define CH32_DMA_REQUIRED
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Low level fields of the WSPI configuration structure.
 */
#define wspi_lld_config_fields                                              \
  /* DCR register initialization data.*/                                    \
  uint32_t                  dcr

/**
 * @brief   Low level fields of the WSPI driver structure.
 */
#define wspi_lld_driver_fields                                              \
  /* Pointer to the QSPIx registers block.*/                                \
  QSPI_TypeDef              *qspi;                                          \
  /* DMA stream.*/                                                          \
  const ch32_dma_stream_t   *dma;                                           \
  /* DMA mode bit mask.*/                                                   \
  uint32_t                  dmamode

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH32_WSPI_USE_QSPI1 && !defined(__DOXYGEN__)
extern hal_wspi_driver_c WSPID1;
#endif

#if CH32_WSPI_USE_QSPI2 && !defined(__DOXYGEN__)
extern hal_wspi_driver_c WSPID2;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void wspi_lld_init(void);
  msg_t wspi_lld_start(hal_wspi_driver_c *wspip);
  void wspi_lld_stop(hal_wspi_driver_c *wspip);
  const hal_wspi_config_t *wspi_lld_setcfg(hal_wspi_driver_c *wspip,
                                           const hal_wspi_config_t *config);
  const hal_wspi_config_t *wspi_lld_selcfg(hal_wspi_driver_c *wspip,
                                           unsigned cfgnum);
  void wspi_lld_command(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp);
  void wspi_lld_send(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                     size_t n, const uint8_t *txbuf);
  void wspi_lld_receive(hal_wspi_driver_c *wspip, const wspi_command_t *cmdp,
                        size_t n, uint8_t *rxbuf);
#if WSPI_SUPPORTS_MEMMAP == TRUE
  void wspi_lld_map_flash(hal_wspi_driver_c *wspip,
                          const wspi_command_t *cmdp,
                          uint8_t **addrp);
  void wspi_lld_unmap_flash(hal_wspi_driver_c *wspip);
#endif
  void wspi_lld_serve_interrupt(hal_wspi_driver_c *wspip);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_WSPI */

#endif /* HAL_WSPI_LLD_H */

/** @} */
