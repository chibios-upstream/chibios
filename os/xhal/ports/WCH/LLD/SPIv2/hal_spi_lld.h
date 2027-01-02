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
 * @file    SPIv2/hal_spi_lld.h
 * @brief   CH5xx SPI subsystem low level driver header.
 * @note    The unit sends or receives through its FIFO, one direction at a
 *          time. Sending and receiving use its DMA, an exchange is done by
 *          the CPU byte by byte.
 *
 * @addtogroup HAL_SPI
 * @{
 */

#ifndef HAL_SPI_LLD_H
#define HAL_SPI_LLD_H

#if HAL_USE_SPI || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Circular mode support flag.
 */
#define SPI_SUPPORTS_CIRCULAR               FALSE

/**
 * @brief   Slave mode support flag.
 */
#define SPI_SUPPORTS_SLAVE_MODE             FALSE

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   SPID0 driver enable switch.
 * @details If set to @p TRUE the support for SPID0 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_SPI_USE_SPI0) || defined(__DOXYGEN__)
#define CH5_SPI_USE_SPI0                    FALSE
#endif

/**
 * @brief   SPI0 interrupt priority level setting.
 * @note    The default is 5.
 */
#if !defined(CH5_IRQ_SPI0_PRIORITY) || defined(__DOXYGEN__)
#define CH5_IRQ_SPI0_PRIORITY               5
#endif

/**
 * @brief   Bytes that an exchange handles in one interrupt.
 * @details A byte takes less time than an interrupt, so the interrupt service
 *          waits for the following bytes. This is the limit with a clock
 *          divider of up to 8, it is lower with slower clocks.
 * @note    The default is 16.
 */
#if !defined(CH5_SPI_EXCHANGE_BURST) || defined(__DOXYGEN__)
#define CH5_SPI_EXCHANGE_BURST              16U
#endif

/**
 * @brief   Chip select line of the default configuration.
 * @note    The default is the SCS pad of the unit.
 */
#if !defined(CH5_SPI_DEFAULT_LINE) || defined(__DOXYGEN__)
#define CH5_SPI_DEFAULT_LINE                PAL_LINE(GPIOA, CH5_SPI0_SCS_PAD)
#endif

/**
 * @brief   Clock divider of the default configuration.
 */
#if !defined(CH5_SPI_DEFAULT_DIVIDER) || defined(__DOXYGEN__)
#define CH5_SPI_DEFAULT_DIVIDER             128U
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/**
 * @brief   Default configuration, mode 0, most significant bit first.
 */
#define SPI_DEFAULT_CONFIGURATION                                           \
{                                                                           \
  .mode             = SPI_MODE_FSIZE_8,                                     \
  .ssline           = CH5_SPI_DEFAULT_LINE,                                 \
  .divider          = CH5_SPI_DEFAULT_DIVIDER,                              \
  .ctrl_mod         = 0U,                                                   \
  .ctrl_cfg         = 0U                                                    \
}

#if HAL_USE_PAL != TRUE
#error "HAL_USE_SPI requires HAL_USE_PAL"
#endif

#if !CH5_SPI_USE_SPI0
#error "SPI driver activated but no SPI peripheral assigned"
#endif

#if CH5_SPI_USE_SPI0 && !CH5_HAS_SPI0
#error "SPI0 not present in the selected device"
#endif

#if CH5_SPI_USE_SPI0 &&                                                     \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH5_IRQ_SPI0_PRIORITY)
#error "invalid CH5_IRQ_SPI0_PRIORITY"
#endif

#if (CH5_SPI_EXCHANGE_BURST < 1) || (CH5_SPI_EXCHANGE_BURST > 255)
#error "invalid CH5_SPI_EXCHANGE_BURST"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of the transfer in progress.
 */
typedef enum {
  CH5_SPI_OP_IGNORE = 0,
  CH5_SPI_OP_EXCHANGE = 1,
  CH5_SPI_OP_SEND = 2,
  CH5_SPI_OP_SEND_FIFO = 3,
  CH5_SPI_OP_RECEIVE = 4
} ch5_spi_op_t;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Fields of the configuration structure on the CH587W only.
 */
#if (CH5_SPI_TYPE == 587U) || defined(__DOXYGEN__)
#define spi_lld_config_fields_587                                           \
  /* CTRL_MOD2 initialization data, CH5_SPI_SCK_INVERT makes mode 2 of SPI  \
     mode 0 and mode 1 of SPI mode 3.*/                                     \
  uint16_t                  ctrl_mod2;
#else
#define spi_lld_config_fields_587
#endif

/**
 * @brief   Low level fields of the SPI configuration structure.
 */
#define spi_lld_config_fields                                               \
  spi_lld_config_fields_587                                                 \
  /* The chip select line.*/                                                \
  ioline_t                  ssline;                                         \
  /* Clock divider, 2 to 254, SCK is HCLK divided by it.*/                  \
  uint8_t                   divider;                                        \
  /* CTRL_MOD initialization data, CH5_SPI_SCK_MODE3 for SPI mode 3.*/      \
  uint8_t                   ctrl_mod;                                       \
  /* CTRL_CFG initialization data, CH5_SPI_LSB_FIRST and                    \
     CH5_SPI_INPUT_DELAY.*/                                                 \
  uint8_t                   ctrl_cfg

/**
 * @brief   Low level fields of the SPI driver structure.
 */
#define spi_lld_driver_fields                                               \
  /* Pointer to the SPI registers block.*/                                  \
  CH5_SPI_TypeDef          *spi;                                            \
  /* Transfer in progress.*/                                                \
  ch5_spi_op_t              op;                                             \
  /* Next byte to be sent, in an exchange the one that is being sent.*/     \
  const uint8_t            *txptr;                                          \
  /* Next byte to be received.*/                                            \
  uint8_t                  *rxptr;                                          \
  /* Bytes that the unit has not been told about.*/                         \
  size_t                    left;                                           \
  /* Bytes of the current count to be written in the FIFO or, in an          \
     exchange, to be received.*/                                            \
  size_t                    fill;                                           \
  /* Takes the ignored bytes.*/                                             \
  uint32_t                  sink

/**
 * @brief   Asserts the slave select signal and prepares for transfers.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 *
 * @notapi
 */
#define spi_lld_select(spip) palClearLine(__spi_getfield(spip, ssline))

/**
 * @brief   Deasserts the slave select signal.
 *
 * @param[in] spip      pointer to the @p hal_spi_driver_c object
 *
 * @notapi
 */
#define spi_lld_unselect(spip) palSetLine(__spi_getfield(spip, ssline))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_SPI_USE_SPI0 && !defined(__DOXYGEN__)
extern hal_spi_driver_c SPID0;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void spi_lld_init(void);
  msg_t spi_lld_start(hal_spi_driver_c *spip);
  void spi_lld_stop(hal_spi_driver_c *spip);
  const hal_spi_config_t *spi_lld_setcfg(hal_spi_driver_c *spip,
                                         const hal_spi_config_t *config);
  const hal_spi_config_t *spi_lld_selcfg(hal_spi_driver_c *spip,
                                         unsigned cfgnum);
  msg_t spi_lld_ignore(hal_spi_driver_c *spip, size_t n);
  msg_t spi_lld_exchange(hal_spi_driver_c *spip, size_t n,
                         const void *txbuf, void *rxbuf);
  msg_t spi_lld_send(hal_spi_driver_c *spip, size_t n, const void *txbuf);
  msg_t spi_lld_receive(hal_spi_driver_c *spip, size_t n, void *rxbuf);
  msg_t spi_lld_stop_transfer(hal_spi_driver_c *spip, size_t *sizep);
  void spi_lld_serve_interrupt(hal_spi_driver_c *spip);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_SPI */

#endif /* HAL_SPI_LLD_H */

/** @} */
