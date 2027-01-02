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
 * @file    TMRv1/hal_gpt_lld.h
 * @brief   CH5xx GPT subsystem low level driver header.
 * @note    The timers have no prescaler, they count HCLK. The driver converts
 *          the intervals, the frequency must divide HCLK exactly.
 *
 * @addtogroup HAL_GPT
 * @{
 */

#ifndef HAL_GPT_LLD_H
#define HAL_GPT_LLD_H

#if HAL_USE_GPT || defined(__DOXYGEN__)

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
 * @brief   GPTD0 driver enable switch.
 * @details If set to @p TRUE the support for GPTD0 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_GPT_USE_TMR0) || defined(__DOXYGEN__)
#define CH5_GPT_USE_TMR0                    FALSE
#endif

/**
 * @brief   GPTD1 driver enable switch.
 * @details If set to @p TRUE the support for GPTD1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_GPT_USE_TMR1) || defined(__DOXYGEN__)
#define CH5_GPT_USE_TMR1                    FALSE
#endif

/**
 * @brief   GPTD2 driver enable switch.
 * @details If set to @p TRUE the support for GPTD2 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_GPT_USE_TMR2) || defined(__DOXYGEN__)
#define CH5_GPT_USE_TMR2                    FALSE
#endif

/**
 * @brief   GPTD3 driver enable switch.
 * @details If set to @p TRUE the support for GPTD3 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_GPT_USE_TMR3) || defined(__DOXYGEN__)
#define CH5_GPT_USE_TMR3                    FALSE
#endif

/**
 * @brief   TMR interrupt priority level setting.
 * @details The priority is shared by all the TMR units.
 * @note    The default is 5.
 */
#if !defined(CH5_IRQ_TMR_PRIORITY) || defined(__DOXYGEN__)
#define CH5_IRQ_TMR_PRIORITY                5
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH5_IRQ_TMR_PRIORITY)
#error "invalid CH5_IRQ_TMR_PRIORITY"
#endif

#if !CH5_GPT_USE_TMR0 && !CH5_GPT_USE_TMR1 &&                              \
    !CH5_GPT_USE_TMR2 && !CH5_GPT_USE_TMR3
#error "GPT driver activated but no TMR peripheral assigned"
#endif

/* Checks on allocation of TMRx units.*/
#if CH5_GPT_USE_TMR0
#if !CH5_HAS_TMR0
#error "TMR0 not present in the selected device"
#endif
#if defined(CH5_TMR0_IS_USED)
#error "GPTD0 requires TMR0 but the timer is already used"
#else
#define CH5_TMR0_IS_USED
#endif
#endif

#if CH5_GPT_USE_TMR1
#if !CH5_HAS_TMR1
#error "TMR1 not present in the selected device"
#endif
#if defined(CH5_TMR1_IS_USED)
#error "GPTD1 requires TMR1 but the timer is already used"
#else
#define CH5_TMR1_IS_USED
#endif
#endif

#if CH5_GPT_USE_TMR2
#if !CH5_HAS_TMR2
#error "TMR2 not present in the selected device"
#endif
#if defined(CH5_TMR2_IS_USED)
#error "GPTD2 requires TMR2 but the timer is already used"
#else
#define CH5_TMR2_IS_USED
#endif
#endif

#if CH5_GPT_USE_TMR3
#if !CH5_HAS_TMR3
#error "TMR3 not present in the selected device"
#endif
#if defined(CH5_TMR3_IS_USED)
#error "GPTD3 requires TMR3 but the timer is already used"
#else
#define CH5_TMR3_IS_USED
#endif
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

#define gpt_lld_config_fields                                               \
  /* Dummy configuration, it is not needed.*/                               \
  uint32_t                  dummy

#define gpt_lld_driver_fields                                               \
  /* Pointer to the timer registers block.*/                                \
  CH5_TMR_TypeDef          *tmr;                                            \
  /* Interrupt number.*/                                                    \
  uint32_t                  irq;                                            \
  /* HCLK cycles in a tick.*/                                               \
  uint32_t                  divider;                                        \
  /* Current interval in ticks.*/                                           \
  gptcnt_t                  interval;                                       \
  /* End value to be written at the end of the cycle, zero if none.*/       \
  uint32_t                  pending

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Returns the interval of GPT peripheral.
 * @pre     The GPT unit must be running in continuous mode.
 *
 * @param[in] gptp      pointer to a @p hal_gpt_driver_c object
 * @return              The current interval.
 *
 * @notapi
 */
#define gpt_lld_get_interval(gptp) ((gptp)->interval)

/**
 * @brief   Returns the counter value of GPT peripheral.
 * @pre     The GPT unit must be running in continuous mode.
 * @note    The nature of the counter is not defined, it may count upward
 *          or downward, it could be continuously running or not.
 *
 * @param[in] gptp      pointer to a @p hal_gpt_driver_c object
 * @return              The current counter value.
 *
 * @notapi
 */
#define gpt_lld_get_counter(gptp)                                           \
  ((gptcnt_t)((gptp)->tmr->COUNT / (gptp)->divider))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_GPT_USE_TMR0 && !defined(__DOXYGEN__)
extern hal_gpt_driver_c GPTD0;
#endif

#if CH5_GPT_USE_TMR1 && !defined(__DOXYGEN__)
extern hal_gpt_driver_c GPTD1;
#endif

#if CH5_GPT_USE_TMR2 && !defined(__DOXYGEN__)
extern hal_gpt_driver_c GPTD2;
#endif

#if CH5_GPT_USE_TMR3 && !defined(__DOXYGEN__)
extern hal_gpt_driver_c GPTD3;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void gpt_lld_init(void);
  msg_t gpt_lld_start(hal_gpt_driver_c *gptp);
  void gpt_lld_stop(hal_gpt_driver_c *gptp);
  const hal_gpt_config_t *gpt_lld_setcfg(hal_gpt_driver_c *gptp,
                                         const hal_gpt_config_t *config);
  const hal_gpt_config_t *gpt_lld_selcfg(hal_gpt_driver_c *gptp,
                                         unsigned cfgnum);
  void gpt_lld_set_callback(hal_gpt_driver_c *gptp, drv_cb_t cb);
  msg_t gpt_lld_start_timer(hal_gpt_driver_c *gptp, gptcnt_t interval);
  msg_t gpt_lld_change_interval(hal_gpt_driver_c *gptp, gptcnt_t interval);
  void gpt_lld_stop_timer(hal_gpt_driver_c *gptp);
  msg_t gpt_lld_polled_delay(hal_gpt_driver_c *gptp, gptcnt_t interval);
  void gpt_lld_serve_interrupt(hal_gpt_driver_c *gptp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_GPT */

#endif /* HAL_GPT_LLD_H */

/** @} */
