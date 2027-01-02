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
 * @file    ADCv2/hal_adc_lld.h
 * @brief   CH5xx ADC subsystem low level driver header.
 *
 * @addtogroup HAL_ADC
 * @{
 */

#ifndef HAL_ADC_LLD_H
#define HAL_ADC_LLD_H

#if HAL_USE_ADC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Available analog channels
 * @note    Not all the inputs are bonded out in all the packages.
 * @{
 */
#define ADC_CHANNEL_IN0         0U  /**< @brief External analog input 0.    */
#define ADC_CHANNEL_IN1         1U  /**< @brief External analog input 1.    */
#define ADC_CHANNEL_IN2         2U  /**< @brief External analog input 2.    */
#define ADC_CHANNEL_IN3         3U  /**< @brief External analog input 3.    */
#define ADC_CHANNEL_IN4         4U  /**< @brief External analog input 4.    */
#define ADC_CHANNEL_IN5         5U  /**< @brief External analog input 5.    */
#define ADC_CHANNEL_IN8         8U  /**< @brief External analog input 8.    */
#define ADC_CHANNEL_IN9         9U  /**< @brief External analog input 9.    */
#define ADC_CHANNEL_IN10        10U /**< @brief External analog input 10.   */
#define ADC_CHANNEL_IN11        11U /**< @brief External analog input 11.   */
#define ADC_CHANNEL_IN12        12U /**< @brief External analog input 12.   */
#define ADC_CHANNEL_IN13        13U /**< @brief External analog input 13.   */
#define ADC_CHANNEL_VBAT        14U /**< @brief Supply voltage.             */
#define ADC_CHANNEL_SENSOR      15U /**< @brief Internal temperature
                                         sensor.                            */
/** @} */

/**
 * @name    Clock selections, for the field @p cfg of a conversion group
 * @note    A conversion takes 18 clock cycles.
 * @{
 */
#define ADC_CFG_CLK_3M2         (0U << 6)   /**< @brief 3.2 MHz clock.      */
#define ADC_CFG_CLK_8M          (1U << 6)   /**< @brief 8 MHz clock.        */
#define ADC_CFG_CLK_5M33        (2U << 6)   /**< @brief 5.33 MHz clock.     */
#define ADC_CFG_CLK_4M          (3U << 6)   /**< @brief 4 MHz clock.        */
/** @} */

/**
 * @name    Gain selections, for the field @p cfg of a conversion group
 * @note    @p CH5_ADC_GAIN2 in the field @p convert adds a second stage, it
 *          needs the input buffer.
 * @{
 */
#define ADC_CFG_GAIN_1_4        (0U << 4)   /**< @brief Gain 1/4, -12 dB.   */
#define ADC_CFG_GAIN_1_2        (1U << 4)   /**< @brief Gain 1/2, -6 dB.    */
#define ADC_CFG_GAIN_1          (2U << 4)   /**< @brief Gain 1, 0 dB.       */
#define ADC_CFG_GAIN_2          (3U << 4)   /**< @brief Gain 2, 6 dB.       */
/** @} */

/**
 * @brief   Settings of the temperature sensor, for the field @p cfg.
 * @note    To be combined with a clock selection.
 */
#define ADC_CFG_SENSOR          (CH5_ADC_DIFF_EN | ADC_CFG_GAIN_2)

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   ADCD1 driver enable switch.
 * @details If set to @p TRUE the support for ADCD1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_ADC_USE_ADC1) || defined(__DOXYGEN__)
#define CH5_ADC_USE_ADC1                    FALSE
#endif

/**
 * @brief   ADC interrupt priority level setting.
 * @note    The default is 5.
 */
#if !defined(CH5_IRQ_ADC1_PRIORITY) || defined(__DOXYGEN__)
#define CH5_IRQ_ADC1_PRIORITY               5
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !CH5_ADC_USE_ADC1
#error "ADC driver activated but no ADC peripheral assigned"
#endif

#if CH5_ADC_USE_ADC1 && !CH5_HAS_ADC1
#error "ADC1 not present in the selected device"
#endif

#if CH5_ADC_USE_ADC1 &&                                                     \
    !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH5_IRQ_ADC1_PRIORITY)
#error "invalid CH5_IRQ_ADC1_PRIORITY"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   ADC sample data type.
 */
typedef uint16_t adcsample_t;

/**
 * @brief   Channels number in a conversion group.
 */
typedef uint16_t adc_channels_num_t;

/**
 * @brief   Type of an ADC error mask.
 * @note    The unit does not report errors.
 */
typedef uint32_t adcerror_t;

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the ADC driver structure.
 */
#define adc_lld_driver_fields                                               \
  /* Pointer to the ADC registers block.*/                                  \
  CH5_ADC_TypeDef           *adc;                                           \
  /* Scan settings of the conversion in progress.*/                         \
  uint32_t                  scan;                                           \
  /* DMA address of the second half of a circular buffer, zero if there is  \
     no half buffer event.*/                                                \
  uint32_t                  half

/**
 * @brief   Low level fields of the ADC configuration structure.
 */
#define adc_lld_config_fields                                               \
  /* Enables the temperature sensor.*/                                      \
  bool                      sensor

/**
 * @brief   Low level fields of the ADC configuration group structure.
 */
#define adc_lld_configuration_group_fields                                  \
  /* ADC CFG register initialization data, a clock, a gain,                 \
     CH5_ADC_BUF_EN for the input buffer, CH5_ADC_DIFF_EN for differential  \
     inputs or CH5_ADC_OFFSET_TEST.*/                                       \
  uint8_t                   cfg;                                            \
  /* ADC CONVERT register initialization data, zero or CH5_ADC_GAIN2.*/     \
  uint8_t                   convert;                                        \
  /* Time between the starts of two sequences in units of 16 HCLK cycles,   \
     up to 256, it must be longer than the conversions of a sequence. Zero  \
     is for conversions without pauses.*/                                   \
  uint16_t                  interval;                                       \
  /* The first @p num_channels elements are the sequence of channels.*/     \
  uint8_t                   channels[CH5_ADC_MAX_CHANNELS]

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_ADC_USE_ADC1 && !defined(__DOXYGEN__)
extern hal_adc_driver_c ADCD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void adc_lld_init(void);
  msg_t adc_lld_start(hal_adc_driver_c *adcp);
  void adc_lld_stop(hal_adc_driver_c *adcp);
  const hal_adc_config_t *adc_lld_setcfg(hal_adc_driver_c *adcp,
                                         const hal_adc_config_t *config);
  const hal_adc_config_t *adc_lld_selcfg(hal_adc_driver_c *adcp,
                                         unsigned cfgnum);
  void adc_lld_set_callback(hal_adc_driver_c *adcp, drv_cb_t cb);
  msg_t adc_lld_start_conversion(hal_adc_driver_c *adcp, unsigned grpnum,
                                 adcsample_t *samples, size_t depth);
  void adc_lld_stop_conversion(hal_adc_driver_c *adcp);
  void adc_lld_serve_interrupt(hal_adc_driver_c *adcp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_ADC */

#endif /* HAL_ADC_LLD_H */

/** @} */
