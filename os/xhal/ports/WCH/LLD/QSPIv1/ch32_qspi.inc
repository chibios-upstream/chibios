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
 * @file    QSPIv1/ch32_qspi.inc
 * @brief   Shared QSPI handlers.
 *
 * @addtogroup CH32_QSPI_HANDLERS
 * @{
 */

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI1
#if !defined(CH32_IRQ_QSPI1_PRIORITY)
#error "CH32_IRQ_QSPI1_PRIORITY not defined in xmcuconf.h"
#endif
#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH32_IRQ_QSPI1_PRIORITY)
#error "Invalid IRQ priority assigned to CH32_IRQ_QSPI1_PRIORITY"
#endif
#endif

#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI2
#if !defined(CH32_IRQ_QSPI2_PRIORITY)
#error "CH32_IRQ_QSPI2_PRIORITY not defined in xmcuconf.h"
#endif
#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH32_IRQ_QSPI2_PRIORITY)
#error "Invalid IRQ priority assigned to CH32_IRQ_QSPI2_PRIORITY"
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

static inline void ch32_qspi_irq_init(void) {

#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI1
  pficEnableVector(CH32_QSPI1_NUMBER, CH32_IRQ_QSPI1_PRIORITY);
#endif
#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI2
  pficEnableVector(CH32_QSPI2_NUMBER, CH32_IRQ_QSPI2_PRIORITY);
#endif
}

static inline void ch32_qspi_irq_deinit(void) {

#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI1
  pficDisableVector(CH32_QSPI1_NUMBER);
#endif
#if HAL_USE_WSPI && CH32_WSPI_USE_QSPI2
  pficDisableVector(CH32_QSPI2_NUMBER);
#endif
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if (HAL_USE_WSPI && CH32_WSPI_USE_QSPI1) || defined(__DOXYGEN__)
/**
 * @brief   QSPI1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_QSPI1_HANDLER) {

  CH_IRQ_PROLOGUE();

  wspi_lld_serve_interrupt(&WSPID1);

  CH_IRQ_EPILOGUE();
}
#endif

#if (HAL_USE_WSPI && CH32_WSPI_USE_QSPI2) || defined(__DOXYGEN__)
/**
 * @brief   QSPI2 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_QSPI2_HANDLER) {

  CH_IRQ_PROLOGUE();

  wspi_lld_serve_interrupt(&WSPID2);

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/** @} */
