/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * The UART and HID identities occupy the final four CodeFlash sectors.
 */
INCLUDE CH592.ld
ASSERT(LOADADDR(.ramtext) + SIZEOF(.ramtext) <= 0x6C000,
       "Application overlaps BLE identities")
