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
 * @file    EFLv1/hal_efl_lld.c
 * @brief   WCH Embedded Flash subsystem low level driver source.
 * @note    The zero wait part of the flash is executed from RAM, code there
 *          is not stopped by an operation. Nothing must be executed or read
 *          from the slow part while an operation is in progress, by threads
 *          or by interrupt handlers, this driver included.
 *
 * @addtogroup HAL_EFL
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_EFL == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

#define CH32_FLASH_OPERATION_MASK           (FLASH_CTLR_PG | FLASH_CTLR_PER | \
                                             FLASH_CTLR_MER |               \
                                             FLASH_CTLR_FTPG |              \
                                             FLASH_CTLR_BER32 |             \
                                             FLASH_CTLR_STRT |              \
                                             FLASH_CTLR_PGSTRT)

#define CH32_FLASH_LOCK_MASK                (FLASH_CTLR_LOCK | FLASH_CTLR_FLOCK)

#define FLASH_KEY1                          0x45670123U
#define FLASH_KEY2                          0xCDEF89ABU

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   EFL1 driver identifier.
 */
hal_efl_driver_c EFLD1;

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Waits for the end of the current operation.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 */
static void ch32_flash_wait_busy(hal_efl_driver_c *self) {

  while ((self->flash->STATR & FLASH_STATR_BSY) != 0U) {
  }
}

/**
 * @brief   Clears the status flags.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 */
static void ch32_flash_clear_status(hal_efl_driver_c *self) {

  self->flash->STATR = FLASH_STATR_EOP | FLASH_STATR_WRPRTERR;
}

/**
 * @brief   Checks and clears the outcome of an operation.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @return              An error code.
 */
static flash_error_t ch32_flash_check_errors(hal_efl_driver_c *self) {
  uint32_t sr = self->flash->STATR;

  ch32_flash_clear_status(self);

  return (sr & FLASH_STATR_WRPRTERR) != 0U ? FLASH_ERROR_HW_FAILURE :
                                             FLASH_NO_ERROR;
}

/**
 * @brief   Programs a half word.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] offset    offset of the half word
 * @param[in] data      the half word
 * @return              An error code.
 */
static flash_error_t ch32_flash_program_line(hal_efl_driver_c *self,
                                             flash_offset_t offset,
                                             uint16_t data) {
  volatile uint16_t *address;
  flash_error_t err;

  address = (volatile uint16_t *)(self->descriptor.address + offset);

  self->flash->CTLR |= FLASH_CTLR_PG;
  *address = data;
  ch32_flash_wait_busy(self);
  self->flash->CTLR &= ~FLASH_CTLR_PG;

  err = ch32_flash_check_errors(self);
  if ((err == FLASH_NO_ERROR) && (*address != data)) {
    err = FLASH_ERROR_PROGRAM;
  }

  return err;
}

#if (CH32_FLASH_USE_FAST_PROGRAM == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   Programs a whole page.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] offset    offset of the page
 * @param[in] pp        pointer to the page data, any alignment
 * @return              An error code.
 */
static flash_error_t ch32_flash_program_page(hal_efl_driver_c *self,
                                             flash_offset_t offset,
                                             const uint8_t *pp) {
  volatile uint32_t *address;
  flash_error_t err;
  unsigned i;

  address = (volatile uint32_t *)(self->descriptor.address + offset);

  /* Filling the page buffer.*/
  self->flash->CTLR |= FLASH_CTLR_FTPG;
  for (i = 0U; i < CH32_FLASH_FAST_PAGE_SIZE / sizeof (uint32_t); i++) {
    uint32_t w;

    memcpy(&w, pp + (i * sizeof (uint32_t)), sizeof (uint32_t));
    address[i] = w;
    while ((self->flash->STATR & FLASH_STATR_WR_BSY) != 0U) {
    }
  }

  /* Programming it.*/
  self->flash->CTLR |= FLASH_CTLR_PGSTRT;
  ch32_flash_wait_busy(self);
  self->flash->CTLR &= ~FLASH_CTLR_FTPG;

  err = ch32_flash_check_errors(self);
  if ((err == FLASH_NO_ERROR) &&
      (memcmp((const void *)(self->descriptor.address + offset), pp,
              CH32_FLASH_FAST_PAGE_SIZE) != 0)) {
    err = FLASH_ERROR_PROGRAM;
  }

  return err;
}
#endif /* CH32_FLASH_USE_FAST_PROGRAM == TRUE */

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level Embedded Flash driver initialization.
 *
 * @notapi
 */
void efl_lld_init(void) {

  eflObjectInit(&EFLD1);
  EFLD1.flash = FLASH;

  /* The erased state is not all ones, see CH32_FLASH_ERASED_WORD.*/
  EFLD1.descriptor.attributes    = FLASH_ATTR_MEMORY_MAPPED;
  EFLD1.descriptor.page_size     = CH32_FLASH_LINE_SIZE;
  EFLD1.descriptor.sectors_count = CH32_FLASH_SIZE / CH32_FLASH_SECTOR_SIZE;
  EFLD1.descriptor.sectors       = NULL;
  EFLD1.descriptor.sectors_size  = CH32_FLASH_SECTOR_SIZE;
  EFLD1.descriptor.address       = (uint8_t *)CH32_FLASH_MEMORY_BASE;
  EFLD1.descriptor.size          = CH32_FLASH_SIZE;
}

/**
 * @brief   Configures and activates the Embedded Flash peripheral.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @return              The operation status.
 *
 * @notapi
 */
msg_t efl_lld_start(hal_efl_driver_c *self) {

  ch32_flash_wait_busy(self);

  /* Both the standard and the fast mode locks are removed.*/
  if ((self->flash->CTLR & CH32_FLASH_LOCK_MASK) != 0U) {
    self->flash->KEYR     = FLASH_KEY1;
    self->flash->KEYR     = FLASH_KEY2;
    self->flash->MODEKEYR = FLASH_KEY1;
    self->flash->MODEKEYR = FLASH_KEY2;
  }
  if ((self->flash->CTLR & CH32_FLASH_LOCK_MASK) != 0U) {
    return HAL_RET_HW_FAILURE;
  }

  self->flash->CTLR &= ~(CH32_FLASH_OPERATION_MASK |
                         FLASH_CTLR_EOPIE | FLASH_CTLR_ERRIE);
  ch32_flash_clear_status(self);

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the Embedded Flash peripheral.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 *
 * @notapi
 */
void efl_lld_stop(hal_efl_driver_c *self) {

  /* An erase could still be in progress.*/
  ch32_flash_wait_busy(self);
  self->flash->CTLR &= ~CH32_FLASH_OPERATION_MASK;
  self->flash->CTLR |= CH32_FLASH_LOCK_MASK;
}

/**
 * @brief   Read operation.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] offset    offset within the flash address space
 * @param[in] n         number of bytes to be read
 * @param[out] rp       pointer to the data buffer
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_read(hal_efl_driver_c *self, flash_offset_t offset,
                           size_t n, uint8_t *rp) {

  chDbgCheck((self != NULL) && (rp != NULL) && (n > 0U));
  chDbgCheck((offset <= self->descriptor.size) &&
             (n <= self->descriptor.size - offset));
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  memcpy(rp, self->descriptor.address + offset, n);

  return FLASH_NO_ERROR;
}

/**
 * @brief   Program operation.
 * @details Whole pages use the fast mode, the rest is programmed by half
 *          words. The other byte of a partial half word is written with
 *          the value it already has.
 * @note    A half word can be programmed only once after an erase.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] offset    offset within the flash address space
 * @param[in] n         number of bytes to be programmed
 * @param[in] pp        pointer to the data buffer
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_program(hal_efl_driver_c *self, flash_offset_t offset,
                              size_t n, const uint8_t *pp) {
  flash_error_t err = FLASH_NO_ERROR;

  chDbgCheck((self != NULL) && (pp != NULL) && (n > 0U));
  chDbgCheck((offset <= self->descriptor.size) &&
             (n <= self->descriptor.size - offset));
  chDbgAssert(self->state == FLASH_PGM, "invalid state");

  ch32_flash_wait_busy(self);
  ch32_flash_clear_status(self);

  while ((n > 0U) && (err == FLASH_NO_ERROR)) {
    size_t chunk;

#if CH32_FLASH_USE_FAST_PROGRAM == TRUE
    if (((offset % CH32_FLASH_FAST_PAGE_SIZE) == 0U) &&
        (n >= CH32_FLASH_FAST_PAGE_SIZE)) {
      chunk = CH32_FLASH_FAST_PAGE_SIZE;
      err = ch32_flash_program_page(self, offset, pp);
    }
    else
#endif
    {
      flash_offset_t base = offset - (offset % CH32_FLASH_LINE_SIZE);
      union {
        uint16_t            hw;
        uint8_t             b[CH32_FLASH_LINE_SIZE];
      } line;

      line.hw = *(const volatile uint16_t *)(self->descriptor.address + base);
      chunk = CH32_FLASH_LINE_SIZE - (offset - base);
      if (chunk > n) {
        chunk = n;
      }
      memcpy(&line.b[offset - base], pp, chunk);
      err = ch32_flash_program_line(self, base, line.hw);
    }

    offset += chunk;
    pp     += chunk;
    n      -= chunk;
  }

  return err;
}

/**
 * @brief   Starts a whole-device erase operation.
 * @note    Not supported, the flash also holds the firmware.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_all(hal_efl_driver_c *self) {

  (void)self;

  return FLASH_ERROR_UNIMPLEMENTED;
}

/**
 * @brief   Starts an erase operation on a sector.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] sector    sector to be erased
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_sector(hal_efl_driver_c *self,
                                         flash_sector_t sector) {

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  ch32_flash_wait_busy(self);
  ch32_flash_clear_status(self);

  self->flash->CTLR |= FLASH_CTLR_PER;
  self->flash->ADDR  = (uint32_t)self->descriptor.address +
                       (sector * CH32_FLASH_SECTOR_SIZE);
  self->flash->CTLR |= FLASH_CTLR_STRT;

  return FLASH_NO_ERROR;
}

/**
 * @brief   Queries the erase operation progress.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[out] msec     suggested polling interval, or @p NULL
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_query_erase(hal_efl_driver_c *self, unsigned *msec) {

  chDbgCheck(self != NULL);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  if ((self->flash->STATR & FLASH_STATR_BSY) != 0U) {
    if (msec != NULL) {
      *msec = CH32_FLASH_WAIT_TIME_MS;
    }
    return FLASH_BUSY_ERASING;
  }
  self->flash->CTLR &= ~FLASH_CTLR_PER;

  return ch32_flash_check_errors(self);
}

/**
 * @brief   Returns the erase state of a sector.
 *
 * @param[in,out] self  pointer to an EFL driver instance
 * @param[in] sector    sector to be verified
 * @return              An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_verify_erase(hal_efl_driver_c *self,
                                   flash_sector_t sector) {
  const uint32_t *address;
  size_t i;

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  address = (const uint32_t *)(self->descriptor.address +
                               (sector * CH32_FLASH_SECTOR_SIZE));
  for (i = 0U; i < CH32_FLASH_SECTOR_SIZE / sizeof (uint32_t); i++) {
    if (address[i] != CH32_FLASH_ERASED_WORD) {
      return FLASH_ERROR_VERIFY;
    }
  }

  return FLASH_NO_ERROR;
}

#endif /* HAL_USE_EFL == TRUE */

/** @} */
