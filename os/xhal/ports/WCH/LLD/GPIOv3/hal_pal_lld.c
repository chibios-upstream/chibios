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
 * @file    GPIOv3/hal_pal_lld.c
 * @brief   CH5xx port and pad low level driver.
 *
 * @addtogroup PAL
 * @{
 */

#include "hal.h"

#if HAL_USE_PAL || defined(__DOXYGEN__)

#if PAL_USE_CALLBACKS || PAL_USE_WAIT
palevent_t _pal_events[PAL_CH5_EVENT_COUNT];
static uint16_t both_edges[PAL_CH5_EVENT_COUNT / 16U];

static CH5_GPIOIRQ_TypeDef *gpio_irq(ioportid_t port) {

  return port == GPIOA ? GPIOA_IRQ : GPIOB_IRQ;
}

/* The CH592F can read EDGE_TYPE back as zero after a write. For those
   lines select the polarity opposite to the sampled level. Transitions
   faster than the interrupt can be serviced may coalesce. */
static void arm_opposite(ioportid_t port, uint32_t flags) {
  uint32_t pads = flags;

  if (port == GPIOB) {
    /* Interrupt bits 8 and 9 are PB22 and PB23. */
    pads = (flags & ~0x300U) | ((flags & 0x300U) << 14);
  }
  __pal_lld_writegroup(port, pads, ~port->PIN);
}
#endif

/**
 * @brief   Initializes the I/O events.
 */
void _pal_lld_init(void) {

#if PAL_USE_CALLBACKS || PAL_USE_WAIT
  unsigned i;

  GPIOA_IRQ->EN = 0U;
  both_edges[0] = 0U;
  GPIOB_IRQ->EN = 0U;
  both_edges[1] = 0U;
  for (i = 0U; i < PAL_CH5_EVENT_COUNT; i++) {
    _pal_init_event(i);
  }
#endif
}

/**
 * @brief   Configures a group of pads without changing the output latch.
 * @note    The pull-down bit selects drive strength in output mode.
 */
void _pal_lld_setgroupmode(ioportid_t port, ioportmask_t mask,
                           iomode_t mode) {
  bool output;
  syssts_t sts;

  mask &= PAL_CH5_PAD_MASK(port);
  output = (mode == PAL_MODE_OUTPUT_PUSHPULL) ||
           (mode == PAL_CH5_OUTPUT_HIGH_DRIVE);
  chDbgCheck(output || (mode == PAL_MODE_RESET) ||
             (mode == PAL_MODE_UNCONNECTED) || (mode == PAL_MODE_INPUT) ||
             (mode == PAL_MODE_INPUT_PULLUP) ||
             (mode == PAL_MODE_INPUT_PULLDOWN));

  sts = chSysGetStatusAndLockX();
  if (!output) {
    port->DIR &= ~mask;
  }
  port->PU &= ~mask;
  port->PD_DRV &= ~mask;
  if ((mode == PAL_MODE_INPUT_PULLUP) || (mode == PAL_MODE_UNCONNECTED)) {
    port->PU |= mask;
  }
  if ((mode == PAL_MODE_INPUT_PULLDOWN) ||
      (mode == PAL_CH5_OUTPUT_HIGH_DRIVE)) {
    port->PD_DRV |= mask;
  }
  if (output) {
    port->DIR |= mask;
  }
  chSysRestoreStatusX(sts);
}

#if PAL_USE_CALLBACKS || PAL_USE_WAIT

/**
 * @brief   Configures GPIO polarity and edge detection for an input.
 * @note    Interrupt polarity shares the pad output latch.
 */
void _pal_lld_enablepadevent(ioportid_t port, iopadid_t pad,
                            ioeventmode_t mode) {
  CH5_GPIOIRQ_TypeDef *irq = gpio_irq(port);
  uint32_t index = __pal_lld_event(port, pad);
  unsigned bank = index >> 4;
  uint32_t bit = 1U << (index & 15U);

  chDbgCheck((mode == PAL_EVENT_MODE_RISING_EDGE) ||
             (mode == PAL_EVENT_MODE_FALLING_EDGE) ||
             (mode == PAL_EVENT_MODE_BOTH_EDGES) ||
             (mode == PAL_CH5_EVENT_LEVEL_LOW) ||
             (mode == PAL_CH5_EVENT_LEVEL_HIGH));
  chDbgAssert((port->DIR & (1U << pad)) == 0U, "not an input");
  irq->EN &= ~bit;
  if ((mode & PAL_EVENT_MODE_EDGES_MASK) != 0U) {
    irq->MODE |= bit;
  }
  else {
    irq->MODE &= ~bit;
  }
  if (mode == PAL_EVENT_MODE_BOTH_EDGES) {
    both_edges[bank] |= bit;
    irq->EDGE_TYPE |= bit;
    if ((irq->EDGE_TYPE & bit) == 0U) {
      arm_opposite(port, bit);
    }
  }
  else {
    both_edges[bank] &= ~bit;
    irq->EDGE_TYPE &= ~bit;
    if ((mode == PAL_EVENT_MODE_RISING_EDGE) ||
        (mode == PAL_CH5_EVENT_LEVEL_HIGH)) {
      port->SET = 1U << pad;
    }
    else {
      port->CLR = 1U << pad;
    }
  }
  irq->IF = bit;
  irq->EN |= bit;
}

void _pal_lld_disablepadevent(ioportid_t port, iopadid_t pad) {
  CH5_GPIOIRQ_TypeDef *irq = gpio_irq(port);
  uint32_t index = __pal_lld_event(port, pad);
  uint32_t bit = 1U << (index & 15U);

  irq->EN &= ~bit;
  both_edges[index >> 4] &= ~bit;
  irq->IF = bit;
  _pal_clear_event(index);
}

bool _pal_lld_ispadeventenabled(ioportid_t port, iopadid_t pad) {
  uint32_t bit = 1U << (__pal_lld_event(port, pad) & 15U);

  return (gpio_irq(port)->EN & bit) != 0U;
}

/**
 * @brief   Dispatches active lines, masking level sources until rearmed.
 */
void _pal_lld_serve_interrupt(ioportid_t port) {
  CH5_GPIOIRQ_TypeDef *irq = gpio_irq(port);
  unsigned index = port == GPIOA ? 0U : 16U;
  uint32_t pending = irq->IF & irq->EN;
  uint32_t rearm = pending & both_edges[index >> 4] & ~irq->EDGE_TYPE;

  irq->EN &= ~(pending & ~irq->MODE);
  irq->IF = pending;
  if (rearm != 0U) {
    arm_opposite(port, rearm);
  }
  while (pending != 0U) {
    if ((pending & 1U) != 0U) {
      _pal_isr_code(index);
    }
    pending >>= 1;
    index++;
  }
}
#endif /* PAL_USE_CALLBACKS || PAL_USE_WAIT */

#endif /* HAL_USE_PAL */

/** @} */
