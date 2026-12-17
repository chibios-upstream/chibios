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
 * @file    GPIOv3/hal_pal_lld.h
 * @brief   CH5xx port and pad low level driver.
 *
 * @addtogroup PAL
 * @{
 */

#ifndef HAL_PAL_LLD_H
#define HAL_PAL_LLD_H

#if HAL_USE_PAL || defined(__DOXYGEN__)

#define PAL_NEW_INIT
#define PAL_IOPORTS_WIDTH               24
#define PAL_WHOLE_PORT                  0xFFFFFFU
#define PAL_CH5_EVENT_COUNT             32U
#define PAL_CH5_PAD_MASK(port)          ((port) == GPIOA ? CH5_GPIOA_MASK : CH5_GPIOB_MASK)
#define PAL_NOLINE                      0U

/* These ports have no hardware open drain output. Analog input selection
   belongs to the corresponding analog peripheral.*/
#undef PAL_MODE_OUTPUT_OPENDRAIN
#undef PAL_MODE_INPUT_ANALOG
#define PAL_CH5_OUTPUT_HIGH_DRIVE       8U
#define PAL_CH5_EVENT_LEVEL_LOW         4U
#define PAL_CH5_EVENT_LEVEL_HIGH        8U

typedef uint32_t ioportmask_t;
typedef uint32_t iomode_t;
typedef uint32_t ioline_t;
typedef uint32_t ioeventmode_t;
typedef CH5_GPIO_TypeDef * ioportid_t;
typedef uint32_t iopadid_t;

#define IOPORT1                         GPIOA
#define IOPORT2                         GPIOB

/* Each port is aligned on a 32-byte boundary.*/
#define PAL_LINE(port, pad)             ((ioline_t)(port) | (pad))
#define PAL_PORT(line)                  ((ioportid_t)((line) & ~31U))
#define PAL_PAD(line)                   ((line) & 31U)

#define pal_lld_init()                  _pal_lld_init()
#define pal_lld_readport(port)          ((port)->PIN)
#define pal_lld_readlatch(port)         ((port)->OUT)
#define pal_lld_writeport(port, bits)   ((port)->OUT = (bits) & PAL_WHOLE_PORT)
#define pal_lld_setport(port, bits)     ((port)->SET = (bits) & PAL_WHOLE_PORT)
#define pal_lld_clearport(port, bits)   ((port)->CLR = (bits) & PAL_WHOLE_PORT)
#define pal_lld_toggleport(port, bits)   __pal_lld_toggleport(port, bits)
#define pal_lld_writegroup(port, mask, offset, bits)                        \
  __pal_lld_writegroup(port, (uint32_t)(mask) << (offset),                  \
                       (uint32_t)(bits) << (offset))
#define pal_lld_writepad(port, pad, bit) pal_lld_writegroup(port, 1U, pad, bit)
#define pal_lld_setgroupmode(port, mask, offset, mode)                      \
  _pal_lld_setgroupmode(port, (uint32_t)(mask) << (offset), mode)

#if PAL_USE_WAIT || PAL_USE_CALLBACKS
extern palevent_t _pal_events[PAL_CH5_EVENT_COUNT];
#define pal_lld_get_pad_event(port, pad)                                    \
  (&_pal_events[__pal_lld_event(port, pad)])
#define pal_lld_get_line_event(line)                                        \
  pal_lld_get_pad_event(PAL_PORT(line), PAL_PAD(line))
#define pal_lld_enablepadevent(port, pad, mode)                             \
  _pal_lld_enablepadevent(port, pad, mode)
#define pal_lld_disablepadevent(port, pad)                                  \
  _pal_lld_disablepadevent(port, pad)
#define pal_lld_ispadeventenabled(port, pad)                                \
  _pal_lld_ispadeventenabled(port, pad)

/* PB22 and PB23 occupy interrupt slots 8 and 9 on port B.*/
static inline uint32_t __pal_lld_event(ioportid_t port, iopadid_t pad) {

  chDbgCheck((pad < PAL_IOPORTS_WIDTH) &&
             (((port == GPIOA) && ((CH5_GPIOA_MASK & (1U << pad)) != 0U)) ||
              ((port == GPIOB) && ((CH5_GPIOB_MASK & (1U << pad)) != 0U))));
  return (port == GPIOA ? 0U : 16U) + ((pad >= 22U ? pad - 14U : pad) & 15U);
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void _pal_lld_init(void);
  void _pal_lld_setgroupmode(ioportid_t port, ioportmask_t mask,
                             iomode_t mode);
#if PAL_USE_WAIT || PAL_USE_CALLBACKS
  void _pal_lld_enablepadevent(ioportid_t port, iopadid_t pad,
                              ioeventmode_t mode);
  void _pal_lld_disablepadevent(ioportid_t port, iopadid_t pad);
  bool _pal_lld_ispadeventenabled(ioportid_t port, iopadid_t pad);
  void _pal_lld_serve_interrupt(ioportid_t port);
#endif
#ifdef __cplusplus
}
#endif

/* Write-only aliases preserve unrelated pins without a port read. The
   selected pins can change in two steps when some rise and others fall.*/
static inline void __pal_lld_writegroup(ioportid_t port, uint32_t mask,
                                        uint32_t bits) {

  mask &= PAL_CH5_PAD_MASK(port);
  port->CLR = mask & ~bits;
  port->SET = mask & bits;
}

static inline void __pal_lld_toggleport(ioportid_t port, uint32_t mask) {

  __pal_lld_writegroup(port, mask, ~port->OUT);
}

#endif /* HAL_USE_PAL */
#endif /* HAL_PAL_LLD_H */

/** @} */
