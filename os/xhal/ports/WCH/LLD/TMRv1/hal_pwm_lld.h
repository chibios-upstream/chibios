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
 * @file    TMRv1/hal_pwm_lld.h
 * @brief   CH5xx PWM subsystem low level driver header.
 * @note    The driver uses the PWMX unit with 16 bits. Channel 0 is the first
 *          output of the unit, PWM1 on the CH572 and CH570 and PWM4 on the
 *          other devices.
 * @note    The unit only has an interrupt for the cycle, there are no channel
 *          events.
 *
 * @addtogroup HAL_PWM
 * @{
 */

#ifndef HAL_PWM_LLD_H
#define HAL_PWM_LLD_H

#if HAL_USE_PWM || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of PWM channels.
 */
#define PWM_CHANNELS                        CH5_PWMX_CHANNELS

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   PWMDX driver enable switch.
 * @details If set to @p TRUE the support for PWMDX is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_PWM_USE_PWMX) || defined(__DOXYGEN__)
#define CH5_PWM_USE_PWMX                    FALSE
#endif

/**
 * @brief   PWMX interrupt priority level setting.
 * @note    The default is 5.
 */
#if !defined(CH5_IRQ_PWMX_PRIORITY) || defined(__DOXYGEN__)
#define CH5_IRQ_PWMX_PRIORITY               5
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH5_IRQ_PWMX_PRIORITY)
#error "invalid CH5_IRQ_PWMX_PRIORITY"
#endif

#if !CH5_PWM_USE_PWMX
#error "PWM driver activated but no PWMX peripheral assigned"
#endif

#if !CH5_HAS_PWMX
#error "PWMX not present in the selected device"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

#define pwm_lld_config_fields                                               \
  /* Dummy configuration, it is not needed.*/                               \
  uint32_t                  dummy

#define pwm_lld_driver_fields                                               \
  /* Pointer to the PWMX registers block.*/                                 \
  CH5_PWMX_TypeDef         *pwmx;                                           \
  /* Cycle value to be written at the start of a cycle, zero if none.*/     \
  uint32_t                  pending

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_PWM_USE_PWMX && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMDX;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void pwm_lld_init(void);
  msg_t pwm_lld_start(hal_pwm_driver_c *pwmp);
  void pwm_lld_stop(hal_pwm_driver_c *pwmp);
  const hal_pwm_config_t *pwm_lld_setcfg(hal_pwm_driver_c *pwmp,
                                         const hal_pwm_config_t *config);
  const hal_pwm_config_t *pwm_lld_selcfg(hal_pwm_driver_c *pwmp,
                                         unsigned cfgnum);
  void pwm_lld_set_callback(hal_pwm_driver_c *pwmp, drv_cb_t cb);
  void pwm_lld_change_period(hal_pwm_driver_c *pwmp, pwmcnt_t period);
  void pwm_lld_enable_channel(hal_pwm_driver_c *pwmp,
                              pwmchannel_t channel,
                              pwmcnt_t width);
  void pwm_lld_disable_channel(hal_pwm_driver_c *pwmp, pwmchannel_t channel);
  void pwm_lld_enable_events(hal_pwm_driver_c *pwmp, pwm_events_t events);
  void pwm_lld_disable_events(hal_pwm_driver_c *pwmp, pwm_events_t events);
  void pwm_lld_serve_interrupt(hal_pwm_driver_c *pwmp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_PWM */

#endif /* HAL_PWM_LLD_H */

/** @} */
