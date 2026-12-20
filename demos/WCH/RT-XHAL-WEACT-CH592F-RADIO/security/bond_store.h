/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 */
/* One opaque 256-byte stack record. The two reserved erase units are
 * checked for ownership before use. No bond bytes go to the debug UART.
 * CRC detects incomplete writes, it does not authenticate stored data.
 */
#ifndef DEMO_BLE_BOND_STORE_H
#define DEMO_BLE_BOND_STORE_H
#include <stdint.h>
#include <string.h>

#include "storage.h"

typedef struct {
  uint32_t slot, version;
  uint32_t bytes[STORE_BYTES/4];
  int ok;
} BondStore;

static uint32_t checksum(const uint32_t *data, uint32_t version) {
  uint32_t crc = ~version;

  for (unsigned i = 0;i<STORE_BYTES/4;++i) {
    crc ^= data[i];
    for (unsigned bit = 0;bit<32;++bit)
      crc = (crc >> 1)^((0u-(crc&1u))&0xedb88320u);
  }
  return ~crc;
}

static int store_open(BondStore *s) {
  uint32_t pending = 0U;
  unsigned pending_count = 0U;

  memset(s, 0, sizeof *s);
  memset(s->bytes, 0xff, STORE_BYTES);
  for (unsigned addr = SLOT0;addr <= SLOT1;addr += SECTOR) {
    StoreHeader h;
    uint32_t page[STORE_BYTES/4];
    int ours, staged;

    if (store_read(addr, &h, sizeof h)) return 0;
    /* Only a physically erased final word can mark an interrupted
       write. A damaged seal or a sealed record with a bad CRC is fatal.
       Never roll back the persistent seed after a committed update.*/
    staged = h.mark == OWNER && h.seal == UINT32_MAX;
    ours = h.mark == OWNER && (h.seal == ~OWNER || staged);
    /* Any unrecognized bytes, including in the unused tail, are */
    /* Somebody else's data. Do not give the stack write access. */
    for (unsigned i = 0;i<SECTOR;i += STORE_BYTES) {
      unsigned start = ours && i == 0 ? sizeof h/4 : 0;

      if (store_read(addr+i, page, STORE_BYTES)) return 0;
      if (ours && i == STORE_BYTES) continue;
      for (unsigned j = start;j<STORE_BYTES/4;++j)
        if (page[j] != UINT32_MAX) return 0;
    }
    if (!ours) continue;
    if (staged) {
      pending = h.version;
      pending_count++;
      continue;
    }
    if (store_read(addr+STORE_BYTES, page, sizeof page)) return 0;
    if (!h.version || h.crc != checksum(page, h.version)) {
      return 0;
    }
    if (h.version>s->version) {
      memcpy(s->bytes, page, sizeof page);
      s->version = h.version;
      s->slot = addr;
    }
  }
  /* A verified prefix may only describe the next unused generation.
     A blank or partial owner, foreign tail or two provisional records
     are never a reason to erase any storage. A completely blank pair
     still provisions normally.*/
  s->ok = (pending_count == 0U) ||
          ((pending_count == 1U) && (s->version != UINT32_MAX) &&
           (pending == s->version + 1U));
  return s->ok;
}

static int store_save(BondStore *s, unsigned offset, const void *data, unsigned len) {
  uint32_t next = s->slot == SLOT0 ? SLOT1 : SLOT0;
  uint32_t page[STORE_BYTES/4], verify[STORE_BYTES/4];
  StoreHeader h, check;

  if (!s->ok || offset>STORE_BYTES || len>STORE_BYTES-offset ||
    s->version == UINT32_MAX) return 0;
  memcpy(page, s->bytes, sizeof page);
  memcpy((uint8_t *)page+offset, data, len);
  if (!memcmp(s->bytes, page, sizeof page)) return 1;
  h = (StoreHeader) {OWNER, s->version+1, checksum(page, s->version+1), ~OWNER};
  /* Never touch the active sector. Verify the erased seal and the
     header prefix before writing payload. Publish only after readback.
     An older completed record and a new completed record are identical
     on flash, so updating the firmware does not require pairing again.*/
  if (store_erase(next) ||
      store_write(next, &h, STORE_SEAL) ||
      store_read(next, &check, sizeof check) ||
      memcmp(&check, &h, STORE_SEAL) || check.seal != UINT32_MAX ||
      store_write(next + STORE_BYTES, page, sizeof page) ||
      store_read(next + STORE_BYTES, verify, sizeof verify) ||
      memcmp(verify, page, sizeof page) ||
      store_write(next + STORE_SEAL, &h.seal, sizeof h.seal) ||
      store_read(next, &check, sizeof check) ||
      memcmp(&check, &h, sizeof h)) {
    s->ok = 0;
    return 0;
  }
  memcpy(s->bytes, page, sizeof page);
  s->version = h.version;
  s->slot = next;
  return 1;
}
#endif
