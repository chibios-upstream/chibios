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
 * @file    TRNGv1/hal_trng_lld.c
 * @brief   RP2350 TRNG subsystem low level driver source.
 * @note    The original RP2350 TRNG driver for ChibiOS was made for .NET
 *          nanoFramework by Laurent Ellerbach and José Simões. This is a
 *          separate implementation, written from the datasheet.
 *
 * @addtogroup TRNG
 * @{
 */

#include "hal.h"

#if HAL_USE_TRNG || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/**
 * @brief   Maximum duration of a TRNG block reset in microseconds.
 */
#define TRNG_RESET_TIMEOUT_US               1000U

/**
 * @brief   Status flags ending a collection.
 */
#define TRNG_ISR_ANY                        (TRNG_ISR_VN_ERR        |       \
                                             TRNG_ISR_CRNGT_ERR     |       \
                                             TRNG_ISR_AUTOCORR_ERR  |       \
                                             TRNG_ISR_EHR_VALID)

/**
 * @brief   Number of words produced by a collection.
 */
#define TRNG_EHR_WORDS                      6U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   TRNGD1 driver identifier.
 */
#if RP_TRNG_USE_TRNG1 || defined(__DOXYGEN__)
TRNGDriver TRNGD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Default configuration.
 */
static const TRNGConfig default_cfg = {
  .rnd_src_sel  = 0U,
  .sample_cnt1  = RP_TRNG_SAMPLE_CNT
};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Checks a configuration.
 *
 * @param[in] config    pointer to the @p TRNGConfig object
 * @return              The check result.
 * @retval false        if the configuration is not valid.
 * @retval true         if the configuration is valid.
 */
static bool trng_lld_is_valid_config(const TRNGConfig *config) {

  return (config->rnd_src_sel <= TRNG_CONFIG_RND_SRC_SEL_Msk) &&
         (config->sample_cnt1 > 0U);
}

/**
 * @brief   Checks if a time interval elapsed.
 * @note    In polling loops this has to be evaluated before the condition
 *          waited for. A thread preempted between the two then sees the
 *          condition, not a timeout.
 *
 * @param[in] start     TIMER0 count at the beginning of the interval
 * @param[in] us        interval in microseconds
 * @return              The check result.
 */
static bool trng_lld_is_elapsed(uint32_t start, uint32_t us) {

  return (uint32_t)(TIMER0->TIMERAWL - start) > us;
}

/**
 * @brief   Resets the TRNG block and applies the current configuration.
 * @details After the reset the random source is stopped, there are no
 *          collected bits and all the health checks are enabled. This is
 *          also the only way to clear an autocorrelation error, the TRNG
 *          does not work until then.
 *
 * @param[in] trngp     pointer to the @p TRNGDriver object
 * @return              The operation status.
 * @retval false        if the TRNG is ready.
 * @retval true         if the TRNG did not come out of the reset state, its
 *                      registers must not be accessed.
 */
static bool trng_lld_reset(TRNGDriver *trngp) {
  const TRNGConfig *config = (const TRNGConfig *)trngp->config;
  uint32_t start;
  bool timeout;

  /* Note, rp_peripheral_unreset() is not used because it waits forever.*/
  rp_peripheral_reset(RESETS_ALLREG_TRNG);
  RESETS->CLR.RESET = RESETS_ALLREG_TRNG;

  start = TIMER0->TIMERAWL;
  do {
    timeout = trng_lld_is_elapsed(start, TRNG_RESET_TIMEOUT_US);
    if ((RESETS->RESET_DONE & RESETS_ALLREG_TRNG) != 0U) {
      trngp->trng->CONFIG      = config->rnd_src_sel;
      trngp->trng->SAMPLE_CNT1 = config->sample_cnt1;

      return false;
    }
  } while (!timeout);

  return true;
}

/**
 * @brief   Waits for the end of a collection.
 *
 * @param[in] trngp     pointer to the @p TRNGDriver object
 * @return              The status flags.
 * @retval 0            if the collection did not end in time.
 */
static uint32_t trng_lld_wait(TRNGDriver *trngp) {
  uint32_t start, isr;
  bool timeout;

  start = TIMER0->TIMERAWL;
  do {
    timeout = trng_lld_is_elapsed(start, RP_TRNG_DATA_TIMEOUT_US);
    isr     = trngp->trng->ISR & TRNG_ISR_ANY;
  } while ((isr == 0U) && !timeout);

  return isr;
}

/**
 * @brief   Waits for a collection accepted by the health checks.
 * @details Rejected collections are repeated after resetting the TRNG.
 *
 * @param[in] trngp     pointer to the @p TRNGDriver object
 * @return              The operation status.
 * @retval false        if there is random data in the @p EHR_DATA registers.
 * @retval true         if an HW error occurred.
 */
static bool trng_lld_collect(TRNGDriver *trngp) {
  unsigned attempts;

  attempts = RP_TRNG_COLLECT_ATTEMPTS;
  while (true) {
    uint32_t isr;

    isr = trng_lld_wait(trngp);
    if (isr == TRNG_ISR_EHR_VALID) {
      return false;
    }

    /* A timeout is not a rejection, the random source is not working.*/
    attempts--;
    if ((isr == 0U) || (attempts == 0U)) {
      return true;
    }

    if (trng_lld_reset(trngp)) {
      return true;
    }
    trngp->trng->RND_SOURCE_ENABLE = TRNG_RND_SOURCE_ENABLE_EN;
  }
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level TRNG driver initialization.
 *
 * @notapi
 */
void trng_lld_init(void) {

#if RP_TRNG_USE_TRNG1
  /* Driver initialization.*/
  trngObjectInit(&TRNGD1);
  TRNGD1.trng = TRNG;
#endif
}

/**
 * @brief   Configures and activates the TRNG peripheral.
 * @note    The random source is only enabled while generating.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS      if the TRNG has been activated.
 * @retval HAL_RET_HW_FAILURE   if the TRNG did not come out of reset.
 *
 * @notapi
 */
msg_t trng_lld_start(TRNGDriver *trngp) {

  chDbgCheck(trngp != NULL);

  chDbgAssert(trngp->config != NULL, "config missing");

  if (trng_lld_reset(trngp)) {
    rp_peripheral_reset(RESETS_ALLREG_TRNG);
    return HAL_RET_HW_FAILURE;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the TRNG peripheral.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 *
 * @notapi
 */
void trng_lld_stop(TRNGDriver *trngp) {

  chDbgCheck(trngp != NULL);

  if (trngp->state != HAL_DRV_STATE_STOP) {
    /* This also stops the random source.*/
    rp_peripheral_reset(RESETS_ALLREG_TRNG);
  }
}

/**
 * @brief   Applies a configuration.
 * @note    The configuration is written in the registers by the next
 *          @p trng_lld_generate(), there is nothing to do here.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     config        Pointer to the configuration structure.
 * @return                      The accepted configuration or @p NULL.
 *
 * @notapi
 */
const TRNGConfig *trng_lld_setcfg(TRNGDriver *trngp,
                                  const TRNGConfig *config) {

  chDbgCheck(trngp != NULL);
  (void)trngp;

  if ((config == NULL) || !trng_lld_is_valid_config(config)) {
    return NULL;
  }

  return config;
}

/**
 * @brief   Selects one of the predefined configurations.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     cfgnum        Configuration selector.
 * @return                      The selected configuration or @p NULL.
 *
 * @notapi
 */
const TRNGConfig *trng_lld_selcfg(TRNGDriver *trngp, unsigned cfgnum) {

  chDbgCheck(trngp != NULL);
  (void)trngp;

  if (cfgnum == 0U) {
    return &default_cfg;
  }

  return NULL;
}

/**
 * @brief   True random numbers generator.
 * @details The TRNG collects 24 bytes at time. All its health checks (Von
 *          Neumann, CRNGT and autocorrelation) are active, rejected data is
 *          discarded and collected again.
 * @note    The function is blocking and performs polled waiting, see
 *          @p RP_TRNG_SAMPLE_CNT for the time required.
 * @note    In case of error the content of the output buffer is not valid.
 *
 * @param[in,out] trngp         Pointer to the TRNG driver instance.
 * @param[in]     size          Size of output buffer, zero is allowed and
 *                              generates nothing.
 * @param[out]    out           Output buffer.
 * @return                      The operation status.
 * @retval HAL_RET_SUCCESS      if random data has been generated.
 * @retval HAL_RET_HW_FAILURE   if an HW error occurred.
 *
 * @notapi
 */
msg_t trng_lld_generate(TRNGDriver *trngp, size_t size, uint8_t *out) {
  msg_t ret;

  chDbgCheck((trngp != NULL) && (out != NULL));

  if (size == 0U) {
    return HAL_RET_SUCCESS;
  }

  /* Starting from the reset state, no old data nor errors.*/
  if (trng_lld_reset(trngp)) {
    rp_peripheral_reset(RESETS_ALLREG_TRNG);
    return HAL_RET_HW_FAILURE;
  }
  trngp->trng->RND_SOURCE_ENABLE = TRNG_RND_SOURCE_ENABLE_EN;

  ret = HAL_RET_SUCCESS;
  do {
    uint32_t all;
    unsigned i;

    if (trng_lld_collect(trngp)) {
      ret = HAL_RET_HW_FAILURE;
      break;
    }

    /* The flag is cleared first because reading the last word starts the
       next collection. All the words have to be read.*/
    trngp->trng->ICR = TRNG_ICR_EHR_VALID;
    all = 0U;
    for (i = 0U; i < TRNG_EHR_WORDS; i++) {
      uint32_t r;
      unsigned j;

      r    = trngp->trng->EHR_DATA[i];
      all |= r;

      /* Writing in the output buffer.*/
      for (j = 0U; (j < sizeof (uint32_t)) && (size > 0U); j++) {
        *out++ = (uint8_t)r;
        r >>= 8;
        size--;
      }
    }

    /* The registers read as zero when there is no data, the health checks
       never accept such a value.*/
    if (all == 0U) {
      ret = HAL_RET_HW_FAILURE;
      break;
    }
  } while (size > 0U);

  /* Back to the reset state, stops the random source and discards the
     unused bits.*/
  rp_peripheral_reset(RESETS_ALLREG_TRNG);

  return ret;
}

#endif /* HAL_USE_TRNG */

/** @} */
