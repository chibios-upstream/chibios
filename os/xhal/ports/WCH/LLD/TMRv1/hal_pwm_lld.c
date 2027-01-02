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
 * @file    TMRv1/hal_pwm_lld.c
 * @brief   CH5xx PWM subsystem low level driver source.
 *
 * @addtogroup HAL_PWM
 * @{
 */

#include "hal.h"

#if HAL_USE_PWM || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/**
 * @brief   Limits of the period in ticks.
 * @note    The counter stops with a cycle value of zero. A pulse as long as the
 *          cycle, 100%, must fit in the data registers.
 */
#define PWM_MIN_PERIOD                      2U
#define PWM_MAX_PERIOD                      0xFFFFU

/**
 * @brief   Number of channels in the first group of data registers.
 */
#define PWM_LOW_CHANNELS                                                    \
  (sizeof (PWMX->DATAL) / sizeof (PWMX->DATAL[0]))

/**
 * @name    Differences of the PWMX unit between the devices
 * @{
 */
#if (CH5_PWMX_TYPE == 572U) || defined(__DOXYGEN__)
/* The cycle register has one half for PWM1 to PWM3 and one for PWM4 and
   PWM5, both groups count together. The flag has its own register.*/
#define PWM_CYCLE(period)                   (((period) - 1U) * 0x10001U)
#define PWM_DIVIDER(divider)                ((uint16_t)(divider))
#define pwm_is_interrupt(pwmp)              ((pwmp)->pwmx->INT_EN != 0U)
#define pwm_is_flag(pwmp)                                                   \
  (((pwmp)->pwmx->INT_FLAG & CH5_PWMX_INT_CYCLE) != 0U)
#define pwm_clear_flag(pwmp)                                                \
  ((pwmp)->pwmx->INT_FLAG = CH5_PWMX_INT_CYCLE)
#define pwm_set_interrupt(pwmp, enable)                                     \
  ((pwmp)->pwmx->INT_EN = (enable) ? CH5_PWMX_INT_CYCLE : 0U)
#else
/* The enable bit and the flag are in the same register.*/
#define PWM_CYCLE(period)                   ((period) - 1U)
/* The register has 8 bits, zero is 256.*/
#define PWM_DIVIDER(divider)                ((uint8_t)(divider))
#define pwm_is_interrupt(pwmp)                                              \
  (((pwmp)->pwmx->INT_CTRL & CH5_PWMX_INT_CYCLE) != 0U)
#define pwm_is_flag(pwmp)                                                   \
  (((pwmp)->pwmx->INT_CTRL & CH5_PWMX_IF_CYCLE) != 0U)
#define pwm_clear_flag(pwmp)                                                \
  ((pwmp)->pwmx->INT_CTRL |= CH5_PWMX_IF_CYCLE)
#define pwm_set_interrupt(pwmp, enable)                                     \
  ((pwmp)->pwmx->INT_CTRL = (enable) ? CH5_PWMX_INT_CYCLE : 0U)
#endif
/** @} */

#if (PWM_USE_CONFIGURATIONS != TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Driver default configuration, all the channels are disabled.
 */
static const hal_pwm_config_t pwm_default_config = {
  .frequency      = CH5_HCLK,
  .period         = 1000U,
  .enabled_events = 0U,
  .channels       = {
    { .mode = PWM_OUTPUT_DISABLED }
  },
  .dummy          = 0U
};
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   PWMDX driver identifier.
 * @note    The driver PWMDX allocates the PWMX unit when enabled.
 */
#if CH5_PWM_USE_PWMX || defined(__DOXYGEN__)
hal_pwm_driver_c PWMDX;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Writes the pulse width of a channel.
 * @note    The unit uses the new value from the next cycle.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] channel   PWM channel identifier
 * @param[in] width     pulse width in ticks
 */
static void pwm_lld_set_width(hal_pwm_driver_c *pwmp, pwmchannel_t channel,
                              pwmcnt_t width) {

  if (width > PWM_MAX_PERIOD) {
    width = PWM_MAX_PERIOD;
  }
  if (channel < PWM_LOW_CHANNELS) {
    pwmp->pwmx->DATAL[channel] = (uint16_t)width;
  }
  else {
    pwmp->pwmx->DATAH[channel - PWM_LOW_CHANNELS] = (uint16_t)width;
  }
}

/**
 * @brief   Enables the cycle interrupt.
 * @note    The flag of the cycles without an interrupt is dropped, it would be
 *          served at once.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 */
static void pwm_lld_enable_interrupt(hal_pwm_driver_c *pwmp) {

  if (!pwm_is_interrupt(pwmp)) {
    pwm_clear_flag(pwmp);
    pwm_set_interrupt(pwmp, true);
  }
}

/**
 * @brief   Applies a configuration.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] cfg       pointer to the configuration
 * @return              The operation result.
 * @retval false        if the configuration has been applied.
 * @retval true         if the configuration is not possible, nothing has been
 *                      changed.
 */
static bool pwm_lld_configure(hal_pwm_driver_c *pwmp,
                              const hal_pwm_config_t *cfg) {
  uint32_t divider;
  uint8_t outputs = 0U, polarity = 0U;

  if ((cfg->frequency == 0U) || ((CH5_HCLK % cfg->frequency) != 0U) ||
      (cfg->period < PWM_MIN_PERIOD) || (cfg->period > PWM_MAX_PERIOD)) {
    return true;
  }
  divider = CH5_HCLK / cfg->frequency;
  if (divider > CH5_PWMX_MAX_DIVIDER) {
    return true;
  }

  pwmp->period         = cfg->period;
  pwmp->enabled        = 0U;
  pwmp->enabled_events = cfg->enabled_events;
  pwmp->events         = 0U;
  pwmp->pending        = 0U;

  pwm_set_interrupt(pwmp, false);
  pwmp->pwmx->OUT_EN = 0U;
  for (unsigned i = 0U; i < PWM_CHANNELS; i++) {
    pwm_lld_set_width(pwmp, (pwmchannel_t)i, 0U);
    switch (cfg->channels[i].mode & PWM_OUTPUT_MASK) {
    case PWM_OUTPUT_ACTIVE_LOW:
      polarity |= (uint8_t)(1U << i);
      /* Falls through.*/
    case PWM_OUTPUT_ACTIVE_HIGH:
      outputs |= (uint8_t)(1U << i);
      /* Falls through.*/
    default:
      ;
    }
  }

  /* The counter is always running and cannot be read or written. If it is
     beyond the new cycle value then it runs up to 65535 first. With 6 bits it
     is always below 64, switching to 16 bits after a restart in that mode.*/
  pwmp->pwmx->CONFIG    = CH5_PWMX_6BIT;
  pwmp->pwmx->CLOCK_DIV = 1U;
  pwmp->pwmx->CYCLE     = PWM_CYCLE(cfg->period);
  pwm_clear_flag(pwmp);
  for (unsigned i = 0U; (i < 1000U) && !pwm_is_flag(pwmp); i++) {
  }
  pwmp->pwmx->CLOCK_DIV = PWM_DIVIDER(divider);
  pwmp->pwmx->CONFIG    = CH5_PWMX_16BIT;
  pwmp->pwmx->POLAR     = polarity;
  pwmp->pwmx->OUT_EN    = outputs;

  if ((cfg->enabled_events & PWM_EVENT_PERIOD) != 0U) {
    pwm_lld_enable_interrupt(pwmp);
  }

  return false;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH5_PWM_USE_PWMX || defined(__DOXYGEN__)
/**
 * @brief   PWMX interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH5_PWMX_HANDLER) {

  CH_IRQ_PROLOGUE();

  pwm_lld_serve_interrupt(&PWMDX);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level PWM driver initialization.
 *
 * @notapi
 */
void pwm_lld_init(void) {

#if CH5_PWM_USE_PWMX
  pwmObjectInit(&PWMDX);
  PWMDX.channels = PWM_CHANNELS;
  PWMDX.pwmx     = PWMX;
#endif
}

/**
 * @brief   Configures and activates the PWM peripheral.
 * @note    The outputs of the enabled channels are at the inactive level until
 *          a pulse width is set.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t pwm_lld_start(hal_pwm_driver_c *pwmp) {
  const hal_pwm_config_t *cfg;

  cfg = (const hal_pwm_config_t *)pwmp->config;
  if (cfg == NULL) {
    cfg = pwm_lld_selcfg(pwmp, 0U);
  }
  if ((cfg == NULL) || pwm_lld_configure(pwmp, cfg)) {
    return HAL_RET_CONFIG_ERROR;
  }
  pwmp->config = cfg;

  pficEnableVector(CH5_PWMX_NUMBER, CH5_IRQ_PWMX_PRIORITY);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the PWM peripheral.
 * @note    The pads return to the state of the GPIO output.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 *
 * @notapi
 */
void pwm_lld_stop(hal_pwm_driver_c *pwmp) {

  pwm_set_interrupt(pwmp, false);
  pwmp->pwmx->OUT_EN = 0U;
  pwmp->pwmx->POLAR  = 0U;
  pwmp->pwmx->CONFIG = 0U;
  pwm_clear_flag(pwmp);
  pwmp->pending      = 0U;
  pficDisableVector(CH5_PWMX_NUMBER);
}

/**
 * @brief   Applies a driver configuration.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] config    pointer to the configuration, @p NULL for the default
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_pwm_config_t *pwm_lld_setcfg(hal_pwm_driver_c *pwmp,
                                       const hal_pwm_config_t *config) {

  if (config == NULL) {
    return pwm_lld_selcfg(pwmp, 0U);
  }

  /* Live reconfiguration, all the channels are disabled.*/
  if ((pwmp->state == HAL_DRV_STATE_READY) &&
      pwm_lld_configure(pwmp, config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects a predefined driver configuration.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] cfgnum    configuration number
 * @return              The configuration in use.
 * @retval NULL         if the configuration is not valid.
 *
 * @notapi
 */
const hal_pwm_config_t *pwm_lld_selcfg(hal_pwm_driver_c *pwmp,
                                       unsigned cfgnum) {

#if PWM_USE_CONFIGURATIONS == TRUE
  extern const pwm_configurations_t pwm_configurations;

  if (cfgnum >= pwm_configurations.cfgsnum) {
    return NULL;
  }

  return pwm_lld_setcfg(pwmp, &pwm_configurations.cfgs[cfgnum]);
#else

  if (cfgnum != 0U) {
    return NULL;
  }

  return pwm_lld_setcfg(pwmp, &pwm_default_config);
#endif
}

/**
 * @brief   Follows a change of the driver callback.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] cb        new callback or @p NULL
 *
 * @notapi
 */
void pwm_lld_set_callback(hal_pwm_driver_c *pwmp, drv_cb_t cb) {

  (void)pwmp;
  (void)cb;
}

/**
 * @brief   Changes the period of the PWM peripheral.
 * @note    The function has effect at the next cycle start, like a new pulse
 *          width. The unit uses a new cycle value at once, and if the counter
 *          is already beyond it then that cycle lasts 65536 ticks more. So the
 *          interrupt handler writes it. The new period must be longer than the
 *          latency of the interrupt.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] period    new cycle time in ticks, from 2 to 65535
 *
 * @notapi
 */
void pwm_lld_change_period(hal_pwm_driver_c *pwmp, pwmcnt_t period) {

  chDbgAssert((period >= PWM_MIN_PERIOD) && (period <= PWM_MAX_PERIOD),
              "invalid period");

  pwmp->pending = PWM_CYCLE(period);
  pwm_lld_enable_interrupt(pwmp);
}

/**
 * @brief   Enables a PWM channel.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] channel   PWM channel identifier
 * @param[in] width     PWM pulse width in ticks
 *
 * @notapi
 */
void pwm_lld_enable_channel(hal_pwm_driver_c *pwmp,
                            pwmchannel_t channel,
                            pwmcnt_t width) {

  pwm_lld_set_width(pwmp, channel, width);
}

/**
 * @brief   Disables a PWM channel.
 * @note    The output goes to the inactive level at the next cycle start.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] channel   PWM channel identifier
 *
 * @notapi
 */
void pwm_lld_disable_channel(hal_pwm_driver_c *pwmp, pwmchannel_t channel) {

  pwm_lld_set_width(pwmp, channel, 0U);
}

/**
 * @brief   Enables PWM event notifications.
 * @note    Only @p PWM_EVENT_PERIOD is supported.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] events    events mask
 *
 * @notapi
 */
void pwm_lld_enable_events(hal_pwm_driver_c *pwmp, pwm_events_t events) {

  chDbgAssert((events & ~PWM_EVENT_PERIOD) == 0U, "unsupported events");

  if ((events & PWM_EVENT_PERIOD) != 0U) {
    pwm_lld_enable_interrupt(pwmp);
  }
}

/**
 * @brief   Disables PWM event notifications.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 * @param[in] events    events mask
 *
 * @notapi
 */
void pwm_lld_disable_events(hal_pwm_driver_c *pwmp, pwm_events_t events) {

  /* A new period still needs the interrupt.*/
  if (((events & PWM_EVENT_PERIOD) != 0U) && (pwmp->pending == 0U)) {
    pwm_set_interrupt(pwmp, false);
  }
}

/**
 * @brief   Shared IRQ handler.
 *
 * @param[in] pwmp      pointer to a @p hal_pwm_driver_c object
 *
 * @notapi
 */
void pwm_lld_serve_interrupt(hal_pwm_driver_c *pwmp) {
  pwm_events_t events = PWM_EVENT_PERIOD;

  chSysLockFromISR();
  if (pwm_is_interrupt(pwmp) && pwm_is_flag(pwmp)) {
    if (pwmp->pending != 0U) {
      pwmp->pwmx->CYCLE = pwmp->pending;
      pwmp->pending     = 0U;
    }
    pwm_clear_flag(pwmp);
    if ((pwmp->enabled_events & events) != 0U) {
      _pwm_isr_invoke_cb_i(pwmp, events);
    }
    else {
      pwm_set_interrupt(pwmp, false);
    }
  }
  chSysUnlockFromISR();
}

#endif /* HAL_USE_PWM */

/** @} */
