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
 * @file    TRNGv1/hal_trng_lld.h
 * @brief   RP2350 TRNG subsystem low level driver header.
 * @note    The original RP2350 TRNG driver for ChibiOS was made for .NET
 *          nanoFramework by Laurent Ellerbach and José Simões. This is a
 *          separate implementation, written from the datasheet.
 *
 * @addtogroup TRNG
 * @{
 */

#ifndef HAL_TRNG_LLD_H
#define HAL_TRNG_LLD_H

#if HAL_USE_TRNG || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    RP2350 configuration options
 * @{
 */
/**
 * @brief   TRNGD1 driver enable switch.
 * @details If set to @p TRUE the support for TRNGD1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(RP_TRNG_USE_TRNG1) || defined(__DOXYGEN__)
#define RP_TRNG_USE_TRNG1                   FALSE
#endif

/**
 * @brief   Sampling period of the default configuration.
 * @details Number of system clock cycles between two samples of the ring
 *          oscillator, it is the value of the @p SAMPLE_CNT1 register.
 * @note    Generating 24 bytes takes about 768 samples, 2ms with the default
 *          value and a 150MHz system clock.
 * @note    With small values the sampling can fall in step with the
 *          oscillator, the health checks then reject part of the data or all
 *          of it. The critical values depend on both frequencies.
 * @note    Data can pass the health checks and still be correlated. At
 *          150MHz this has been measured with 100, much less with 200 and
 *          not with 400.
 */
#if !defined(RP_TRNG_SAMPLE_CNT) || defined(__DOXYGEN__)
#define RP_TRNG_SAMPLE_CNT                  400
#endif

/**
 * @brief   Data available timeout in microseconds.
 * @details Maximum duration of a single collection of 24 bytes.
 * @note    The default is suitable for sampling periods up to about ten
 *          times @p RP_TRNG_SAMPLE_CNT, increase it for larger values or
 *          for slow system clocks.
 */
#if !defined(RP_TRNG_DATA_TIMEOUT_US) || defined(__DOXYGEN__)
#define RP_TRNG_DATA_TIMEOUT_US             100000
#endif

/**
 * @brief   Collection attempts before failing.
 * @details A collection rejected by the health checks is discarded and
 *          repeated, this is the number of consecutive rejections after
 *          which a failure is reported.
 */
#if !defined(RP_TRNG_COLLECT_ATTEMPTS) || defined(__DOXYGEN__)
#define RP_TRNG_COLLECT_ATTEMPTS            16
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(RP_HAS_TRNG)
#define RP_HAS_TRNG                         FALSE
#endif

#if RP_TRNG_USE_TRNG1 && !RP_HAS_TRNG
#error "TRNG not present in the selected device"
#endif

#if !RP_TRNG_USE_TRNG1
#error "TRNG driver activated but no TRNG peripheral assigned"
#endif

#if RP_TRNG_SAMPLE_CNT < 1
#error "invalid RP_TRNG_SAMPLE_CNT value"
#endif

#if (RP_TRNG_DATA_TIMEOUT_US < 1) || (RP_TRNG_DATA_TIMEOUT_US > 10000000)
#error "invalid RP_TRNG_DATA_TIMEOUT_US value"
#endif

#if RP_TRNG_COLLECT_ATTEMPTS < 1
#error "invalid RP_TRNG_COLLECT_ATTEMPTS value"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the TRNG configuration structure.
 */
#define trng_lld_config_fields                                              \
  /* Ring oscillator length selector, 0 (shortest) to 3 (longest).*/        \
  uint32_t                  rnd_src_sel;                                    \
  /* System clock cycles between two samples, cannot be zero.*/             \
  uint32_t                  sample_cnt1

/**
 * @brief   Low level fields of the TRNG driver structure.
 */
#define trng_lld_driver_fields                                              \
  /* Pointer to the TRNG registers block.*/                                 \
  TRNG_TypeDef              *trng

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if RP_TRNG_USE_TRNG1 && !defined(__DOXYGEN__)
extern TRNGDriver TRNGD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void trng_lld_init(void);
  msg_t trng_lld_start(TRNGDriver *trngp);
  void trng_lld_stop(TRNGDriver *trngp);
  const TRNGConfig *trng_lld_setcfg(TRNGDriver *trngp,
                                    const TRNGConfig *config);
  const TRNGConfig *trng_lld_selcfg(TRNGDriver *trngp, unsigned cfgnum);
  msg_t trng_lld_generate(TRNGDriver *trngp, size_t size, uint8_t *out);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_TRNG */

#endif /* HAL_TRNG_LLD_H */

/** @} */
