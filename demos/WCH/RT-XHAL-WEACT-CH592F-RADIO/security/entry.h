/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
typedef struct {
  uint8_t waiting, digits;
  uint32_t value;
} KeyEntry;

static inline void key_clear(KeyEntry *e) {
  volatile uint8_t *p = (volatile uint8_t *)e;

  for (unsigned i = 0;i<sizeof *e;++i) p[i] = 0;
}

/* Accept six decimal digits followed by LF from the local pairing console. */
/* Neither keyboard events nor diagnostic commands share this input. */
static inline int key_digit(KeyEntry *e, unsigned char c) {
  if (!e->waiting) return 0;
  if (c == '\n' && e->digits == 6) {
    e->waiting = 0;
    return 1;
  }
  if (c<'0' || c>'9' || e->digits == 6) {
    key_clear(e);
    return -1;
  }
  ++e->digits;
  e->value = e->value*10+c-'0';
  return 0;
}
