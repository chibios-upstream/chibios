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
#define BOND_REFUSE_DAMAGED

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
  unsigned damaged = 0;

  memset(s, 0, sizeof *s);
  memset(s->bytes, 0xff, STORE_BYTES);
  for (unsigned addr = SLOT0;addr <= SLOT1;addr += SECTOR) {
    StoreHeader h;
    uint32_t page[STORE_BYTES/4];
    int ours;

    if (store_read(addr, &h, sizeof h)) return 0;
    ours = h.mark == OWNER && h.seal == ~OWNER;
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
    if (store_read(addr+STORE_BYTES, page, sizeof page)) return 0;
    if (!h.version || h.crc != checksum(page, h.version)) {
      ++damaged;
      continue;
    }
    if (h.version>s->version) {
      memcpy(s->bytes, page, sizeof page);
      s->version = h.version;
      s->slot = addr;
    }
  }
#ifdef BOND_REFUSE_DAMAGED
  /* The open image also stores its next boot seed. Never choose an */
  /* Earlier stream after a detected CRC failure on the newest slot. */
  s->ok = !damaged;
#else
  s->ok = !damaged || s->version;
#endif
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
  if (store_erase(next) || store_write(next, &h, sizeof h) ||
    store_write(next+STORE_BYTES, page, sizeof page) ||
    store_read(next, &check, sizeof check) || memcmp(&check, &h, sizeof h) ||
    store_read(next+STORE_BYTES, verify, sizeof verify) || memcmp(verify, page, sizeof page)) {
    s->ok = 0;
    return 0;
  }
  memcpy(s->bytes, page, sizeof page);
  s->version = h.version;
  s->slot = next;
  return 1;
}
#endif
