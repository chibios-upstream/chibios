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
 * @file    WDOGv1/hal_wdg_lld.c
 * @brief   CH5xx WDG subsystem low level driver source.
 * @details The unit counts HCLK / 131072 up from reset on, also while the
 *          driver is stopped. The driver only selects if the overflow of the
 *          counter resets the device. A reset of any kind disables that.
 *
 * @addtogroup WDG
 * @{
 */

#include "hal.h"

#if HAL_USE_WDG || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* The same code can take as long from flash as the safe access window of the
   CH587 is open.*/
#define WDG_RAM                 CC_NO_INLINE CC_SECTION(".ramtext")

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   WDG1 driver identifier.
 */
#if CH5_WDG_USE_WDOG || defined(__DOXYGEN__)
WDGDriver WDGD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Writes the watchdog control register.
 * @details The register ignores writes outside of a short window after the
 *          unlock sequence, so all interrupts are masked meanwhile.
 * @note    Bit 0 of a value read from the register can be set, writing it
 *          resets the device. Write constants only.
 *
 * @param[in] ctrl      value to be written
 * @return              The state of the reset enable bit after the write.
 */
static WDG_RAM bool wdg_lld_write_ctrl(uint8_t ctrl) {
  uint32_t saved;

  __asm__ volatile ("csrrci %0, mstatus, 8" __QINGKE_MASK_FENCE
                    : "=r" (saved) : : "memory");
  CH5_SAFE_ACCESS = 0x57U;
  CH5_SAFE_ACCESS = 0xA8U;
  __asm__ volatile ("nop\nnop" : : : "memory");
  CH5_RST_WDOG_CTRL = ctrl;
  CH5_SAFE_ACCESS = 0U;
  __asm__ volatile ("csrs mstatus, %0" : : "r" (saved & 8U) : "memory");

  return (bool)((CH5_RST_WDOG_CTRL & CH5_WDOG_RST_EN) != 0U);
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level WDG driver initialization.
 *
 * @notapi
 */
void wdg_lld_init(void) {

#if CH5_WDG_USE_WDOG
  wdgObjectInit(&WDGD1);
  WDGD1.count = 0U;
#endif
}

/**
 * @brief   Configures and activates the WDG peripheral.
 *
 * @param[in,out] wdgp  pointer to the @p WDGDriver object
 * @return              The operation status.
 * @retval HAL_RET_SUCCESS      if the watchdog is running.
 * @retval HAL_RET_HW_FAILURE   if the unit did not accept the command.
 *
 * @notapi
 */
msg_t wdg_lld_start(WDGDriver *wdgp) {

  chDbgAssert(wdgp->config != NULL, "config missing");

  /* The counter has been running, it can be about to overflow. The refresh
     comes first, and the shortest timeout is longer than the time up to the
     enable.*/
  chSysLock();
  wdg_lld_reset(wdgp);
  if (!wdg_lld_write_ctrl(CH5_WDOG_RST_EN)) {
    chSysUnlock();
    return HAL_RET_HW_FAILURE;
  }
  chSysUnlock();

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the WDG peripheral.
 *
 * @param[in,out] wdgp  pointer to the @p WDGDriver object
 *
 * @notapi
 */
void wdg_lld_stop(WDGDriver *wdgp) {
  bool enabled;

  (void)wdgp;

  enabled = wdg_lld_write_ctrl(0U);
  chDbgAssert(!enabled, "still enabled");
  (void)enabled;
}

/**
 * @brief   Applies a configuration.
 * @details A configuration applied to a running watchdog also refreshes it.
 *
 * @param[in,out] wdgp  pointer to the @p WDGDriver object
 * @param[in] config    pointer to the configuration structure
 * @return              The accepted configuration.
 * @retval NULL         if the configuration is missing or its timeout is not
 *                      possible.
 *
 * @notapi
 */
const WDGConfig *wdg_lld_setcfg(WDGDriver *wdgp, const WDGConfig *config) {

  if ((config == NULL) ||
      (config->ticks < CH5_WDG_TICKS_MIN) ||
      (config->ticks > CH5_WDG_TICKS_MAX)) {
    return NULL;
  }

  /* The counter overflows after 255.*/
  wdgp->count = (uint8_t)(CH5_WDG_TICKS_MAX - config->ticks);
  if (wdgp->state == HAL_DRV_STATE_READY) {
    wdg_lld_reset(wdgp);
  }

  return config;
}

/**
 * @brief   Selects one of the predefined configurations.
 * @details There are none, a timeout that fits depends on the application.
 *
 * @param[in] wdgp      pointer to the @p WDGDriver object
 * @param[in] cfgnum    configuration number
 * @return              The selected configuration.
 * @retval NULL         always.
 *
 * @notapi
 */
const WDGConfig *wdg_lld_selcfg(WDGDriver *wdgp, unsigned cfgnum) {

  (void)wdgp;
  (void)cfgnum;

  return NULL;
}

/**
 * @brief   Reloads WDG's counter.
 *
 * @param[in] wdgp      pointer to the @p WDGDriver object
 *
 * @notapi
 */
void wdg_lld_reset(WDGDriver *wdgp) {

  CH5_WDOG_COUNT = wdgp->count;
}

#endif /* HAL_USE_WDG */

/** @} */
