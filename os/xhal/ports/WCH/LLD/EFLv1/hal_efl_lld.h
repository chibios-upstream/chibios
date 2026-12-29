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
 * @file    EFLv1/hal_efl_lld.h
 * @brief   WCH Embedded Flash subsystem low level driver header.
 *
 * @addtogroup HAL_EFL
 * @{
 */

#ifndef HAL_EFL_LLD_H
#define HAL_EFL_LLD_H

#if (HAL_USE_EFL == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/**
 * @brief   Value read from an erased flash word.
 * @details It is neither all ones nor all zeros. An application that looks
 *          for erased space must use this value, for example in the field
 *          @p erased of the MFS configuration.
 */
#define CH32_FLASH_ERASED_WORD              0xE339E339U

/**
 * @brief   Size of an erasable sector.
 */
#define CH32_FLASH_SECTOR_SIZE              4096U

/**
 * @brief   Size of a programmable unit.
 */
#define CH32_FLASH_LINE_SIZE                2U

/**
 * @brief   Size of the page used by the fast programming mode.
 */
#define CH32_FLASH_FAST_PAGE_SIZE           256U

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    CH32 configuration options
 * @{
 */
/**
 * @brief   Suggested wait time during erase operations polling.
 */
#if !defined(CH32_FLASH_WAIT_TIME_MS) || defined(__DOXYGEN__)
#define CH32_FLASH_WAIT_TIME_MS             5
#endif

/**
 * @brief   Uses the fast programming mode for whole pages.
 */
#if !defined(CH32_FLASH_USE_FAST_PROGRAM) || defined(__DOXYGEN__)
#define CH32_FLASH_USE_FAST_PROGRAM         TRUE
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(CH32_FLASH_SIZE)
#error "CH32_FLASH_SIZE not defined in registry"
#endif

#if (CH32_FLASH_WAIT_TIME_MS < 1) || (CH32_FLASH_WAIT_TIME_MS > 100)
#error "invalid CH32_FLASH_WAIT_TIME_MS value"
#endif

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the embedded flash driver structure.
 */
#define efl_lld_driver_fields                                               \
  /* Flash registers.*/                                                     \
  FLASH_TypeDef             *flash

/**
 * @brief   Low level fields of the embedded flash configuration structure.
 */
#define efl_lld_config_fields                                               \
  /* Dummy configuration, it is not needed.*/                               \
  uint32_t                  dummy

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern hal_efl_driver_c EFLD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void efl_lld_init(void);
  msg_t efl_lld_start(hal_efl_driver_c *self);
  void efl_lld_stop(hal_efl_driver_c *self);
  flash_error_t efl_lld_read(hal_efl_driver_c *self, flash_offset_t offset,
                             size_t n, uint8_t *rp);
  flash_error_t efl_lld_program(hal_efl_driver_c *self, flash_offset_t offset,
                                size_t n, const uint8_t *pp);
  flash_error_t efl_lld_start_erase_all(hal_efl_driver_c *self);
  flash_error_t efl_lld_start_erase_sector(hal_efl_driver_c *self,
                                           flash_sector_t sector);
  flash_error_t efl_lld_query_erase(hal_efl_driver_c *self, unsigned *msec);
  flash_error_t efl_lld_verify_erase(hal_efl_driver_c *self,
                                     flash_sector_t sector);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_EFL == TRUE */

#endif /* HAL_EFL_LLD_H */

/** @} */
