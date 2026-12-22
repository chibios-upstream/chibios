/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * CH572D and CH592F flash layout. These are the original profile owner marks.
 */

/**
 * @file    storage.h
 * @brief   Page access within the selected BLE identity partition.
 * @details Each raw transfer masks interrupts while executing from SRAM.
 *          A wedged port requests a hardware reset from SRAM.
 * @see     @ref ble_flash_hw
 *
 * @addtogroup HAL_BLE_ADAPTERS
 * @{
 */

#ifndef SC_STORAGE_H
#define SC_STORAGE_H

#include <stddef.h>
#include <stdint.h>

#if defined(DEMO_CH572)
#define BOND_AREA 0x38000U
#else
#define BOND_AREA 0x6C000U
#endif

#if defined(BLE_KEYBOARD)
#define BOND_STORE_BASE (BOND_AREA + 0x2000U)
#define OWNER 0x324B3543U
#else
#define BOND_STORE_BASE BOND_AREA
#define OWNER 0x3155534EU
#endif

enum { STORE_BYTES = 256, SECTOR = 4096, SLOT0 = BOND_STORE_BASE, SLOT1 = SLOT0+SECTOR };

/* Bytes from the slot base that store_erase() erases.*/
#if defined(DEMO_CH572)
enum { STORE_ERASE = SECTOR };
#else
enum { STORE_ERASE = 2*STORE_BYTES };
#endif

typedef struct {
  uint32_t mark, version, crc, seal;
} StoreHeader;

/* Preserve the deployed four-word header. The final aligned word
   is programmed separately after the verified payload is durable.*/
enum { STORE_SEAL = offsetof(StoreHeader, seal) };
_Static_assert(STORE_SEAL == 12U && sizeof(StoreHeader) == 16U,
               "unexpected identity header layout");

/**
 * @brief   Reads an aligned page or its header from the selected identity.
 * @note    Supply read/write/erase functions returning zero on success.
 *
 * @param[in] addr         address within the active profile
 * @param[out] data        destination for raw or mapped data
 * @param[in] len          sizeof(StoreHeader) for a header, STORE_BYTES
 *                         for a page
 * @return                 Zero on success, nonzero on address or device error.
 *
 * @api
 */
int store_read(uint32_t addr, void *data, uint32_t len);

/**
 * @brief   Programs a header prefix, seal or data page with interrupts disabled.
 * @details Code and constants used while XIP is unavailable must reside in
 *          SRAM.
 *
 * @param[in] addr         slot base, seal address or payload page
 * @param[in] data         word-aligned source in SRAM
 * @param[in] len          STORE_SEAL, 4 or STORE_BYTES respectively
 * @return                 Zero on success, nonzero on failure.
 *
 * @api
 */
int store_write(uint32_t addr, const void *data, uint32_t len);

/**
 * @brief   Erases the storage used by the specified slot.
 * @details The caller selects the inactive slot before starting a commit.
 *
 * @param[in] addr         SLOT0 or SLOT1 for this profile
 * @return                 Zero on success, nonzero on failure.
 *
 * @api
 */
int store_erase(uint32_t addr);

#endif

/** @} */
