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
 * @file    EFLv2/hal_efl_lld.c
 * @brief   CH57x/CH58x/CH59x Embedded Flash subsystem low level driver
 *          source.
 * @details The flash is a serial memory behind a byte interface. The CPU
 *          fetches through the same interface, so a command takes the
 *          whole memory offline until it ends.
 *          The memory has two views:
 *          - The commands see the cells. An erased byte reads 0xFF, single
 *            bytes can be programmed and bits can be cleared later. This
 *            is the default, it is the view for data and for MFS.
 *          - The CPU sees each 32-bit word through a scrambler. An erased
 *            word reads @p CH5_EFL_MAPPED_ERASED and a word can only be
 *            programmed as a whole and once. The @p mapped option of the
 *            configuration selects this view, for firmware images and for
 *            data that is read through pointers.
 *          .
 *          Data written in one view does not read back in the other one.
 *          @p EFLD1 is the code flash, the running firmware included.
 *          @p EFLD2 is the data flash of the devices that have it. Both
 *          are parts of the same memory.
 * @note    The reference documents do not describe the interface. The
 *          command sequences are those of the flash sources that WCH
 *          publishes for the CH572 and the CH587, the views have been
 *          measured.
 * @note    The commands run from RAM with the interrupts disabled. NMIs and
 *          exceptions are not masked and their handlers are fetched from
 *          the flash: one that occurs during a command is fatal.
 * @note    The code in RAM is placed in the @p .ramtext section, which the
 *          linker places in a writable and executable segment: an
 *          application using this driver links with
 *          @p --no-warn-rwx-segments.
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

/* Flash interface registers.*/
#define EFL_DATA32              (*(volatile uint32_t *)0x40001800U)
#define EFL_DATA                (*(volatile uint8_t *)0x40001804U)
#define EFL_CTRL                (*(volatile uint8_t *)0x40001806U)
#define EFL_ROM_CFG             (*(volatile uint8_t *)0x40001044U)

/* EFL_CTRL bits.*/
#define EFL_CTRL_EN             (1U << 0)
#define EFL_CTRL_RD_ACT         (1U << 2)
#define EFL_CTRL_SHIFT          (1U << 4)
#define EFL_CTRL_BUSY           (1U << 7)

/* EFL_ROM_CFG bits, writable in the safe access window. The data and the
   code write enables are set together as the WCH sources do.*/
#define EFL_ROM_CFG_CTRL_EN     (1U << 5)
#define EFL_ROM_CFG_DATA_WE     (1U << 6)
#define EFL_ROM_CFG_CODE_WE     (1U << 7)
#define EFL_ROM_CFG_ALL                                                     \
  (EFL_ROM_CFG_CTRL_EN | EFL_ROM_CFG_DATA_WE | EFL_ROM_CFG_CODE_WE)

/* Memory commands.*/
#define EFL_CMD_PROGRAM         0x02U
#define EFL_CMD_READ_STATUS     0x05U
#define EFL_CMD_WRITE_ENABLE    0x06U
#define EFL_CMD_READ            0x0BU
#define EFL_CMD_ERASE_SECTOR    0x20U
#define EFL_CMD_RELEASE         0xFFU

#define EFL_STATUS_BUSY         (1U << 0)

/* Bytes read by a command. It bounds the time with the interrupts
   disabled.*/
#define EFL_READ_SIZE           64U

/* Time limits in counts of the platform counter, which runs on HCLK,
   rounded up. Constant expressions, computed by the compiler.*/
#define EFL_US2CNT(us)                                                      \
  ((uint32_t)((((uint64_t)CH5_HCLK * (uint64_t)(us)) + 999999U) / 1000000U))
#define EFL_PROGRAM_LIMIT       EFL_US2CNT(CH5_EFL_PROGRAM_TIMEOUT_US)
#define EFL_ERASE_LIMIT         EFL_US2CNT(CH5_EFL_ERASE_TIMEOUT_US)

/* Code that runs while the memory is offline: in RAM, never inlined or
   cloned into a caller in flash.*/
#define EFL_RAMFUNC             __attribute__((section(".ramtext"), noipa))

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   EFL1 driver identifier, the code flash.
 */
hal_efl_driver_c EFLD1;

#if (CH5_HAS_DATA_FLASH == TRUE) || defined(__DOXYGEN__)
/**
 * @brief   EFL2 driver identifier, the data flash.
 */
hal_efl_driver_c EFLD2;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Writes the access enables of the flash interface.
 * @note    Runs from RAM with the interrupts disabled.
 *
 * @param[in] enables   access enables to be set, the others are cleared
 */
EFL_RAMFUNC
static void efl_ram_access(uint32_t enables) {
  uint32_t cfg = (EFL_ROM_CFG & ~EFL_ROM_CFG_ALL) | enables;

  CH5_SAFE_ACCESS = 0x57U;
  CH5_SAFE_ACCESS = 0xA8U;
  __asm__ volatile ("nop\nnop" : : : "memory");
  EFL_ROM_CFG = (uint8_t)cfg;
  CH5_SAFE_ACCESS = 0U;
}

/**
 * @brief   Waits for the end of a byte transfer.
 * @details The interface clocks the byte on its own, the wait always ends.
 */
EFL_RAMFUNC
static void efl_ram_wait(void) {

  while ((EFL_CTRL & EFL_CTRL_BUSY) != 0U) {
  }
}

/**
 * @brief   Sends a byte.
 *
 * @param[in] b         the byte
 */
EFL_RAMFUNC
static void efl_ram_put(uint32_t b) {

  efl_ram_wait();
  EFL_DATA = (uint8_t)b;
}

/**
 * @brief   Returns the last byte received and starts the next transfer.
 * @note    The first byte after a command or an address is a dummy.
 *
 * @return              The byte.
 */
EFL_RAMFUNC
static uint32_t efl_ram_get(void) {

  efl_ram_wait();
  return EFL_DATA;
}

/**
 * @brief   Starts a command.
 *
 * @param[in] cmd       the command
 */
EFL_RAMFUNC
static void efl_ram_begin(uint32_t cmd) {

  EFL_CTRL = 0U;
  EFL_CTRL = EFL_CTRL_EN | EFL_CTRL_RD_ACT;
  /* Time for the memory to see its select line inactive.*/
  __asm__ volatile ("nop\nnop\nnop\nnop" : : : "memory");
  EFL_DATA = (uint8_t)cmd;
}

/**
 * @brief   Ends a command.
 */
EFL_RAMFUNC
static void efl_ram_end(void) {

  efl_ram_wait();
  EFL_CTRL = 0U;
}

/**
 * @brief   Takes the memory from the CPU.
 * @details The release command ends the continuous read mode of the
 *          instruction fetches.
 *
 * @param[in] enables   access enables required
 */
EFL_RAMFUNC
static void efl_ram_open(uint32_t enables) {

  efl_ram_access(enables);
  EFL_CTRL = EFL_CTRL_RD_ACT;
  efl_ram_begin(EFL_CMD_RELEASE);
  efl_ram_put(EFL_CMD_RELEASE);
  efl_ram_end();
}

/**
 * @brief   Reads cells.
 * @details Runs from RAM with the interrupts disabled, the previous state
 *          of the global interrupt enable is restored on return. The bytes
 *          are also checked here, a loop in flash is several times slower
 *          than the transfer.
 *
 * @param[in] address   address in the flash memory
 * @param[out] rp       destination buffer, in RAM, or @p NULL
 * @param[in] n         number of bytes
 * @return              @p true if all the bytes are erased.
 */
EFL_RAMFUNC
static bool efl_ram_read(uint32_t address, uint8_t *rp, size_t n) {
  uint32_t mstatus, all = 0xFFU;
  unsigned i;

  __asm__ volatile ("csrrci %0, mstatus, 8" __QINGKE_MASK_FENCE
                    : "=r" (mstatus) : : "memory");

  efl_ram_open(EFL_ROM_CFG_CTRL_EN);
  efl_ram_begin(EFL_CMD_READ);
  /* Three address bytes and two dummies.*/
  for (i = 0U; i < 5U; i++) {
    efl_ram_put((address >> 16) & 0xFFU);
    address <<= 8;
  }
  while (n > 0U) {
    uint32_t b = efl_ram_get();

    all &= b;
    if (rp != NULL) {
      *rp++ = (uint8_t)b;
    }
    n--;
  }
  efl_ram_end();
  efl_ram_access(0U);

  __asm__ volatile ("fence.i" : : : "memory");
  if ((mstatus & 8U) != 0U) {
    __asm__ volatile ("csrsi mstatus, 8" : : : "memory");
  }

  return all == 0xFFU;
}

/**
 * @brief   Programs or erases.
 * @details Runs from RAM with the interrupts disabled, the previous state
 *          of the global interrupt enable is restored on return. The wait
 *          goes on past the time limit, nothing in flash may run before the
 *          memory is idle, the limit only marks the result.
 *
 * @param[in] cmd       @p EFL_CMD_PROGRAM or @p EFL_CMD_ERASE_SECTOR
 * @param[in] address   address in the flash memory
 * @param[in] pp        data to be programmed, in RAM and word aligned
 * @param[in] n         number of bytes, within a page, zero for an erase
 * @param[in] mapped    sends words through the scrambler
 * @param[in] limit     time limit in counter counts
 * @return              @p true if the command ended in time.
 */
EFL_RAMFUNC
static bool efl_ram_modify(uint32_t cmd, uint32_t address,
                           const uint32_t *pp, size_t n, bool mapped,
                           uint32_t limit) {
  uint32_t mstatus, start, status;
  bool ok = true;
  unsigned i;

  __asm__ volatile ("csrrci %0, mstatus, 8" __QINGKE_MASK_FENCE
                    : "=r" (mstatus) : : "memory");
  start = (uint32_t)HAL_LLD_GET_CNT_VALUE();

  efl_ram_open(EFL_ROM_CFG_ALL);
  efl_ram_begin(EFL_CMD_WRITE_ENABLE);
  efl_ram_end();
  efl_ram_begin(cmd);
  for (i = 0U; i < 3U; i++) {
    efl_ram_put((address >> 16) & 0xFFU);
    address <<= 8;
  }
  if (mapped) {
    while (n > 0U) {
      EFL_DATA32 = *pp++;
      for (i = 0U; i < 4U; i++) {
        efl_ram_wait();
        EFL_CTRL = EFL_CTRL_EN | EFL_CTRL_RD_ACT | EFL_CTRL_SHIFT;
      }
      n -= 4U;
    }
  }
  else {
    const uint8_t *bp = (const uint8_t *)pp;

    while (n > 0U) {
      efl_ram_put(*bp++);
      n--;
    }
  }
  efl_ram_end();

  /* The memory ignores the other commands until it is idle.*/
  do {
    if ((uint32_t)((uint32_t)HAL_LLD_GET_CNT_VALUE() - start) > limit) {
      ok = false;
    }
    efl_ram_begin(EFL_CMD_READ_STATUS);
    (void)efl_ram_get();
    status = efl_ram_get();
    efl_ram_end();
  } while ((status & EFL_STATUS_BUSY) != 0U);
  efl_ram_access(0U);

  __asm__ volatile ("fence.i" : : : "memory");
  if ((mstatus & 8U) != 0U) {
    __asm__ volatile ("csrsi mstatus, 8" : : : "memory");
  }

  return ok;
}

/**
 * @brief   Reads or checks cells under system lock.
 *
 * @param[in] address   address in the flash memory
 * @param[out] rp       destination buffer or @p NULL
 * @param[in] n         number of bytes
 * @return              @p true if all the cells are erased.
 */
static bool efl_read_cells(uint32_t address, uint8_t *rp, size_t n) {
  bool blank = true;

  while (n > 0U) {
    size_t chunk = n < EFL_READ_SIZE ? n : EFL_READ_SIZE;
    syssts_t sts;

    sts = chSysGetStatusAndLockX();
    blank &= efl_ram_read(address, rp, chunk);
    chSysRestoreStatusX(sts);

    address += chunk;
    n       -= chunk;
    if (rp != NULL) {
      rp += chunk;
    }
  }

  return blank;
}

/**
 * @brief   Checks if a driver works on the mapped view.
 *
 * @param[in] self      pointer to an EFL driver instance
 * @return              The view.
 */
static bool efl_is_mapped(const hal_efl_driver_c *self) {

  return (self->descriptor.attributes & FLASH_ATTR_MEMORY_MAPPED) != 0U;
}

/**
 * @brief   Initializes a driver instance.
 *
 * @param[out] self     pointer to an EFL driver instance
 * @param[in] base      address of the area in the flash memory
 * @param[in] size      size of the area in bytes
 */
static void efl_object_init(hal_efl_driver_c *self, uint32_t base,
                            uint32_t size) {

  eflObjectInit(self);
  self->base                     = base;
  self->descriptor.attributes    = FLASH_ATTR_ERASED_IS_ONE |
                                   FLASH_ATTR_REWRITABLE;
  self->descriptor.page_size     = CH5_EFL_PAGE_SIZE;
  self->descriptor.sectors_count = size / CH5_EFL_SECTOR_SIZE;
  self->descriptor.sectors       = NULL;
  self->descriptor.sectors_size  = CH5_EFL_SECTOR_SIZE;
  self->descriptor.address       = NULL;
  self->descriptor.size          = size;
}

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level Embedded Flash driver initialization.
 *
 * @notapi
 */
void efl_lld_init(void) {

  efl_object_init(&EFLD1, 0U, CH5_CODE_FLASH_SIZE);
#if CH5_HAS_DATA_FLASH == TRUE
  efl_object_init(&EFLD2, CH5_DATA_FLASH_BASE, CH5_DATA_FLASH_SIZE);
#endif
}

/**
 * @brief   Configures and activates the Embedded Flash peripheral.
 * @details Selects the view. The interface is only opened for the duration
 *          of each command.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @return                      The operation status.
 * @retval HAL_RET_SUCCESS      if the driver is ready.
 * @retval HAL_RET_CONFIG_ERROR if the mapped view has been requested for
 *                              the data flash.
 *
 * @notapi
 */
msg_t efl_lld_start(hal_efl_driver_c *self) {
  const hal_efl_config_t *config = (const hal_efl_config_t *)self->config;

  if (!config->mapped) {
    self->descriptor.attributes = FLASH_ATTR_ERASED_IS_ONE |
                                  FLASH_ATTR_REWRITABLE;
  }
  else if (self == &EFLD1) {
    /* The code flash is mapped at address zero, where the descriptor
       already points.*/
    self->descriptor.attributes = FLASH_ATTR_MEMORY_MAPPED;
  }
  else {
    return HAL_RET_CONFIG_ERROR;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the Embedded Flash peripheral.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 *
 * @notapi
 */
void efl_lld_stop(hal_efl_driver_c *self) {

  /* The commands complete before the driver returns.*/
  (void)self;
}

/**
 * @brief   Read operation.
 * @note    The cells are read in blocks of 64 bytes with the interrupts
 *          disabled. The mapped view is read like any memory.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     offset        Offset within the flash address space.
 * @param[in]     n             Number of bytes to be read.
 * @param[out]    rp            Pointer to the data buffer.
 * @return                      An error code.
 * @retval FLASH_NO_ERROR       if the read operation succeeded.
 *
 * @notapi
 */
flash_error_t efl_lld_read(hal_efl_driver_c *self, flash_offset_t offset,
                           size_t n, uint8_t *rp) {

  chDbgCheck((self != NULL) && (rp != NULL) && (n > 0U));
  chDbgCheck((offset <= self->descriptor.size) &&
             (n <= self->descriptor.size - offset));
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  if (efl_is_mapped(self)) {
    memcpy(rp, (const uint8_t *)(self->base + offset), n);
  }
  else {
    (void)efl_read_cells(self->base + offset, rp, n);
  }

  return FLASH_NO_ERROR;
}

/**
 * @brief   Program operation.
 * @details The data is programmed one page at a time, each with the
 *          interrupts disabled and read back after.
 * @note    The data is buffered on the caller's stack, 256 bytes.
 * @note    The memory of the CH592 rewrites the whole page for a request
 *          that covers a part of it. Such a request takes longer than a
 *          full page, wears the page and can also set bits. A power loss
 *          during it can affect the other bytes of the page.
 * @note    In the mapped view the offset and the size must be multiples of
 *          four and the whole area must be erased, otherwise the request is
 *          refused and the memory stays unchanged.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     offset        Offset within the flash address space.
 * @param[in]     n             Number of bytes to be programmed.
 * @param[in]     pp            Pointer to the data buffer.
 * @return                      An error code.
 * @retval FLASH_NO_ERROR       if the program operation succeeded.
 * @retval FLASH_ERROR_PROGRAM  if the request was refused or if the data
 *                              read back differs.
 * @retval FLASH_ERROR_HW_FAILURE if a command exceeded its time limit.
 *
 * @notapi
 */
flash_error_t efl_lld_program(hal_efl_driver_c *self, flash_offset_t offset,
                              size_t n, const uint8_t *pp) {
  uint32_t buf[CH5_EFL_PAGE_SIZE / 4U];
  bool mapped = efl_is_mapped(self);

  chDbgCheck((self != NULL) && (pp != NULL) && (n > 0U));
  chDbgCheck((offset <= self->descriptor.size) &&
             (n <= self->descriptor.size - offset));
  chDbgAssert(self->state == FLASH_PGM, "invalid state");

  /* A word programmed twice would read back as neither value.*/
  if (mapped && ((((offset | n) & 3U) != 0U) ||
                 !efl_read_cells(self->base + offset, NULL, n))) {
    return FLASH_ERROR_PROGRAM;
  }

  while (n > 0U) {
    uint32_t address = self->base + offset;
    size_t chunk = CH5_EFL_PAGE_SIZE -
                   (offset & (CH5_EFL_PAGE_SIZE - 1U));
    syssts_t sts;
    bool ok;

    if (chunk > n) {
      chunk = n;
    }

    /* The source can be in flash, which is offline during the command.*/
    memcpy(buf, pp, chunk);
    sts = chSysGetStatusAndLockX();
    ok = efl_ram_modify(EFL_CMD_PROGRAM, address, buf, chunk, mapped,
                        EFL_PROGRAM_LIMIT);
    chSysRestoreStatusX(sts);
    if (!ok) {
      return FLASH_ERROR_HW_FAILURE;
    }

    if (mapped) {
      memcpy(buf, (const uint8_t *)address, chunk);
    }
    else {
      (void)efl_read_cells(address, (uint8_t *)buf, chunk);
    }
    if (memcmp(buf, pp, chunk) != 0) {
      return FLASH_ERROR_PROGRAM;
    }

    offset += chunk;
    pp     += chunk;
    n      -= chunk;
  }

  return FLASH_NO_ERROR;
}

/**
 * @brief   Starts a whole-device erase operation.
 * @note    Only supported on the data flash, the code flash holds the
 *          firmware. The erase completes inside this call, one sector at a
 *          time.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @return                      An error code.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_all(hal_efl_driver_c *self) {
  flash_sector_t sector;

  if (self == &EFLD1) {
    return FLASH_ERROR_UNIMPLEMENTED;
  }

  for (sector = 0U; sector < self->descriptor.sectors_count; sector++) {
    flash_error_t err = efl_lld_start_erase_sector(self, sector);

    if (err != FLASH_NO_ERROR) {
      return err;
    }
  }

  return FLASH_NO_ERROR;
}

/**
 * @brief   Starts a sector erase operation.
 * @note    The erase completes inside this call, with the interrupts
 *          disabled: measured, 18ms on the CH592 and up to 2.5ms on the
 *          CH570, the CH572 and the CH587. The base class keeps the driver
 *          in the erase state until the following @p flashQueryErase().
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     sector        Sector to be erased.
 * @return                      An error code.
 * @retval FLASH_NO_ERROR       if the sector has been erased.
 * @retval FLASH_ERROR_ERASE    if the sector reads back not erased.
 * @retval FLASH_ERROR_HW_FAILURE if the command exceeded its time limit.
 *
 * @notapi
 */
flash_error_t efl_lld_start_erase_sector(hal_efl_driver_c *self,
                                         flash_sector_t sector) {
  uint32_t address;
  syssts_t sts;
  bool ok;

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  address = self->base + ((uint32_t)sector * CH5_EFL_SECTOR_SIZE);

  sts = chSysGetStatusAndLockX();
  ok = efl_ram_modify(EFL_CMD_ERASE_SECTOR, address, NULL, 0U, false,
                      EFL_ERASE_LIMIT);
  chSysRestoreStatusX(sts);
  if (!ok) {
    return FLASH_ERROR_HW_FAILURE;
  }

  return efl_read_cells(address, NULL, CH5_EFL_SECTOR_SIZE) ?
         FLASH_NO_ERROR : FLASH_ERROR_ERASE;
}

/**
 * @brief   Queries the erase operation progress.
 * @note    Erase operations complete inside the start functions, the first
 *          query after a successful erase reports completion.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[out]    msec          Suggested polling interval, not written,
 *                              can be @p NULL.
 * @return                      An error code.
 * @retval FLASH_NO_ERROR       if there is no erase operation in progress.
 *
 * @notapi
 */
flash_error_t efl_lld_query_erase(hal_efl_driver_c *self, unsigned *msec) {

  chDbgCheck(self != NULL);
  chDbgAssert(self->state == FLASH_ERASE, "invalid state");

  (void)self;
  (void)msec;

  return FLASH_NO_ERROR;
}

/**
 * @brief   Returns the erase state of a sector.
 *
 * @param[in,out] self          Pointer to an EFL driver instance.
 * @param[in]     sector        Sector to be verified.
 * @return                      An error code.
 * @retval FLASH_NO_ERROR       if the sector is erased.
 * @retval FLASH_ERROR_VERIFY   if the sector is not erased.
 *
 * @notapi
 */
flash_error_t efl_lld_verify_erase(hal_efl_driver_c *self,
                                   flash_sector_t sector) {

  chDbgCheck(self != NULL);
  chDbgCheck(sector < self->descriptor.sectors_count);
  chDbgAssert(self->state == FLASH_READ, "invalid state");

  return efl_read_cells(self->base +
                        ((uint32_t)sector * CH5_EFL_SECTOR_SIZE),
                        NULL, CH5_EFL_SECTOR_SIZE) ?
         FLASH_NO_ERROR : FLASH_ERROR_VERIFY;
}

#endif /* HAL_USE_EFL == TRUE */

/** @} */
