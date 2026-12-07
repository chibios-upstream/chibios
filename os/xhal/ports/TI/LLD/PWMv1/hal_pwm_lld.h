/*
    T3 Gemstone - Copyright (C) 2026 T3 Foundation (https://t3vakfi.org).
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
 * @file    PWMv1/hal_pwm_lld.h
 * @brief   AM67 (J722S) PWM-output subsystem low level driver header.
 * @details Covers two structurally different IP blocks under one XHAL PWM
 *          class, because only one hal_pwm_lld.h can exist per build:
 *
 *          - eHRPWM (EPWM0/EPWM1 -> PWMD1/PWMD2): the ti,am3352-ehrpwm IP,
 *            16-bit registers, up-count PWM (HIGH at counter zero, LOW at
 *            its compare), two outputs (A, B) per instance sharing one time
 *            base but independent compares. Its prescaler is a coarse
 *            two-stage tree (HSPCLKDIV in {1,2,4,6,8,10,12,14}, CLKDIV a
 *            power of two up to 128, unlike STM32's flexible single
 *            divider), so an arbitrary @p hal_pwm_config_t::frequency is
 *            approximated by the closest achievable combination rather
 *            than hit exactly.
 *          - eCAP (ECAP0/1/2 -> PWMD3/4/5) run in APWM mode: a different
 *            IP entirely (32-bit TSCTR/CAP1-4, no prescaler -- fck is
 *            fixed at @p AM67_ECAP_CLOCK), one output per instance, no A/B
 *            pair. Since there is no prescaler to approximate with, a
 *            configuration is accepted only if its
 *            @p hal_pwm_config_t::frequency equals @p AM67_ECAP_CLOCK.
 *
 *          Both were checked against the J722S register descriptions and
 *          the Linux pwm-tiehrpwm and pwm-tiecap drivers.
 *          @p hal_pwm_driver_c::period and the @p width passed to
 *          @p pwmEnableChannel() are in @p hal_pwm_config_t::frequency
 *          ticks, same contract as every other PWM LLD. For eHRPWM every
 *          write is rescaled to the TBCLK actually reached (see
 *          @p actual_tbclk), since the coarse prescaler rarely hits the
 *          requested frequency exactly.
 *          @p PWM_CHANNELS is 2 (the eHRPWM maximum); eCAP instances have
 *          one channel.
 *          No interrupt is served: configurations with enabled events are
 *          rejected and no callback is ever invoked.
 *          The driver owns the module exclusively while it is started, no
 *          Linux user may drive it. The module power, the functional
 *          clocks, the eHRPWM time-base clock gate and the pads are set up
 *          by the A53 side before the start, see hal_pwm_lld.c.
 *
 * @addtogroup PWM
 * @{
 */

#ifndef HAL_PWM_LLD_H
#define HAL_PWM_LLD_H

#if (HAL_USE_PWM == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Number of PWM channels per instance (outputs A and B).
 * @note    Only meaningful for eHRPWM instances; eCAP instances only ever
 *          populate channel 0.
 */
#define PWM_CHANNELS                        AM67_EPWM_CHANNELS

/* Register offsets, eHRPWM (16-bit registers) *******************************/

#define EPWM_TBCTL              0x00U   /* Time-base control.                 */
#define EPWM_TBCTR              0x08U   /* Time-base counter.                 */
#define EPWM_TBPRD              0x0AU   /* Time-base period.                  */
#define EPWM_CMPCTL             0x0EU   /* Compare control (reset = shadow).  */
#define EPWM_CMPA               0x12U   /* Counter-compare A (15:0).          */
#define EPWM_CMPB               0x14U   /* Counter-compare B (15:0).          */
#define EPWM_AQCTLA             0x16U   /* Action qualifier, output A.        */
#define EPWM_AQCTLB             0x18U   /* Action qualifier, output B.        */
#define EPWM_AQSFRC             0x1AU   /* Action qualifier software force.   */
#define EPWM_AQCSFRC            0x1CU   /* Continuous software force.         */

/* CMPCTL fields: LOADAMODE[1:0], LOADBMODE[3:2], SHDWAMODE[4], SHDWBMODE[6].
   All-zero = shadow mode for both compares, loading into the active register
   at CTR=ZERO. That is also the reset value, but this driver programs it
   explicitly rather than inheriting whatever the previous owner of the
   module left in it.*/
#define EPWM_CMPCTL_SHADOW_LOAD_ZERO    0x0000U

/* TBCTL fields.*/
#define EPWM_TBCTL_CTRMODE_UP           (0U << 0)   /* Count up.              */
#define EPWM_TBCTL_CTRMODE_STOP         (3U << 0)   /* Stop-freeze.           */
#define EPWM_TBCTL_HSPCLKDIV_SHIFT      7U
#define EPWM_TBCTL_CLKDIV_SHIFT         10U

/* Action qualifier value for up-count PWM on output A: set HIGH at ZERO
   (ZRO[1:0]=2), clear LOW on the up-count CMPA match (CAU[5:4]=1) -> 0x0012.*/
#define EPWM_AQCTLA_UP_PWM              ((2U << 0) | (1U << 4))

/* Same for output B: set HIGH at ZERO (ZRO[1:0]=2), clear LOW on the
   up-count CMPB match (CBU[9:8]=1) -> 0x0102.*/
#define EPWM_AQCTLB_UP_PWM              ((2U << 0) | (1U << 8))

/* AQSFRC field RLDCSF[7:6]: when a write to AQCSFRC takes effect. 3 is at
   once, the reset value 0 defers it to the next counter zero.*/
#define EPWM_AQSFRC_RLDCSF_IMMEDIATE    (3U << 6)

/* AQCSFRC continuous software force fields: CSFA[1:0], CSFB[3:2].*/
#define EPWM_AQCSFRC_CSFA_MASK          0x0003U
#define EPWM_AQCSFRC_CSFA_LOW           0x0001U
#define EPWM_AQCSFRC_CSFB_MASK          0x000CU
#define EPWM_AQCSFRC_CSFB_LOW           0x0004U

/* Register offsets and fields, eCAP ******************************************/

#define ECAP_TSCTR              0x00U   /* Time-stamp counter (32-bit).       */
#define ECAP_CAP1               0x08U   /* APWM active period  (32-bit).      */
#define ECAP_CAP2               0x0CU   /* APWM active compare (32-bit).      */
#define ECAP_CAP3               0x10U   /* APWM shadow period  (32-bit).      */
#define ECAP_CAP4               0x14U   /* APWM shadow compare (32-bit).      */
#define ECAP_ECCTL2             0x2AU   /* Capture control 2 (16-bit).        */

#define ECAP_ECCTL2_TSCTR_FREERUN       (1U << 4)
#define ECAP_ECCTL2_SYNC_SEL_DISA       ((1U << 6) | (1U << 7))
#define ECAP_ECCTL2_APWM_MODE           (1U << 9)
#define ECAP_ECCTL2_APWM_POL_LOW        (1U << 10)

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @brief   PWMD1 driver enable switch.
 * @details If set to @p TRUE the support for EPWM0 is included.
 */
#if !defined(AM67_PWM_USE_EPWM0) || defined(__DOXYGEN__)
#define AM67_PWM_USE_EPWM0    FALSE
#endif

/**
 * @brief   PWMD2 driver enable switch.
 * @details If set to @p TRUE the support for EPWM1 is included.
 */
#if !defined(AM67_PWM_USE_EPWM1) || defined(__DOXYGEN__)
#define AM67_PWM_USE_EPWM1    FALSE
#endif

/**
 * @brief   PWMD3 driver enable switch.
 * @details If set to @p TRUE the support for ECAP0 (in APWM mode) is
 *          included.
 */
#if !defined(AM67_PWM_USE_ECAP0) || defined(__DOXYGEN__)
#define AM67_PWM_USE_ECAP0    FALSE
#endif

/**
 * @brief   PWMD4 driver enable switch.
 * @details If set to @p TRUE the support for ECAP1 (in APWM mode) is
 *          included.
 */
#if !defined(AM67_PWM_USE_ECAP1) || defined(__DOXYGEN__)
#define AM67_PWM_USE_ECAP1    FALSE
#endif

/**
 * @brief   PWMD5 driver enable switch.
 * @details If set to @p TRUE the support for ECAP2 (in APWM mode) is
 *          included.
 */
#if !defined(AM67_PWM_USE_ECAP2) || defined(__DOXYGEN__)
#define AM67_PWM_USE_ECAP2    FALSE
#endif

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if (AM67_PWM_USE_EPWM0 == TRUE) && (AM67_HAS_EPWM0 == FALSE)
#error "EPWM0 not present in the selected device"
#endif

#if (AM67_PWM_USE_EPWM1 == TRUE) && (AM67_HAS_EPWM1 == FALSE)
#error "EPWM1 not present in the selected device"
#endif

#if (AM67_PWM_USE_ECAP0 == TRUE) && (AM67_HAS_ECAP0 == FALSE)
#error "ECAP0 not present in the selected device"
#endif

#if (AM67_PWM_USE_ECAP1 == TRUE) && (AM67_HAS_ECAP1 == FALSE)
#error "ECAP1 not present in the selected device"
#endif

#if (AM67_PWM_USE_ECAP2 == TRUE) && (AM67_HAS_ECAP2 == FALSE)
#error "ECAP2 not present in the selected device"
#endif

#if (AM67_PWM_USE_EPWM0 == FALSE) && (AM67_PWM_USE_EPWM1 == FALSE) &&      \
    (AM67_PWM_USE_ECAP0 == FALSE) && (AM67_PWM_USE_ECAP1 == FALSE) &&      \
    (AM67_PWM_USE_ECAP2 == FALSE)
#error "PWM driver activated but no EPWM/ECAP peripheral assigned"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Low level fields of the PWM driver structure.
 */
#define pwm_lld_driver_fields                                               \
  /* Registers base address (EPWMx or ECAPx).*/                             \
  uint32_t                  base;                                           \
  /* True for an ECAP instance, false for an eHRPWM instance -- the two     \
     have unrelated register maps, see the file header.*/                   \
  bool                      is_ecap;                                        \
  /* Resolved TBCTL HSPCLKDIV/CLKDIV prescale field bits, from the          \
     closest-match search of each configuration. Meaningless (zero) for     \
     an ECAP instance, which has no prescaler.*/                            \
  uint16_t                  tbctl_presc;                                    \
  /* TBCLK actually reached by tbctl_presc, in Hz -- eHRPWM's prescaler is  \
     a coarse 64-combination tree (see epwm_find_prescale()) and rarely     \
     lands on config->frequency exactly. period/width are rescaled from     \
     config->frequency ticks to this rate before every register write,      \
     so the caller-facing contract ("ticks at config->frequency") holds     \
     despite the hardware approximation. Meaningless (zero) for an ECAP     \
     instance: no prescaler, its configurations must use AM67_ECAP_CLOCK    \
     as their frequency.*/                                                  \
  uint32_t                  actual_tbclk

/**
 * @brief   Low level fields of the PWM configuration structure.
 * @details No AM67-specific configuration fields: the standard @p frequency,
 *          @p period and per-channel @p mode already cover this driver.
 */
#define pwm_lld_config_fields

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if (AM67_PWM_USE_EPWM0 == TRUE) && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMD1;
#endif

#if (AM67_PWM_USE_EPWM1 == TRUE) && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMD2;
#endif

#if (AM67_PWM_USE_ECAP0 == TRUE) && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMD3;
#endif

#if (AM67_PWM_USE_ECAP1 == TRUE) && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMD4;
#endif

#if (AM67_PWM_USE_ECAP2 == TRUE) && !defined(__DOXYGEN__)
extern hal_pwm_driver_c PWMD5;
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
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_PWM == TRUE */

#endif /* HAL_PWM_LLD_H */

/** @} */
