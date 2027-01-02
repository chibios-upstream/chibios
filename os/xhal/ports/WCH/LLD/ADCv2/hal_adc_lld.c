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
 * @file    ADCv2/hal_adc_lld.c
 * @brief   CH5xx ADC subsystem low level driver source.
 *
 * @addtogroup HAL_ADC
 * @{
 */

#include "hal.h"

#if HAL_USE_ADC || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* The DMA address registers hold offsets into the SRAM, which is at this
   address.*/
#define ADC_SRAM_BASE               0x20000000U

/* Settings that the application can select.*/
#define ADC_CFG_USER                ((uint8_t)~CH5_ADC_POWER_ON)
#if CH5_ADC_TYPE == 587U
#define ADC_CONVERT_USER            CH5_ADC_TIME_MASK
#else
#define ADC_CONVERT_USER            CH5_ADC_GAIN2
#endif

/* DMA control while no conversion is active. A conversion that ends while it is
   being stopped sets its flag, which causes interrupts if no interrupt is
   enabled or if it is the enabled one.*/
#define ADC_CTRL_DMA_IDLE           CH5_ADC_IE_DMA_END

/* All the flags of the DMA. The one of a conversion is also the request of
   the DMA.*/
#define ADC_DMA_IF_ALL              (CH5_ADC_IF_DMA_END | CH5_ADC_IF_END)

/* The interrupts before the half of a circular buffer are frequent and the
   flash is slow, the code for them is in SRAM.*/
#define ADC_RAM                     __attribute__((section(".ramtext")))

/* Longest interval between the sequences.*/
#define ADC_MAX_INTERVAL            256U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/** @brief ADC1 driver identifier.*/
#if CH5_ADC_USE_ADC1 || defined(__DOXYGEN__)
hal_adc_driver_c ADCD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Type of the DMA address registers.
 */
#if CH5_ADC_TYPE == 587U
typedef uint32_t adcdma_t;
#else
typedef uint16_t adcdma_t;
#endif

#if (ADC_USE_CONFIGURATIONS != TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Driver default configuration.
 */
static const hal_adc_config_t adc_default_config = {
  .sensor       = false
};
#endif

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Writes the sequence of channels.
 * @details The first entry of the queue is in the channel register, the others
 *          are in the scan registers.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] grpp      pointer to the conversion group
 * @param[in] repeat    number of times that the sequence is in the queue
 */
static void adc_lld_set_queue(hal_adc_driver_c *adcp,
                              const adc_conversion_group_t *grpp,
                              size_t repeat) {
  size_t i, channels = (size_t)grpp->num_channels, n = channels * repeat;
#if CH5_ADC_TYPE == 587U
  uint32_t high = 0U, scan[3] = {0U, 0U, 0U};

  for (i = 1U; i < n; i++) {
    uint32_t channel = grpp->channels[i % channels];
    unsigned field   = i - 1U;

    /* The second register has five of the fields.*/
    high |= ((channel >> 4) & 1U) << field;
    if (field >= 13U) {
      field += 3U;
    }
    scan[field / 8U] |= (channel & 15U) << ((field % 8U) * 4U);
  }

  adcp->scan           = scan[1] | CH5_ADC_SCAN_SEL | CH5_ADC_SCAN_EN |
                         (((uint32_t)(n - 1U) & 15U) << CH5_ADC_SCAN_NUM_POS) |
                         ((n > 16U) ? CH5_ADC_SCAN_NUM_H : 0U);
  adcp->adc->SCAN_CFG3 = scan[2];
  adcp->adc->SCAN_CFG4 = high;
#else
  uint32_t scan[2] = {0U, 0U};

  for (i = 1U; i < n; i++) {
    scan[(i - 1U) / 8U] |= (uint32_t)grpp->channels[i % channels] <<
                           (((i - 1U) % 8U) * 4U);
  }

  adcp->scan           = scan[1] | CH5_ADC_SCAN_SEL |
                         ((uint32_t)(n - 1U) << CH5_ADC_SCAN_NUM_POS);
#endif
  adcp->adc->CHANNEL   = grpp->channels[0];
  adcp->adc->SCAN_CFG1 = scan[0];
}

/**
 * @brief   Clears the end of scan flag.
 * @details Only the byte with the flag is written. On the CH592 this does not
 *          change the sequence or the interrupt enable, which are in the other
 *          bytes. On the CH587W the byte also has a part of the settings, and
 *          writing it starts the sequence again, which is harmless for a
 *          single channel only.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 */
CC_FORCE_INLINE
static inline void adc_lld_clear_scan(hal_adc_driver_c *adcp) {
  volatile uint8_t *flagp = (volatile uint8_t *)&adcp->adc->SCAN_CFG2 + 3;

#if CH5_ADC_TYPE == 587U
  uint8_t cfg;

  /* A handler with a higher priority could have started another conversion,
     the interrupt is enabled for a single channel only.*/
  chSysLockFromISR();
  cfg = *flagp;
  if ((cfg & (uint8_t)(CH5_ADC_IE_SCAN_END >> 24)) != 0U) {
    *flagp = cfg;
  }
  chSysUnlockFromISR();
#else
  *flagp = (uint8_t)(CH5_ADC_IF_SCAN_END >> 24);
#endif
}

#if (CH5_ADC_TYPE == 587U) || defined(__DOXYGEN__)
/**
 * @brief   Continues with the other half of a circular buffer.
 * @details With an interval only the addresses are changed and there is no
 *          pause, if this is done before the next conversion ends. Otherwise
 *          it is not known how many conversions have been missed, and the
 *          sequence is started again with its first channel.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @return              The half that has been completed.
 * @retval false        if it is the first one.
 * @retval true         if it is the second one.
 */
static bool adc_lld_next_half(hal_adc_driver_c *adcp) {
  CH5_ADC_TypeDef *adc = adcp->adc;
  uint8_t ctrl = adc->CTRL_DMA;
  bool second  = adc->DMA_BEG == adcp->half;
  bool restart = ((ctrl & CH5_ADC_AUTO_EN) == 0U) ||
                 ((adc->DMA_IF & CH5_ADC_IF_END) != 0U);
  uint32_t start = second ? (adcp->half - adcp->split) : adcp->half;

  if (restart) {
    adc->CTRL_DMA  = ADC_CTRL_DMA_IDLE;
    adc->CONVERT   = adcp->grpp->convert & ADC_CONVERT_USER;
    adc->SCAN_CFG2 = adcp->scan | CH5_ADC_IF_SCAN_END;
  }
  adc->DMA_BEG = start;
  adc->DMA_END = start + adcp->split;
  adc->DMA_IF  = restart ? ADC_DMA_IF_ALL : CH5_ADC_IF_DMA_END;
  if (restart) {
    adc->CTRL_DMA = ctrl;
    if ((ctrl & CH5_ADC_AUTO_EN) == 0U) {
      adc->CONVERT = (adcp->grpp->convert & ADC_CONVERT_USER) | CH5_ADC_START;
    }
  }

  return second;
}
#endif

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH5_ADC_USE_ADC1 || defined(__DOXYGEN__)
/**
 * @brief   ADC1 interrupt handler.
 *
 * @isr
 */
ADC_RAM CH_IRQ_HANDLER(CH5_ADC1_HANDLER) {
  CH5_ADC_TypeDef *adc = ADC1;

  CH_IRQ_PROLOGUE();

  if (((adc->DMA_IF & CH5_ADC_IF_DMA_END) == 0U) &&
      (adc->DMA_NOW < ADCD1.half)) {
    /* End of a scan in the first half of a circular buffer.*/
    adc_lld_clear_scan(&ADCD1);
  }
  else {
    adc_lld_serve_interrupt(&ADCD1);
  }

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level ADC driver initialization.
 *
 * @notapi
 */
void adc_lld_init(void) {

#if CH5_ADC_USE_ADC1
  adcObjectInit(&ADCD1);
  ADCD1.adc  = ADC1;
  ADCD1.scan = 0U;
  ADCD1.half = 0U;
#if CH5_ADC_TYPE == 587U
  ADCD1.split = 0U;
#endif
#endif
}

/**
 * @brief   Configures and activates the ADC peripheral.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t adc_lld_start(hal_adc_driver_c *adcp) {
  const hal_adc_config_t *config = (const hal_adc_config_t *)adcp->config;

  if (config == NULL) {
    config = adc_lld_selcfg(adcp, 0U);
  }
  if (config == NULL) {
    return HAL_RET_CONFIG_ERROR;
  }
  adcp->config = config;

  adcp->adc->CFG        = CH5_ADC_POWER_ON;
  adcp->adc->TEM_SENSOR = config->sensor ? CH5_ADC_SENSOR_ON : 0U;
  adc_lld_stop_conversion(adcp);
  pficEnableVector(CH5_ADC1_NUMBER, CH5_IRQ_ADC1_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the ADC peripheral.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 *
 * @notapi
 */
void adc_lld_stop(hal_adc_driver_c *adcp) {

  pficDisableVector(CH5_ADC1_NUMBER);
  adc_lld_stop_conversion(adcp);
  adcp->adc->CTRL_DMA   = 0U;
  adcp->adc->TEM_SENSOR = 0U;
  adcp->adc->CFG        = 0U;
}

/**
 * @brief   ADC configuration.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] config    pointer to the @p hal_adc_config_t structure
 * @return              A pointer to the current configuration structure.
 *
 * @notapi
 */
const hal_adc_config_t *adc_lld_setcfg(hal_adc_driver_c *adcp,
                                       const hal_adc_config_t *config) {

  if (config == NULL) {
    return adc_lld_selcfg(adcp, 0U);
  }

  /* When starting the configuration is applied by the caller.*/
  if (adcp->state == HAL_DRV_STATE_READY) {
    adcp->adc->TEM_SENSOR = config->sensor ? CH5_ADC_SENSOR_ON : 0U;
  }

  return config;
}

/**
 * @brief   Selects one of the pre-defined ADC configurations.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] cfgnum    driver configuration number
 * @return              The configuration pointer.
 *
 * @notapi
 */
const hal_adc_config_t *adc_lld_selcfg(hal_adc_driver_c *adcp,
                                       unsigned cfgnum) {
#if ADC_USE_CONFIGURATIONS == TRUE
  extern const adc_configurations_t adc_configurations;

  if (cfgnum >= adc_configurations.cfgsnum) {
    return NULL;
  }

  return adc_lld_setcfg(adcp, &adc_configurations.cfgs[cfgnum]);
#else

  if (cfgnum > 0U) {
    return NULL;
  }

  return adc_lld_setcfg(adcp, &adc_default_config);
#endif
}

/**
 * @brief   Changes the driver callback.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] cb        callback function
 *
 * @notapi
 */
void adc_lld_set_callback(hal_adc_driver_c *adcp, drv_cb_t cb) {

  (void)adcp;
  (void)cb;
}

/**
 * @brief   Starts an ADC conversion.
 * @note    The unit has no interrupt for the half of a circular buffer. The
 *          end of a scan is used for it, while the first half is filled. The
 *          queue holds the sequence as many times as possible, but not more
 *          than in the half, so that there are less interrupts. The event is
 *          late by less than one queue if the half is not a multiple of it.
 *          On the CH592 with an interval the sequence is there once, because
 *          the timer starts a complete scan.
 * @note    On the CH587W clearing the flag of the scan starts the sequence
 *          again, which is harmless for a single channel. With more of them
 *          the halves are converted one by one instead.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 * @param[in] grpnum    number of the conversion group
 * @param[out] samples  pointer to the samples buffer
 * @param[in] depth     buffer depth (matrix rows number)
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS      if the operation has been started.
 * @retval HAL_RET_CONFIG_ERROR if the conversion group is not valid.
 * @retval HAL_RET_INV_ARG      if the buffer is not in SRAM.
 *
 * @notapi
 */
msg_t adc_lld_start_conversion(hal_adc_driver_c *adcp, unsigned grpnum,
                               adcsample_t *samples, size_t depth) {
  const hal_adc_config_t *config = (const hal_adc_config_t *)adcp->config;
  const adc_conversion_group_t *grpp;
  CH5_ADC_TypeDef *adc = adcp->adc;
  uint32_t ctrl, start = (uint32_t)samples - ADC_SRAM_BASE;
  size_t channels, size, repeat = 1U;

  if ((config == NULL) || (config->grps == NULL) ||
      (grpnum >= config->grps->grpsnum)) {
    return HAL_RET_CONFIG_ERROR;
  }

  grpp     = &config->grps->grps[grpnum];
  channels = (size_t)grpp->num_channels;
  if ((channels == 0U) || (channels > CH5_ADC_MAX_CHANNELS) ||
      (grpp->interval > ADC_MAX_INTERVAL)) {
    return HAL_RET_CONFIG_ERROR;
  }
  if ((start >= CH5_ADC_SRAM_SIZE) ||
      (depth > ((CH5_ADC_SRAM_SIZE - start) /
                (channels * sizeof (adcsample_t))))) {
    return HAL_RET_INV_ARG;
  }

  adcp->grpp = grpp;

  size       = channels * depth * sizeof (adcsample_t);
  ctrl       = CH5_ADC_IE_DMA_END | CH5_ADC_DMA_EN;
  adcp->half = 0U;
#if CH5_ADC_TYPE == 587U
  adcp->split = 0U;
#endif
  if (adcp->state == ADC_ACTIVE_CIRCULAR) {
    ctrl |= CH5_ADC_DMA_LOOP;
    if (depth > 1U) {
      adcp->half = start + (size / 2U);
#if CH5_ADC_TYPE == 587U
      if (channels > 1U) {
        size        = size / 2U;
        adcp->split = size;
        ctrl       &= ~CH5_ADC_DMA_LOOP;
      }
      else {
#else
      if (grpp->interval == 0U) {
#endif
        repeat = CH5_ADC_MAX_CHANNELS / channels;
        if (repeat > (depth / 2U)) {
          repeat = depth / 2U;
        }
      }
    }
  }

  adc->CFG     = (grpp->cfg & ADC_CFG_USER) | CH5_ADC_POWER_ON;
  adc->CONVERT = grpp->convert & ADC_CONVERT_USER;
  adc_lld_set_queue(adcp, grpp, repeat);
  adc->SCAN_CFG2 = adcp->scan | CH5_ADC_IF_SCAN_END |
                   (((ctrl & CH5_ADC_DMA_LOOP) != 0U) && (adcp->half != 0U) ?
                    CH5_ADC_IE_SCAN_END : 0U);

  /* Writing the start address also sets the current one. The flags could be
     from the old addresses or from a conversion that ended while it was being
     stopped.*/
  adc->DMA_BEG = (adcdma_t)start;
  adc->DMA_END = (adcdma_t)(start + size);
  adc->DMA_IF  = ADC_DMA_IF_ALL;

  if (grpp->interval == 0U) {
    adc->CTRL_DMA = (uint8_t)(ctrl | CH5_ADC_CONT_EN);
    adc->CONVERT  = (grpp->convert & ADC_CONVERT_USER) | CH5_ADC_START;
  }
  else {
    adc->AUTO_CYCLE = (uint8_t)(ADC_MAX_INTERVAL - grpp->interval);
    adc->CTRL_DMA   = (uint8_t)(ctrl | CH5_ADC_AUTO_EN);
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops an ongoing conversion.
 * @note    Without clearing the start bit a conversion is completed later, its
 *          sample would be the first one of the next buffer. A sample that
 *          was converted after the end of the buffer also waits for the DMA,
 *          it is dropped by clearing the flags.
 * @note    The flag of the DMA end is set as long as the current address is
 *          the end address, which is changed for that reason.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 *
 * @notapi
 */
void adc_lld_stop_conversion(hal_adc_driver_c *adcp) {
  CH5_ADC_TypeDef *adc = adcp->adc;

  adc->CTRL_DMA  = ADC_CTRL_DMA_IDLE;
  adc->CONVERT   = 0U;
  adc->DMA_END   = adc->DMA_NOW ^ 4U;
  adc->DMA_IF    = ADC_DMA_IF_ALL;
  adc->SCAN_CFG2 = CH5_ADC_IF_SCAN_END;
}

/**
 * @brief   ADC interrupt service routine.
 *
 * @param[in] adcp      pointer to the @p hal_adc_driver_c object
 *
 * @notapi
 */
void adc_lld_serve_interrupt(hal_adc_driver_c *adcp) {
  CH5_ADC_TypeDef *adc = adcp->adc;
  uint32_t scan;

  chSysLockFromISR();

  scan = adc->SCAN_CFG2 & (CH5_ADC_IE_SCAN_END | CH5_ADC_IF_SCAN_END);

#if CH5_ADC_TYPE == 587U
  if ((adcp->split != 0U) && ((adc->DMA_IF & CH5_ADC_IF_DMA_END) != 0U)) {
    if (adc_lld_next_half(adcp)) {
      _adc_isr_full_code_i(adcp);
    }
    else {
      _adc_isr_half_code_i(adcp);
    }
  }
  else
#endif
  if ((adc->DMA_IF & CH5_ADC_IF_DMA_END) != 0U) {
    /* The end of the buffer takes priority over a pending half.*/
    adc->DMA_IF = CH5_ADC_IF_DMA_END;
    if (adcp->half != 0U) {
      adc->SCAN_CFG2 = adcp->scan | CH5_ADC_IE_SCAN_END | CH5_ADC_IF_SCAN_END;
    }
    _adc_isr_full_code_i(adcp);
  }
  else if ((scan == (CH5_ADC_IE_SCAN_END | CH5_ADC_IF_SCAN_END)) &&
           (adc->DMA_NOW >= adcp->half)) {
    /* No more interrupts of this kind until the end of the buffer.*/
    adc->SCAN_CFG2 = adcp->scan | CH5_ADC_IF_SCAN_END;
    _adc_isr_half_code_i(adcp);
  }

  chSysUnlockFromISR();
}

#endif /* HAL_USE_ADC */

/** @} */
