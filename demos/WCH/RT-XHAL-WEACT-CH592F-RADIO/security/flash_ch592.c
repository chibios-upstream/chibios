/* SPDX-License-Identifier: Apache-2.0 OR MIT
 * Copyright (c) 2026 Eric Molitor
 * Choose either license for this file. Retain the original MIT notice
 * for the incorporated portions under either license.
 * CH572 and CH592 program flash adapter for two reserved sectors. See ../NOTICE
 * for the original ch32fun MIT copyright and permission notice.
 */
#include "hal.h"
#include "storage.h"
#include <string.h>

/* Respect access widths. WORD loads a 32-bit staging register. DATA
   shifts a byte and CTRL advances the interface. The neighboring SCK
   and flash timing bytes are also used by the clock switch code. */
#define FLASH_CTRL  (*(volatile uint8_t *)0x40001806U)
#define FLASH_DATA  (*(volatile uint8_t *)0x40001804U)
#define FLASH_WORD  (*(volatile uint32_t *)0x40001800U)
#define ROM_CFG     (*(volatile uint8_t *)0x40001044U)
#define SAFE_ACCESS (*(volatile uint8_t *)0x40001040U)
#define FLASH_RAM __attribute__((section(".ramtext"), noinline))

/* No flash references, kernel calls or interrupts while XIP is offline.
   A transfer programs one page or erases one native erase unit. */
static FLASH_RAM void flash_config(uint8_t cfg) {

  SAFE_ACCESS = 0x57U;
  SAFE_ACCESS = 0xA8U;
  asm volatile ("nop\nnop" ::: "memory");
  ROM_CFG = cfg;
  SAFE_ACCESS = 0U;
  asm volatile ("nop\nnop" ::: "memory");
}

/* Command and data handshakes match WCH FLASH_ROM_BEG/END/IN/OUT.
   The flash_wait, flash_begin, flash_end and flash_in functions adapt
   Lars Beemster's ch5xx_flash_rom_in/out and rom_begin/end (MIT). */
static FLASH_RAM void flash_wait(void) {

  unsigned limit = 65536U;

  /* The serial port handshake is independent of the flash busy bit.
     If the port stops responding we cannot safely execute from XIP.
     Request reset without returning into flash or calling the kernel.*/
  while ((int8_t)FLASH_CTRL < 0) {
    if (--limit == 0U) {
      QINGKE_PFIC(QINGKE_PFIC_SCTLR) = QINGKE_PFIC_SCTLR_SYSRST;
      for (;;) {
        asm volatile ("wfi");
      }
    }
  }
}

static FLASH_RAM void flash_begin(uint8_t op) {

  FLASH_CTRL = 0U;
  FLASH_CTRL = 5U;
  asm volatile ("nop\nnop" ::: "memory");
  FLASH_DATA = op;
}

static FLASH_RAM void flash_end(void) {

  flash_wait();
  FLASH_CTRL = 0U;
}

static FLASH_RAM uint8_t flash_in(void) {

  flash_wait();
  return FLASH_DATA;
}

/* WCH FLASH_ROM_ADDR uses five cycles for 0x0B and three for writes.
   FLASH_EEPROM_CMD strobes 0x15 four times per word and FLASH_ROM_WAIT
   polls 0x05 up to 524288 times. The extra 0xFF follows ch32fun.
   Command setup, address cycles, word programming and status polling
   adapt ch5xx_flash_rom_open/addr/wait and ch5xx_flash_cmd_write by
   Lars Beemster. Raw reads follow ch5xx_flash_eeprom_read by
   monte-monte (MIT). */
static FLASH_RAM int flash_page(uint32_t addr, uint8_t op, uint8_t *data, uint32_t n) {
  uint32_t i, j;
  int failed = 0;

  /* Open a protected configuration window for each ROM_CFG change.
     Use 0x20 for reads and 0xE0 while modifying flash. Terminate the
     previous transaction before sending write enable (0x06). */
  flash_config(op == 0x0BU ? 0x20U : 0xE0U);
  FLASH_CTRL = 4U;
  flash_begin(0xFFU);
  flash_wait();
  FLASH_DATA = 0xFFU;
  flash_end();
  if (op != 0x0BU) {
    flash_begin(6U);
    flash_end();
  }
  /* Transmit the 24-bit address most significant byte first. Shifting
     in zeros supplies both trailing cycles for the 0x0B raw read. */
  flash_begin(op);
  for (i = 0U; i < (op == 0x0BU ? 5U : 3U); ++i) {
    flash_wait();
    FLASH_DATA = (uint8_t)(addr >> 16);
    addr <<= 8;
  }
  if (op == 0x0BU) {
    for (i = 0U; i < n; ++i) {
      data[i] = flash_in();
    }
  }
  else {
    /* Erase has n == 0 and no data phase. Page program (0x02) advances
       one byte per 0x15 strobe, four per aligned SRAM word. End the
       command before polling the device's write-in-progress bit. */
    for (i = 0U; i < n; i += 4U) {
      FLASH_WORD = *(const uint32_t *)(data + i);
      for (j = 0U; j < 4U; ++j) {
        flash_wait();
        FLASH_CTRL = 0x15U;
      }
    }
    flash_end();
    failed = 1;
    for (i = 0U; i < 524288U; ++i) {
      uint8_t busy;

      flash_begin(5U);
      (void)flash_in();
      busy = flash_in() & 1U;
      flash_end();
      if (busy == 0U) {
        failed = 0;
        break;
      }
    }
  }
  flash_end();
  flash_config(0x20U);
  return failed;
}

static int transfer(uint32_t addr, uint8_t op, void *data, uint32_t n) {
  int failed;

#if defined(DEMO_CH572)
  /* Refuse the alternate code mapping, protected or halted flash.*/
  if (((ROM_CFG & CH5_ROM_CODE_OFS) != 0U) ||
      ((CH5_FLASH_STATUS & (CH5_RD_PROTECT | CH5_FLASH_HALTED)) != 0U)) {
    return 1;
  }
#endif
  if ((addr < SLOT0) || (addr >= SLOT1 + SECTOR) ||
      (n > STORE_BYTES) ||
      (((addr % STORE_BYTES) != 0U) &&
       !((op == 2U) && ((addr % SECTOR) == STORE_SEAL) &&
         (n == sizeof(uint32_t)))) ||
      ((op != 0x0BU) && ((addr % SECTOR) >= 2U * STORE_BYTES))) {
    return 1;
  }
  /* Run from SRAM with interrupts masked for one command, including
     its status polls. LLE and UART cannot preempt it. Restore the XIP
     configuration before returning to the flash-resident caller. */
  chSysDisable();
  failed = flash_page(addr, op, data, n);
  chSysEnable();
  return failed;
}

int store_read(uint32_t addr, void *buf, uint32_t n) {
  uint8_t *p = buf;
  unsigned i;

  if (((n != sizeof(StoreHeader)) && (n != STORE_BYTES)) ||
      (buf == NULL) || transfer(addr, 0x0BU, buf, n)) {
    return 1;
  }
  /* The physical erase pattern is only visible through the raw port.
     Written code flash uses the memory window as in WCH FLASH_ROM_READ. */
  for (i = 0; i < n; ++i) {
    if (p[i] != 0xFFU) {
      /* A programmed header occupies only the first 16 bytes of its
         page. Keep the raw padding when the caller checks the full page
         for unexpected data. A payload page uses the whole mapped view. */
      unsigned used = ((addr % SECTOR == 0U) && (n > sizeof(StoreHeader))) ?
                      sizeof(StoreHeader) : n;

      /* The mapped view of erased flash is not necessarily 0xFF.
         Preserve the raw erased seal when only a prefix was written.*/
      if (((addr % SECTOR) == 0U) && (used == sizeof(StoreHeader)) &&
          (p[STORE_SEAL] == 0xFFU) && (p[STORE_SEAL + 1U] == 0xFFU) &&
          (p[STORE_SEAL + 2U] == 0xFFU) && (p[STORE_SEAL + 3U] == 0xFFU)) {
        used = STORE_SEAL;
      }
      memcpy(p, (const void *)(uintptr_t)addr, used);
      /* Never interpret a programmed word decoding as all ones as
         positive evidence that the seal has not been programmed. An
         interrupted erase or seal write can leave such a word. Report
         a damaged seal and let the caller check the record.*/
      if (((addr % SECTOR) == 0U) && (used == sizeof(StoreHeader)) &&
          (p[STORE_SEAL] == 0xFFU) && (p[STORE_SEAL + 1U] == 0xFFU) &&
          (p[STORE_SEAL + 2U] == 0xFFU) && (p[STORE_SEAL + 3U] == 0xFFU)) {
        memset(p + STORE_SEAL, 0, sizeof(uint32_t));
      }
      break;
    }
  }
  return 0;
}

int store_write(uint32_t addr, const void *buf, uint32_t n) {

  unsigned offset = addr % SECTOR;

  if ((buf == NULL) || ((uintptr_t)buf & 3U) ||
      !(((offset == 0U) && (n == STORE_SEAL)) ||
        ((offset == STORE_SEAL) && (n == sizeof(uint32_t))) ||
        ((offset == STORE_BYTES) && (n == STORE_BYTES)))) {
    return 1;
  }
  return transfer(addr, 2U, (void *)buf, n);
}

int store_erase(uint32_t addr) {

  if ((addr != SLOT0) && (addr != SLOT1)) {
    return 1;
  }
#if defined(DEMO_CH572)
  /* CH572 uses a 4 KiB sector erase. Never erase the active slot.
     Keep STORE_ERASE equal to the erased range.*/
  return transfer(addr, 0x20U, NULL, 0);
#else
  /* Only the header and data pages are ever owned or programmed.
     Keep STORE_ERASE equal to the erased range.*/
  return transfer(addr, 0x81U, NULL, 0) ||
         transfer(addr + STORE_BYTES, 0x81U, NULL, 0);
#endif
}
