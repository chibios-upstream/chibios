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
 * @file    TMRv1/hal_gpt_lld.c
 * @brief   CH5xx GPT subsystem low level driver source.
 *
 * @addtogroup HAL_GPT
 * @{
 */

#include "hal.h"

#if HAL_USE_GPT || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#if (GPT_USE_CONFIGURATIONS != TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Driver default configuration.
 */
static const hal_gpt_config_t gpt_default_config = {
  .frequency = GPT_DEFAULT_FREQUENCY,
  .dummy     = 0U
};
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   GPTD0 driver identifier.
 * @note    The driver GPTD0 allocates the timer TMR0 when enabled.
 */
#if CH5_GPT_USE_TMR0 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD0;
#endif

/**
 * @brief   GPTD1 driver identifier.
 * @note    The driver GPTD1 allocates the timer TMR1 when enabled.
 */
#if CH5_GPT_USE_TMR1 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD1;
#endif

/**
 * @brief   GPTD2 driver identifier.
 * @note    The driver GPTD2 allocates the timer TMR2 when enabled.
 */
#if CH5_GPT_USE_TMR2 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD2;
#endif

/**
 * @brief   GPTD3 driver identifier.
 * @note    The driver GPTD3 allocates the timer TMR3 when enabled.
 */
#if CH5_GPT_USE_TMR3 || defined(__DOXYGEN__)
hal_gpt_driver_c GPTD3;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Converts an interval in an end value of the timer.
 * @note    The cycle is as long as the end value. The timer does not work with
 *          an end value of one.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] interval  interval in ticks
 * @return              The end value.
 * @retval 0            if the interval is out of range.
 */
static uint32_t gpt_lld_get_end(hal_gpt_driver_c *gptp, gptcnt_t interval) {
  uint32_t end;

  if (interval > (CH5_TMR_CNT_MASK / gptp->divider)) {
    return 0U;
  }
  end = (uint32_t)interval * gptp->divider;

  return end < 2U ? 0U : end;
}

/**
 * @brief   Starts the counter from zero.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] end       end value
 */
static void gpt_lld_run(hal_gpt_driver_c *gptp, uint32_t end) {

  gptp->tmr->CTRL_MOD = CH5_TMR_CLEAR;
  gptp->tmr->CNT_END  = end;
  gptp->tmr->INT_FLAG = 0xFFU;
  gptp->tmr->CTRL_MOD = CH5_TMR_COUNT_EN;
}

/**
 * @brief   Enables the cycle interrupt.
 * @note    The flag of the cycles without an interrupt is dropped, it would be
 *          served at once.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 */
static void gpt_lld_enable_interrupt(hal_gpt_driver_c *gptp) {

  if (gptp->tmr->INTER_EN == 0U) {
    gptp->tmr->INT_FLAG = CH5_TMR_INT_CYCLE;
    gptp->tmr->INTER_EN = CH5_TMR_INT_CYCLE;
  }
}

/**
 * @brief   Applies a configuration to a stopped timer.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] cfg       pointer to the configuration
 * @return              The operation result.
 * @retval false        if the configuration has been applied.
 * @retval true         if the frequency is not possible, nothing has been
 *                      changed.
 */
static bool gpt_lld_configure(hal_gpt_driver_c *gptp,
                              const hal_gpt_config_t *cfg) {

  if ((cfg->frequency == 0U) || ((CH5_HCLK % cfg->frequency) != 0U)) {
    return true;
  }
  gptp->divider = CH5_HCLK / cfg->frequency;

  return false;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH5_GPT_USE_TMR0 || defined(__DOXYGEN__)
/**
 * @brief   TMR0 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR0_HANDLER) {

  CH_IRQ_PROLOGUE();

  gpt_lld_serve_interrupt(&GPTD0);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_GPT_USE_TMR1 || defined(__DOXYGEN__)
/**
 * @brief   TMR1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR1_HANDLER) {

  CH_IRQ_PROLOGUE();

  gpt_lld_serve_interrupt(&GPTD1);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_GPT_USE_TMR2 || defined(__DOXYGEN__)
/**
 * @brief   TMR2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR2_HANDLER) {

  CH_IRQ_PROLOGUE();

  gpt_lld_serve_interrupt(&GPTD2);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_GPT_USE_TMR3 || defined(__DOXYGEN__)
/**
 * @brief   TMR3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR3_HANDLER) {

  CH_IRQ_PROLOGUE();

  gpt_lld_serve_interrupt(&GPTD3);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level GPT driver initialization.
 *
 * @notapi
 */
void gpt_lld_init(void) {

#if CH5_GPT_USE_TMR0
  gptObjectInit(&GPTD0);
  GPTD0.tmr = TMR0;
  GPTD0.irq = CH5_TMR0_NUMBER;
#endif

#if CH5_GPT_USE_TMR1
  gptObjectInit(&GPTD1);
  GPTD1.tmr = TMR1;
  GPTD1.irq = CH5_TMR1_NUMBER;
#endif

#if CH5_GPT_USE_TMR2
  gptObjectInit(&GPTD2);
  GPTD2.tmr = TMR2;
  GPTD2.irq = CH5_TMR2_NUMBER;
#endif

#if CH5_GPT_USE_TMR3
  gptObjectInit(&GPTD3);
  GPTD3.tmr = TMR3;
  GPTD3.irq = CH5_TMR3_NUMBER;
#endif
}

/**
 * @brief   Configures and activates the GPT peripheral.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t gpt_lld_start(hal_gpt_driver_c *gptp) {
  const hal_gpt_config_t *cfg;

  cfg = (const hal_gpt_config_t *)gptp->config;
  if (cfg == NULL) {
    cfg = gpt_lld_selcfg(gptp, 0U);
  }
  if ((cfg == NULL) || gpt_lld_configure(gptp, cfg)) {
    return HAL_RET_CONFIG_ERROR;
  }
  gptp->config = cfg;

  gpt_lld_stop_timer(gptp);
  gptp->tmr->CTRL_DMA = 0U;
  pficEnableVector(gptp->irq, CH5_IRQ_TMR_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the GPT peripheral.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 *
 * @notapi
 */
void gpt_lld_stop(hal_gpt_driver_c *gptp) {

  gpt_lld_stop_timer(gptp);
  pficDisableVector(gptp->irq);
}

/**
 * @brief   Applies a driver configuration.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] config    pointer to the configuration, @p NULL for the default
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_gpt_config_t *gpt_lld_setcfg(hal_gpt_driver_c *gptp,
                                       const hal_gpt_config_t *config) {

  if (config == NULL) {
    return gpt_lld_selcfg(gptp, 0U);
  }

  /* Live reconfiguration, the timer is stopped in this state.*/
  if ((gptp->state == HAL_DRV_STATE_READY) &&
      gpt_lld_configure(gptp, config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a predefined driver configuration.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] cfgnum    configuration number
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_gpt_config_t *gpt_lld_selcfg(hal_gpt_driver_c *gptp,
                                       unsigned cfgnum) {

#if GPT_USE_CONFIGURATIONS == TRUE
  extern const gpt_configurations_t gpt_configurations;

  if (cfgnum >= gpt_configurations.cfgsnum) {
    return NULL;
  }

  return gpt_lld_setcfg(gptp, &gpt_configurations.cfgs[cfgnum]);
#else

  if (cfgnum != 0U) {
    return NULL;
  }

  return gpt_lld_setcfg(gptp, &gpt_default_config);
#endif
}

/**
 * @brief   Follows a change of the driver callback.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] cb        new callback or @p NULL
 *
 * @notapi
 */
void gpt_lld_set_callback(hal_gpt_driver_c *gptp, drv_cb_t cb) {

  if (gptp->state == GPT_CONTINUOUS) {
    if (cb != NULL) {
      gpt_lld_enable_interrupt(gptp);
    }
    else if (gptp->pending == 0U) {
      gptp->tmr->INTER_EN = 0U;
    }
  }
}

/**
 * @brief   Starts the timer in continuous or one-shot mode.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] interval  period in ticks
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS  if the operation succeeded.
 * @retval HAL_RET_INV_ARG  if the interval is shorter than two HCLK cycles or
 *                          longer than 0x3FFFFFF.
 *
 * @notapi
 */
msg_t gpt_lld_start_timer(hal_gpt_driver_c *gptp, gptcnt_t interval) {
  uint32_t end;

  end = gpt_lld_get_end(gptp, interval);
  if (end == 0U) {
    return HAL_RET_INV_ARG;
  }

  gptp->interval = interval;
  gptp->pending  = 0U;
  gpt_lld_run(gptp, end);
  if (drvGetCallbackX(gptp) != NULL) {
    gptp->tmr->INTER_EN = CH5_TMR_INT_CYCLE;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Changes the interval of GPT peripheral.
 * @details This function changes the interval of a running GPT unit.
 * @pre     The GPT unit must be running in continuous mode.
 * @post    The GPT unit interval is changed to the new value.
 * @note    The function has effect at the next cycle start. Writing the end
 *          value restarts the counter, so the interrupt handler writes it. The
 *          first cycle with the new interval starts late by the latency of the
 *          interrupt.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] interval  new cycle time in timer ticks
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS  if the operation succeeded.
 * @retval HAL_RET_INV_ARG  if the interval is shorter than two HCLK cycles or
 *                          longer than 0x3FFFFFF.
 *
 * @notapi
 */
msg_t gpt_lld_change_interval(hal_gpt_driver_c *gptp, gptcnt_t interval) {
  uint32_t end;

  end = gpt_lld_get_end(gptp, interval);
  if (end == 0U) {
    return HAL_RET_INV_ARG;
  }

  gptp->interval = interval;
  gptp->pending  = end;
  gpt_lld_enable_interrupt(gptp);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Stops the timer.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 *
 * @notapi
 */
void gpt_lld_stop_timer(hal_gpt_driver_c *gptp) {

  gptp->tmr->INTER_EN = 0U;
  gptp->tmr->CTRL_MOD = CH5_TMR_CLEAR;
  gptp->tmr->INT_FLAG = 0xFFU;
  gptp->pending       = 0U;
}

/**
 * @brief   Starts the timer in one shot mode and waits for completion.
 * @details This function specifically polls the timer waiting for completion
 *          in order to not have extra delays caused by interrupt servicing,
 *          this function is only recommended for short delays.
 *
 * @param[in] gptp      pointer to the @p hal_gpt_driver_c object
 * @param[in] interval  time interval in ticks
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS  if the operation succeeded.
 * @retval HAL_RET_INV_ARG  if the interval is shorter than two HCLK cycles or
 *                          longer than 0x3FFFFFF.
 *
 * @notapi
 */
msg_t gpt_lld_polled_delay(hal_gpt_driver_c *gptp, gptcnt_t interval) {
  uint32_t end;

  end = gpt_lld_get_end(gptp, interval);
  if (end == 0U) {
    return HAL_RET_INV_ARG;
  }

  gpt_lld_run(gptp, end);
  while ((gptp->tmr->INT_FLAG & CH5_TMR_INT_CYCLE) == 0U) {
  }
  gpt_lld_stop_timer(gptp);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Shared IRQ handler.
 *
 * @param[in] gptp      pointer to a @p hal_gpt_driver_c object
 *
 * @notapi
 */
void gpt_lld_serve_interrupt(hal_gpt_driver_c *gptp) {

  chSysLockFromISR();
  if ((gptp->tmr->INTER_EN & gptp->tmr->INT_FLAG & CH5_TMR_INT_CYCLE) != 0U) {
    gptp->tmr->INT_FLAG = CH5_TMR_INT_CYCLE;
    if (gptp->pending != 0U) {
      gptp->tmr->CNT_END = gptp->pending;
      gptp->pending      = 0U;
      if (drvGetCallbackX(gptp) == NULL) {
        gptp->tmr->INTER_EN = 0U;
      }
    }
    _gpt_isr_invoke_cb_i(gptp);
  }
  chSysUnlockFromISR();
}

#endif /* HAL_USE_GPT */

/** @} */
