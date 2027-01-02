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
 * @file    WDOGv1/hal_wdg_lld.h
 * @brief   CH5xx WDG subsystem low level driver header.
 *
 * @addtogroup WDG
 * @{
 */

#ifndef HAL_WDG_LLD_H
#define HAL_WDG_LLD_H

#if HAL_USE_WDG || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @name    Watchdog time base
 * @{
 */
/**
 * @brief   HCLK cycles in a tick of the watchdog, the divider is fixed.
 */
#define CH5_WDG_TICK_CYCLES                 131072U

/**
 * @brief   Shortest timeout in ticks.
 * @details A refresh does not restart the current tick, so a timeout of one
 *          tick could end right after a refresh.
 */
#define CH5_WDG_TICKS_MIN                   2U

/**
 * @brief   Longest timeout in ticks, the counter has 8 bits.
 */
#define CH5_WDG_TICKS_MAX                   256U
/** @} */

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   WDGD1 driver enable switch.
 * @details If set to @p TRUE the support for the watchdog is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH5_WDG_USE_WDOG) || defined(__DOXYGEN__)
#define CH5_WDG_USE_WDOG                    FALSE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(CH5_HAS_WDOG)
#define CH5_HAS_WDOG                        FALSE
#endif

#if CH5_WDG_USE_WDOG && !CH5_HAS_WDOG
#error "WDOG not present in the selected device"
#endif

#if !CH5_WDG_USE_WDOG
#error "WDG driver activated but no WDG peripheral assigned"
#endif

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Converts a time into ticks of the watchdog.
 * @details The result is rounded up and has one more tick, because the
 *          current tick can be almost over at the refresh. The watchdog then
 *          never resets before this time. A result above
 *          @p CH5_WDG_TICKS_MAX is refused by the driver, so the longest time
 *          depends on @p CH5_HCLK: 557 ms at 60 MHz and 334 ms at 100 MHz.
 *
 * @param[in] msec      time in milliseconds
 * @return              The number of ticks.
 */
#define CH5_WDG_MS2TICKS(msec)                                              \
  ((uint32_t)((((uint64_t)(msec) * (uint64_t)CH5_HCLK) +                    \
               ((uint64_t)CH5_WDG_TICK_CYCLES * 1000U) - 1U) /              \
              ((uint64_t)CH5_WDG_TICK_CYCLES * 1000U)) + 1U)

/**
 * @brief   Low level fields of the WDG driver structure.
 * @details @p count is the counter value written by a refresh.
 */
#define wdg_lld_driver_fields                                               \
  uint8_t                   count

/**
 * @brief   Low level fields of the WDG configuration structure.
 * @details @p ticks is the timeout in ticks, from @p CH5_WDG_TICKS_MIN to
 *          @p CH5_WDG_TICKS_MAX, other values are refused. The reset comes
 *          @p ticks - 1 to @p ticks ticks after the last refresh.
 */
#define wdg_lld_config_fields                                               \
  uint32_t                  ticks

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH5_WDG_USE_WDOG && !defined(__DOXYGEN__)
extern WDGDriver WDGD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void wdg_lld_init(void);
  msg_t wdg_lld_start(WDGDriver *wdgp);
  void wdg_lld_stop(WDGDriver *wdgp);
  const WDGConfig *wdg_lld_setcfg(WDGDriver *wdgp, const WDGConfig *config);
  const WDGConfig *wdg_lld_selcfg(WDGDriver *wdgp, unsigned cfgnum);
  void wdg_lld_reset(WDGDriver *wdgp);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_WDG */

#endif /* HAL_WDG_LLD_H */

/** @} */
