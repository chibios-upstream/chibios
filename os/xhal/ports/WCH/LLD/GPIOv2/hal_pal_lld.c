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
 * @file    GPIOv2/hal_pal_lld.c
 * @brief   WCH PAL low level driver code.
 *
 * @addtogroup PAL
 * @{
 */

#include "hal.h"

#if HAL_USE_PAL || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/* Pad configurations, four bits per pad: CNF in bits 3:2, MODE in bits
   1:0. Any non-zero MODE is an output, there is a single output speed.*/
#define CFG_ANALOG                      0x0U
#define CFG_INPUT_FLOATING              0x4U
#define CFG_INPUT_PULL                  0x8U
#define CFG_OUTPUT_PUSHPULL             0x1U
#define CFG_ALTERNATE_PUSHPULL          0x9U

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   PAL driver initialization.
 * @note    The clocks of the GPIO ports and of the AFIO block are enabled,
 *          the initial pads setup is a board matter.
 *
 * @notapi
 */
void _pal_lld_init(void) {

  rccEnableGPIO(true);
}

/**
 * @brief   Pads mode setup.
 * @details This function programs a pads group belonging to the same port
 *          with the specified mode.
 * @note    The pull direction of an input with a pull resistor is the
 *          state of the output latch, the latch is written for those modes.
 *
 * @param[in] port      the port identifier
 * @param[in] mask      the group mask
 * @param[in] mode      the mode
 *
 * @notapi
 */
void _pal_lld_setgroupmode(ioportid_t port,
                           ioportmask_t mask,
                           iomode_t mode) {
  __IO uint32_t *cfgr;
  uint32_t cfg, bit, shift;

  mask &= PAL_WHOLE_PORT;

  /* Configuration bits of each pad for the requested mode.*/
  switch (mode & PAL_CH32_MODE_MASK) {
  case PAL_CH32_MODE_INPUT:
    switch (mode & PAL_CH32_PUPDR_MASK) {
    case PAL_CH32_PUPDR_PULLUP:
      __pal_lld_setport(port, mask);
      cfg = CFG_INPUT_PULL;
      break;
    case PAL_CH32_PUPDR_PULLDOWN:
      port->BCR = mask;
      cfg = CFG_INPUT_PULL;
      break;
    default:
      cfg = CFG_INPUT_FLOATING;
      break;
    }
    break;
  case PAL_CH32_MODE_OUTPUT:
    cfg = CFG_OUTPUT_PUSHPULL;
    break;
  case PAL_CH32_MODE_ALTERNATE:
    cfg = CFG_ALTERNATE_PUSHPULL;
    break;
  default:
    cfg = CFG_ANALOG;
    break;
  }

  for (bit = 0U; bit < 24U; bit++) {
    if ((mask & (1U << bit)) != 0U) {
      shift = (bit & 7U) * 4U;
      if (bit < 8U) {
        cfgr = &port->CFGLR;
      }
      else if (bit < 16U) {
        cfgr = &port->CFGHR;
      }
      else {
        cfgr = &port->CFGXR;
      }
      *cfgr = (*cfgr & ~(15U << shift)) | (cfg << shift);
    }
  }
}

#endif /* HAL_USE_PAL */

/** @} */
