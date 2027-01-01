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
 * @file    TMRv1/hal_icu_lld.h
 * @brief   CH5xx ICU subsystem low level driver header.
 * @note    The timers have no prescaler, they count HCLK. The driver converts
 *          the measures, the frequency must divide HCLK exactly.
 *
 * @addtogroup HAL_ICU
 * @{
 */

#ifndef HAL_ICU_LLD_H
#define HAL_ICU_LLD_H

#if HAL_USE_ICU || defined(__DOXYGEN__)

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
 * @brief   ICUD0 driver enable switch.
 * @details If set to @p TRUE the support for ICUD0 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_ICU_USE_TMR0) || defined(__DOXYGEN__)
#define CH5_ICU_USE_TMR0                    FALSE
#endif

/**
 * @brief   ICUD1 driver enable switch.
 * @details If set to @p TRUE the support for ICUD1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_ICU_USE_TMR1) || defined(__DOXYGEN__)
#define CH5_ICU_USE_TMR1                    FALSE
#endif

/**
 * @brief   ICUD2 driver enable switch.
 * @details If set to @p TRUE the support for ICUD2 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_ICU_USE_TMR2) || defined(__DOXYGEN__)
#define CH5_ICU_USE_TMR2                    FALSE
#endif

/**
 * @brief   ICUD3 driver enable switch.
 * @details If set to @p TRUE the support for ICUD3 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_ICU_USE_TMR3) || defined(__DOXYGEN__)
#define CH5_ICU_USE_TMR3                    FALSE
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

#if !CH5_ICU_USE_TMR0 && !CH5_ICU_USE_TMR1 &&                              \
    !CH5_ICU_USE_TMR2 && !CH5_ICU_USE_TMR3
#error "ICU driver activated but no TMR peripheral assigned"
#endif

/* Checks on allocation of TMRx units.*/
#if CH5_ICU_USE_TMR0
#if !CH5_HAS_TMR0
#error "TMR0 not present in the selected device"
#endif
#if defined(CH5_TMR0_IS_USED)
#error "ICUD0 requires TMR0 but the timer is already used"
#else
#define CH5_TMR0_IS_USED
#endif
#endif

#if CH5_ICU_USE_TMR1
#if !CH5_HAS_TMR1
#error "TMR1 not present in the selected device"
#endif
#if defined(CH5_TMR1_IS_USED)
#error "ICUD1 requires TMR1 but the timer is already used"
#else
#define CH5_TMR1_IS_USED
#endif
#endif

#if CH5_ICU_USE_TMR2
#if !CH5_HAS_TMR2
#error "TMR2 not present in the selected device"
#endif
#if defined(CH5_TMR2_IS_USED)
#error "ICUD2 requires TMR2 but the timer is already used"
#else
#define CH5_TMR2_IS_USED
#endif
#endif

#if CH5_ICU_USE_TMR3
#if !CH5_HAS_TMR3
#error "TMR3 not present in the selected device"
#endif
#if defined(CH5_TMR3_IS_USED)
#error "ICUD3 requires TMR3 but the timer is already used"
#else
#define CH5_TMR3_IS_USED
#endif
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

#define icu_lld_config_fields                                               \
  /* Longest time without an edge, in ticks, then the capture overflows.    \
     Zero selects the maximum, 0x1FFFFFF HCLK cycles.*/                     \
  icucnt_t                  timeout

#define icu_lld_driver_fields                                               \
  /* Pointer to the timer registers block.*/                                \
  CH5_TMR_TypeDef          *tmr;                                            \
  /* Interrupt number.*/                                                    \
  uint32_t                  irq;                                            \
  /* HCLK cycles in a tick.*/                                               \
  uint32_t                  divider;                                        \
  /* Level of the input during the pulse, as in the captured values.*/      \
  uint32_t                  active;                                         \
  /* Width of the latest pulse in HCLK cycles.*/                            \
  uint32_t                  pulse

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Returns the width of the latest pulse.
 *
 * @param[in] icup      pointer to the @p hal_icu_driver_c object
 * @return              The number of ticks.
 *
 * @notapi
 */
#define icu_lld_get_width(icup) ((icup)->width)

/**
 * @brief   Returns the width of the latest cycle.
 *
 * @param[in] icup      pointer to the @p hal_icu_driver_c object
 * @return              The number of ticks.
 *
 * @notapi
 */
#define icu_lld_get_period(icup) ((icup)->period)

/**
 * @brief   Check on notifications status.
 *
 * @param[in] icup      pointer to the @p hal_icu_driver_c object
 * @return              The notifications status.
 *
 * @notapi
 */
#define icu_lld_are_notifications_enabled(icup)                             \
  (bool)((icup)->tmr->INTER_EN != 0U)

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_ICU_USE_TMR0 && !defined(__DOXYGEN__)
extern hal_icu_driver_c ICUD0;
#endif

#if CH5_ICU_USE_TMR1 && !defined(__DOXYGEN__)
extern hal_icu_driver_c ICUD1;
#endif

#if CH5_ICU_USE_TMR2 && !defined(__DOXYGEN__)
extern hal_icu_driver_c ICUD2;
#endif

#if CH5_ICU_USE_TMR3 && !defined(__DOXYGEN__)
extern hal_icu_driver_c ICUD3;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void icu_lld_init(void);
  msg_t icu_lld_start(hal_icu_driver_c *icup);
  void icu_lld_stop(hal_icu_driver_c *icup);
  const hal_icu_config_t *icu_lld_setcfg(hal_icu_driver_c *icup,
                                         const hal_icu_config_t *config);
  const hal_icu_config_t *icu_lld_selcfg(hal_icu_driver_c *icup,
                                         unsigned cfgnum);
  void icu_lld_set_callback(hal_icu_driver_c *icup, drv_cb_t cb);
  void icu_lld_start_capture(hal_icu_driver_c *icup);
  bool icu_lld_wait_capture(hal_icu_driver_c *icup);
  void icu_lld_stop_capture(hal_icu_driver_c *icup);
  void icu_lld_enable_events(hal_icu_driver_c *icup, icu_events_t events);
  void icu_lld_disable_events(hal_icu_driver_c *icup, icu_events_t events);
  void icu_lld_serve_interrupt(hal_icu_driver_c *icup);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_ICU */

#endif /* HAL_ICU_LLD_H */

/** @} */
