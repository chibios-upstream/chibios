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
 * @file    TMRv1/hal_icu_lld.c
 * @brief   CH5xx ICU subsystem low level driver source.
 *
 * @addtogroup HAL_ICU
 * @{
 */

#include "hal.h"

#if HAL_USE_ICU || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/**
 * @brief   Number of entries in the capture FIFO.
 */
#define ICU_FIFO_DEPTH                      8U

/**
 * @brief   Capture mode, both edges.
 */
#define ICU_CTRL_MOD                        (CH5_TMR_MODE_IN |              \
                                             CH5_TMR_CAP_ANY)

/**
 * @brief   Interrupts of the captures and of the timeouts.
 */
#define ICU_INTERRUPTS                      (CH5_TMR_INT_CAPTURE |          \
                                             CH5_TMR_INT_CYCLE)

#if (ICU_USE_CONFIGURATIONS != TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Driver default configuration.
 */
static const hal_icu_config_t icu_default_config = {
  .mode           = ICU_INPUT_ACTIVE_HIGH,
  .frequency      = CH5_HCLK,
  .enabled_events = 0U,
  .timeout        = 0U
};
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   ICUD0 driver identifier.
 * @note    The driver ICUD0 allocates the timer TMR0 when enabled.
 */
#if CH5_ICU_USE_TMR0 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD0;
#endif

/**
 * @brief   ICUD1 driver identifier.
 * @note    The driver ICUD1 allocates the timer TMR1 when enabled.
 */
#if CH5_ICU_USE_TMR1 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD1;
#endif

/**
 * @brief   ICUD2 driver identifier.
 * @note    The driver ICUD2 allocates the timer TMR2 when enabled.
 */
#if CH5_ICU_USE_TMR2 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD2;
#endif

/**
 * @brief   ICUD3 driver identifier.
 * @note    The driver ICUD3 allocates the timer TMR3 when enabled.
 */
#if CH5_ICU_USE_TMR3 || defined(__DOXYGEN__)
hal_icu_driver_c ICUD3;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Converts HCLK cycles in ticks.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] cycles    number of HCLK cycles
 * @return              The nearest number of ticks.
 */
static icucnt_t icu_lld_get_ticks(hal_icu_driver_c *icup, uint32_t cycles) {

  return (icucnt_t)((cycles + (icup->divider / 2U)) / icup->divider);
}

/**
 * @brief   Empties the FIFO and restarts the capture.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 */
static void icu_lld_restart(hal_icu_driver_c *icup) {

  /* The edge detector needs some cycles to see the level of the input, or a
     high level at the start would be captured as an edge.*/
  icup->tmr->CTRL_MOD = ICU_CTRL_MOD | CH5_TMR_CLEAR | CH5_TMR_COUNT_EN;
  for (unsigned i = 0U; i < 8U; i++) {
    (void)icup->tmr->COUNT;
  }
  icup->tmr->INT_FLAG = 0xFFU;
  icup->tmr->CTRL_MOD = ICU_CTRL_MOD | CH5_TMR_COUNT_EN;
}

/**
 * @brief   Converts the next captured value in an ICU event.
 * @details Each value is the time since the previous edge and the level of the
 *          input in that time. Without an edge the timer captures the timeout
 *          value and restarts, this is the overflow.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @return              The event, also if not enabled, or zero.
 */
static icu_events_t icu_lld_get_event(hal_icu_driver_c *icup) {
  uint32_t value, cycles;
  bool was_active;

  value = icup->tmr->FIFO;

  /* With the FIFO full the next edges are lost, measuring again from the next
     cycle. The flag is checked after reading, a value captured after a lost
     edge is never used.*/
  if ((icup->tmr->INT_FLAG & CH5_TMR_INT_FIFO_OV) != 0U) {
    icu_lld_restart(icup);
    icup->state = ICU_WAITING;
    return 0U;
  }

  cycles     = value & CH5_TMR_CAP_MASK;
  was_active = (bool)(icup->state == ICU_ACTIVE);
  if (cycles >= icup->tmr->CNT_END) {
    icup->state = ICU_WAITING;
    return ICU_EVENT_OVERFLOW;
  }

  if ((value & CH5_TMR_CAP_LEVEL) == icup->active) {
    /* End of a pulse. The start of the first one could have been missed.*/
    if (!was_active) {
      return 0U;
    }
    icup->pulse = cycles;
    icup->width = icu_lld_get_ticks(icup, cycles);
    return ICU_EVENT_WIDTH;
  }

  /* Start of a pulse.*/
  icup->state = ICU_ACTIVE;
  if (!was_active) {
    return 0U;
  }
  icup->period = icu_lld_get_ticks(icup, icup->pulse + cycles);
  return ICU_EVENT_PERIOD;
}

/**
 * @brief   Applies a configuration to a stopped capture.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] cfg       pointer to the configuration
 * @return              The operation result.
 * @retval false        if the configuration has been applied.
 * @retval true         if the configuration is not possible, nothing has been
 *                      changed.
 */
static bool icu_lld_configure(hal_icu_driver_c *icup,
                              const hal_icu_config_t *cfg) {
  uint32_t divider, end;

  if (((cfg->mode != ICU_INPUT_ACTIVE_HIGH) &&
       (cfg->mode != ICU_INPUT_ACTIVE_LOW)) ||
      (cfg->frequency == 0U) || ((CH5_HCLK % cfg->frequency) != 0U)) {
    return true;
  }
  divider = CH5_HCLK / cfg->frequency;
  end     = CH5_TMR_CAP_MASK;
  if (cfg->timeout != 0U) {
    if (cfg->timeout > (CH5_TMR_CAP_MASK / divider)) {
      return true;
    }
    end = (uint32_t)cfg->timeout * divider;
    if (end < 2U) {
      return true;
    }
  }

  icup->divider        = divider;
  icup->active         = (cfg->mode == ICU_INPUT_ACTIVE_HIGH) ?
                         CH5_TMR_CAP_LEVEL : 0U;
  icup->width          = 0U;
  icup->period         = 0U;
  icup->enabled_events = cfg->enabled_events & ICU_EVENT_ALL;
  icup->events         = 0U;

  icup->tmr->INTER_EN = 0U;
  icup->tmr->CTRL_MOD = CH5_TMR_CLEAR;
  icup->tmr->CTRL_DMA = 0U;
  icup->tmr->CNT_END  = end;
  icup->tmr->INT_FLAG = 0xFFU;
  if (icup->enabled_events != 0U) {
    icup->tmr->INTER_EN = ICU_INTERRUPTS;
  }

  return false;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH5_ICU_USE_TMR0 || defined(__DOXYGEN__)
/**
 * @brief   TMR0 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR0_HANDLER) {

  CH_IRQ_PROLOGUE();

  icu_lld_serve_interrupt(&ICUD0);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_ICU_USE_TMR1 || defined(__DOXYGEN__)
/**
 * @brief   TMR1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR1_HANDLER) {

  CH_IRQ_PROLOGUE();

  icu_lld_serve_interrupt(&ICUD1);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_ICU_USE_TMR2 || defined(__DOXYGEN__)
/**
 * @brief   TMR2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR2_HANDLER) {

  CH_IRQ_PROLOGUE();

  icu_lld_serve_interrupt(&ICUD2);

  CH_IRQ_EPILOGUE();
}
#endif

#if CH5_ICU_USE_TMR3 || defined(__DOXYGEN__)
/**
 * @brief   TMR3 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_TMR3_HANDLER) {

  CH_IRQ_PROLOGUE();

  icu_lld_serve_interrupt(&ICUD3);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level ICU driver initialization.
 *
 * @notapi
 */
void icu_lld_init(void) {

#if CH5_ICU_USE_TMR0
  icuObjectInit(&ICUD0);
  ICUD0.tmr = TMR0;
  ICUD0.irq = CH5_TMR0_NUMBER;
#endif

#if CH5_ICU_USE_TMR1
  icuObjectInit(&ICUD1);
  ICUD1.tmr = TMR1;
  ICUD1.irq = CH5_TMR1_NUMBER;
#endif

#if CH5_ICU_USE_TMR2
  icuObjectInit(&ICUD2);
  ICUD2.tmr = TMR2;
  ICUD2.irq = CH5_TMR2_NUMBER;
#endif

#if CH5_ICU_USE_TMR3
  icuObjectInit(&ICUD3);
  ICUD3.tmr = TMR3;
  ICUD3.irq = CH5_TMR3_NUMBER;
#endif
}

/**
 * @brief   Configures and activates the ICU peripheral.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t icu_lld_start(hal_icu_driver_c *icup) {
  const hal_icu_config_t *cfg;

  cfg = (const hal_icu_config_t *)icup->config;
  if (cfg == NULL) {
    cfg = icu_lld_selcfg(icup, 0U);
  }
  if ((cfg == NULL) || icu_lld_configure(icup, cfg)) {
    return HAL_RET_CONFIG_ERROR;
  }
  icup->config = cfg;

  pficEnableVector(icup->irq, CH5_IRQ_TMR_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the ICU peripheral.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 *
 * @notapi
 */
void icu_lld_stop(hal_icu_driver_c *icup) {

  icu_lld_stop_capture(icup);
  pficDisableVector(icup->irq);
}

/**
 * @brief   Applies a driver configuration.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] config    pointer to the configuration, @p NULL for the default
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_icu_config_t *icu_lld_setcfg(hal_icu_driver_c *icup,
                                       const hal_icu_config_t *config) {

  if (config == NULL) {
    return icu_lld_selcfg(icup, 0U);
  }

  /* Live reconfiguration, there is no capture going on in this state.*/
  if ((icup->state == HAL_DRV_STATE_READY) &&
      icu_lld_configure(icup, config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a predefined driver configuration.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] cfgnum    configuration number
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_icu_config_t *icu_lld_selcfg(hal_icu_driver_c *icup,
                                       unsigned cfgnum) {

#if ICU_USE_CONFIGURATIONS == TRUE
  extern const icu_configurations_t icu_configurations;

  if (cfgnum >= icu_configurations.cfgsnum) {
    return NULL;
  }

  return icu_lld_setcfg(icup, &icu_configurations.cfgs[cfgnum]);
#else

  if (cfgnum != 0U) {
    return NULL;
  }

  return icu_lld_setcfg(icup, &icu_default_config);
#endif
}

/**
 * @brief   Follows a change of the driver callback.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] cb        new callback or @p NULL
 *
 * @notapi
 */
void icu_lld_set_callback(hal_icu_driver_c *icup, drv_cb_t cb) {

  (void)icup;
  (void)cb;
}

/**
 * @brief   Starts the input capture.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 *
 * @notapi
 */
void icu_lld_start_capture(hal_icu_driver_c *icup) {

  icu_lld_restart(icup);
}

/**
 * @brief   Waits for a completed capture.
 * @note    The FIFO keeps the edges between two calls, consecutive calls
 *          return consecutive cycles if they are not too late.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @return              The capture status.
 * @retval false        if the capture is successful.
 * @retval true         if a timer overflow occurred.
 *
 * @notapi
 */
bool icu_lld_wait_capture(hal_icu_driver_c *icup) {

  while (true) {
    icu_events_t event;

    /* Polled mode so re-enabling interrupts while waiting.*/
    chSysUnlock();
    while (icup->tmr->FIFO_COUNT == 0U) {
    }
    chSysLock();

    event = icu_lld_get_event(icup);
    if (event == ICU_EVENT_PERIOD) {
      return false;
    }

    /* Only the latest overflow is returned, more than one can be waiting in
       the FIFO.*/
    if ((event == ICU_EVENT_OVERFLOW) && (icup->tmr->FIFO_COUNT == 0U)) {
      return true;
    }
  }
}

/**
 * @brief   Stops the input capture.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 *
 * @notapi
 */
void icu_lld_stop_capture(hal_icu_driver_c *icup) {

  icup->tmr->INTER_EN = 0U;
  icup->tmr->CTRL_MOD = CH5_TMR_CLEAR;
  icup->tmr->INT_FLAG = 0xFFU;
}

/**
 * @brief   Enables ICU event notifications.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] events    event flags to be enabled
 *
 * @notapi
 */
void icu_lld_enable_events(hal_icu_driver_c *icup, icu_events_t events) {

  (void)events;

  /* All the events need the same interrupts. If the signal was not followed
     then the captured values are old, starting from the next cycle.*/
  if ((icup->enabled_events != 0U) && (icup->tmr->INTER_EN == 0U)) {
    icu_lld_restart(icup);
    icup->state         = ICU_WAITING;
    icup->tmr->INTER_EN = ICU_INTERRUPTS;
  }
}

/**
 * @brief   Disables ICU event notifications.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 * @param[in] events    event flags to be disabled
 *
 * @notapi
 */
void icu_lld_disable_events(hal_icu_driver_c *icup, icu_events_t events) {

  (void)events;

  if (icup->enabled_events == 0U) {
    icup->tmr->INTER_EN = 0U;
  }
}

/**
 * @brief   Shared IRQ handler.
 *
 * @param[in] icup      pointer to a @p hal_icu_driver_c object
 *
 * @notapi
 */
void icu_lld_serve_interrupt(hal_icu_driver_c *icup) {
  icu_events_t events;

  chSysLockFromISR();

  /* A value captured after this point sets the flag again, so it is enough to
     read the values that fit in the FIFO.*/
  icup->tmr->INT_FLAG = ICU_INTERRUPTS;
  for (unsigned i = 0U; i < ICU_FIFO_DEPTH; i++) {
    /* The callback can stop the capture or disable the notifications.*/
    if ((icup->tmr->INTER_EN == 0U) || (icup->tmr->FIFO_COUNT == 0U)) {
      break;
    }
    events = icu_lld_get_event(icup) & icup->enabled_events;
    if (events != 0U) {
      _icu_isr_invoke_cb_i(icup, events);
    }
  }

  chSysUnlockFromISR();
}

#endif /* HAL_USE_ICU */

/** @} */
