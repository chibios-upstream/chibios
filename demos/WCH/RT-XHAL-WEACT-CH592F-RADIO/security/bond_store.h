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

/* Reads one slot. Only the header words and the payload page are ever
   programmed by a save, but the flash programs a range to zero before it
   erases it. An interrupted erase therefore leaves residue anywhere in the
   erased range. Bytes outside that range belong to somebody else. Do not
   give the stack write access.*/
enum { SLOT_FOREIGN, SLOT_CLEAN, SLOT_RESIDUE };
static int slot_read(uint32_t addr, StoreHeader *h, uint32_t *page) {
  int state = SLOT_CLEAN;

  if (store_read(addr, h, sizeof *h)) return SLOT_FOREIGN;
  for (unsigned i = 0;i<SECTOR;i += STORE_BYTES) {
    if (i == STORE_BYTES) continue;
    if (store_read(addr+i, page, STORE_BYTES)) return SLOT_FOREIGN;
    for (unsigned j = i ? 0 : sizeof *h/4;j<STORE_BYTES/4;++j) {
      if (page[j] == UINT32_MAX) continue;
      if (i >= STORE_ERASE) return SLOT_FOREIGN;
      state = SLOT_RESIDUE;
    }
  }
  return store_read(addr+STORE_BYTES, page, STORE_BYTES) ? SLOT_FOREIGN : state;
}

static int slot_blank(const StoreHeader *h, const uint32_t *page) {

  for (unsigned i = 0;i<STORE_BYTES/4;++i)
    if (page[i] != UINT32_MAX) return 0;
  return (h->mark & h->version & h->crc & h->seal) == UINT32_MAX;
}

static int store_open(BondStore *s) {
  StoreHeader h[2];
  uint32_t page[STORE_BYTES/4], next;
  unsigned staged = 0U;
  int state[2];

  memset(s, 0, sizeof *s);
  memset(s->bytes, 0xff, STORE_BYTES);
  /* The payload and its generation decide whether a programmed seal
     publishes a record. A cut while programming the seal leaves a good
     record behind a damaged seal. Taking it only ever rolls forward.
     A save starts from a completely erased slot, so residue rules out a
     record.*/
  for (unsigned i = 0;i<2U;++i) {
    state[i] = slot_read(SLOT0+i*SECTOR, &h[i], page);
    if (state[i] == SLOT_FOREIGN) return 0;
    if (state[i] == SLOT_CLEAN && h[i].mark == OWNER &&
        h[i].seal != UINT32_MAX && h[i].version &&
        h[i].crc == checksum(page, h[i].version) &&
        h[i].version>s->version) {
      memcpy(s->bytes, page, sizeof page);
      s->version = h[i].version;
      s->slot = SLOT0+i*SECTOR;
    }
  }
  next = s->version+1U;
  for (unsigned i = 0;i<2U;++i) {
    if (s->version && s->slot == SLOT0+i*SECTOR) continue;
    if (store_read(SLOT0+i*SECTOR+STORE_BYTES, page, sizeof page)) return 0;
    if (!s->version) {
      /* Nothing proves that the pair is ours yet. Accept blank storage
         and one verified prefix of the first generation.*/
      if (state[i] != SLOT_CLEAN) return 0;
      if (slot_blank(&h[i], page)) continue;
      if (h[i].mark != OWNER || h[i].seal != UINT32_MAX ||
          h[i].version != next || staged++) return 0;
      continue;
    }
    /* A committed record proves that both slots are ours. The other one
       is older or was being replaced when power failed. An erased seal
       was never published, the next save erases that slot again. A sealed
       next generation with one damaged field is a damaged newer record,
       and so is a newer one among residue. More damage than that is what
       is left of an unpublished update after a second cut.
       Never roll back the persistent seed after a committed update.*/
    if (h[i].mark == OWNER && h[i].version>s->version &&
        h[i].crc == checksum(page, h[i].version) &&
        state[i] == SLOT_RESIDUE) return 0;
    if (h[i].seal != UINT32_MAX &&
        ((h[i].version == next &&
          (h[i].mark == OWNER || h[i].seal == ~OWNER)) ||
         h[i].crc == checksum(page, next))) return 0;
  }
  s->ok = 1;
  return 1;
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
