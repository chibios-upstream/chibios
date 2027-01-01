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
 * @file    SDIOv1/ch32_sdio.inc
 * @brief   Shared SDIO handlers.
 *
 * @addtogroup CH32_SDIO_HANDLER
 * @{
 */

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if HAL_USE_SDC && CH32_SDC_USE_SDIO
#if !defined(CH32_IRQ_SDIO_PRIORITY)
#error "CH32_IRQ_SDIO_PRIORITY not defined in xmcuconf.h"
#endif
#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH32_IRQ_SDIO_PRIORITY)
#error "Invalid IRQ priority assigned to CH32_IRQ_SDIO_PRIORITY"
#endif
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

static inline void ch32_sdio_irq_init(void) {

#if HAL_USE_SDC && CH32_SDC_USE_SDIO
  pficEnableVector(CH32_SDIO_NUMBER, CH32_IRQ_SDIO_PRIORITY);
#endif
}

static inline void ch32_sdio_irq_deinit(void) {

#if HAL_USE_SDC && CH32_SDC_USE_SDIO
  pficDisableVector(CH32_SDIO_NUMBER);
#endif
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (HAL_USE_SDC && CH32_SDC_USE_SDIO) || defined(__DOXYGEN__)
/**
 * @brief   SDIO interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_SDIO_HANDLER) {

  CH_IRQ_PROLOGUE();

  sdc_lld_serve_interrupt(&SDCD1);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/** @} */
