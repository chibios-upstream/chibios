/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Reserve the final four CodeFlash sectors across both profiles.
 */
INCLUDE CH57x.ld
ASSERT(LOADADDR(.ramtext) + SIZEOF(.ramtext) <= 0x38000,
       "CH572D application overlaps BLE identities")
