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
 * @file    CH32V203/ch32_rcc.h
 * @brief   RCC helper driver header.
 * @note    This file requires definitions from the device header
 *          @p ch32v203.h.
 * @note    The generic operations modify registers shared by all the
 *          peripherals, each one does it within a critical zone: different
 *          drivers can be started and stopped by concurrent threads.
 *
 * @addtogroup CH32V203_RCC
 * @{
 */

#ifndef CH32_RCC_H
#define CH32_RCC_H

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @name    Generic RCC operations
 * @{
 */
/**
 * @brief   Enables the clock of one or more peripherals on the PB1 bus.
 * @note    The register is read back, the clock is running on return.
 *
 * @param[in] mask      PB1 peripherals mask
 * @param[in] lp        low power enable flag, not used by this device
 *
 * @api
 */
#define rccEnablePB1(mask, lp) {                                            \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB1PCENR |= (mask);                                                 \
  (void)RCC->APB1PCENR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
  (void)(lp);                                                               \
}

/**
 * @brief   Disables the clock of one or more peripherals on the PB1 bus.
 *
 * @param[in] mask      PB1 peripherals mask
 *
 * @api
 */
#define rccDisablePB1(mask) {                                               \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB1PCENR &= ~(mask);                                                \
  (void)RCC->APB1PCENR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
}

/**
 * @brief   Resets one or more peripherals on the PB1 bus.
 *
 * @param[in] mask      PB1 peripherals mask
 *
 * @api
 */
#define rccResetPB1(mask) {                                                 \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB1PRSTR |= (mask);                                                 \
  RCC->APB1PRSTR &= ~(mask);                                                \
  (void)RCC->APB1PRSTR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
}

/**
 * @brief   Enables the clock of one or more peripherals on the PB2 bus.
 * @note    The register is read back, the clock is running on return.
 *
 * @param[in] mask      PB2 peripherals mask
 * @param[in] lp        low power enable flag, not used by this device
 *
 * @api
 */
#define rccEnablePB2(mask, lp) {                                            \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB2PCENR |= (mask);                                                 \
  (void)RCC->APB2PCENR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
  (void)(lp);                                                               \
}

/**
 * @brief   Disables the clock of one or more peripherals on the PB2 bus.
 *
 * @param[in] mask      PB2 peripherals mask
 *
 * @api
 */
#define rccDisablePB2(mask) {                                               \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB2PCENR &= ~(mask);                                                \
  (void)RCC->APB2PCENR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
}

/**
 * @brief   Resets one or more peripherals on the PB2 bus.
 *
 * @param[in] mask      PB2 peripherals mask
 *
 * @api
 */
#define rccResetPB2(mask) {                                                 \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->APB2PRSTR |= (mask);                                                 \
  RCC->APB2PRSTR &= ~(mask);                                                \
  (void)RCC->APB2PRSTR;                                                     \
  chSysRestoreStatusX(rcc_sts);                                             \
}

/**
 * @brief   Enables the clock of one or more peripherals on the HB bus.
 * @note    The register is read back, the clock is running on return.
 *
 * @param[in] mask      HB peripherals mask
 * @param[in] lp        low power enable flag, not used by this device
 *
 * @api
 */
#define rccEnableHB(mask, lp) {                                             \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->AHBPCENR |= (mask);                                                  \
  (void)RCC->AHBPCENR;                                                      \
  chSysRestoreStatusX(rcc_sts);                                             \
  (void)(lp);                                                               \
}

/**
 * @brief   Disables the clock of one or more peripherals on the HB bus.
 *
 * @param[in] mask      HB peripherals mask
 *
 * @api
 */
#define rccDisableHB(mask) {                                                \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->AHBPCENR &= ~(mask);                                                 \
  (void)RCC->AHBPCENR;                                                      \
  chSysRestoreStatusX(rcc_sts);                                             \
}

/**
 * @brief   Resets one or more peripherals on the HB bus.
 *
 * @param[in] mask      HB peripherals mask
 *
 * @api
 */
#define rccResetHB(mask) {                                                  \
  syssts_t rcc_sts = chSysGetStatusAndLockX();                              \
                                                                            \
  RCC->AHBRSTR |= (mask);                                                   \
  RCC->AHBRSTR &= ~(mask);                                                  \
  (void)RCC->AHBRSTR;                                                       \
  chSysRestoreStatusX(rcc_sts);                                             \
}
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

/*===========================================================================*/
/* Driver inline functions.                                                  */
/*===========================================================================*/

#endif /* CH32_RCC_H */

/** @} */
