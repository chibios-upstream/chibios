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
 * @file    EFLv2/hal_efl_lld.h
 * @brief   CH57x/CH58x/CH59x Embedded Flash subsystem low level driver
 *          header.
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
 * @brief   Sector size, the smallest erase of the command set.
 */
#define CH5_EFL_SECTOR_SIZE                 4096U

/**
 * @brief   Page size, a program command does not cross it.
 */
#define CH5_EFL_PAGE_SIZE                   256U

/**
 * @brief   Value of an erased word in the mapped view.
 * @note    MFS writes records of any size, it needs the default view.
 */
#define CH5_EFL_MAPPED_ERASED               0xF3F9BDA9U

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    CH5 EFL configuration options
 * @{
 */
/**
 * @brief   Time limit of a program command, in microseconds.
 */
#if !defined(CH5_EFL_PROGRAM_TIMEOUT_US) || defined(__DOXYGEN__)
#define CH5_EFL_PROGRAM_TIMEOUT_US          10000U
#endif

/**
 * @brief   Time limit of a sector erase command, in microseconds.
 */
#if !defined(CH5_EFL_ERASE_TIMEOUT_US) || defined(__DOXYGEN__)
#define CH5_EFL_ERASE_TIMEOUT_US            500000U
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(CH5_HAS_EFL) || (CH5_HAS_EFL == FALSE)
#error "EFL not present in the selected device"
#endif

#if (CH5_EFL_PROGRAM_TIMEOUT_US < 1U) ||                                    \
    (CH5_EFL_PROGRAM_TIMEOUT_US > 1000000U)
#error "invalid CH5_EFL_PROGRAM_TIMEOUT_US value, 1 to 1000000"
#endif

#if (CH5_EFL_ERASE_TIMEOUT_US < 1U) || (CH5_EFL_ERASE_TIMEOUT_US > 1000000U)
#error "invalid CH5_EFL_ERASE_TIMEOUT_US value, 1 to 1000000"
#endif

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   Low level fields of the embedded flash driver structure.
 */
#define efl_lld_driver_fields                                               \
  /* Address of the area in the flash memory.*/                             \
  uint32_t                  base

/**
 * @brief   Low level fields of the embedded flash configuration structure.
 */
#define efl_lld_config_fields                                               \
  /* Works on the contents as seen by the CPU, for firmware images. Only    \
     for the code flash, see the driver description. Applied by the         \
     start.*/                                                               \
  bool                      mapped

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if !defined(__DOXYGEN__)
extern hal_efl_driver_c EFLD1;
#if CH5_HAS_DATA_FLASH == TRUE
extern hal_efl_driver_c EFLD2;
#endif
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
