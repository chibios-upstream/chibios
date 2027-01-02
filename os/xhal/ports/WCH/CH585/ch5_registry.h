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
 * @file    CH585/ch5_registry.h
 * @brief   CH585M and CH587W package capabilities.
 *
 * @addtogroup HAL
 * @{
 */

#ifndef CH5_REGISTRY_H
#define CH5_REGISTRY_H

#if defined(CH585M) == defined(CH587W)
#error "Select exactly one of CH585M and CH587W in board.h"
#elif defined(CH587W)
/* The CH586 has the same ID.*/
#define CH5_EXPECTED_ID             0x89U
#else
#define CH5_EXPECTED_ID             0x93U
#endif

/*===========================================================================*/
/* Platform capabilities.                                                    */
/*===========================================================================*/

/**
 * @name    CH585M and CH587W capabilities
 * @{
 */
/* GPIO attributes. Masks of the pads bonded out in the package.*/
#define CH5_GPIOA_MASK              0x00FFFFU
#define CH5_GPIOB_MASK              0xFFFFFFU
#if defined(CH587W)
#define CH5_GPIOC_MASK              0x03FFFFU
#endif
#define CH5_GPIO_HAS_SET            TRUE
/* The CH585 has edge polarity in OUT but no EDGE_TYPE registers. Those of
   the CH587 are not used, the driver works in the same way on both.
   Keep the default interrupt routing for PB8 and PB9.*/
#define CH5_GPIO_SOFT_EDGES         TRUE
#define CH5_GPIOB_IRQ_MASK          0x00FFFFU

/* UART attributes. The FIFOs of the other units have 8 bytes.*/
#define CH5_HAS_UART0               TRUE
#define CH5_HAS_UART1               TRUE
#define CH5_HAS_UART2               TRUE
#define CH5_HAS_UART3               TRUE
#if defined(CH587W)
#define CH5_UART0_FIFO_SIZE         32U
#else
#define CH5_UART0_FIFO_SIZE         8U
#endif

/* USB attributes. The full speed controller, device mode, on PB10 (D-)
   and PB11 (D+), CH587 datasheet chapter 18. WCH_USBFS_CH5 selects the CH5
   variant of the USBFSv2 driver. The DMA address registers want word
   writes. They keep 18 bits, all of the SRAM, the datasheet names 17. The
   driver has not been tried on the CH585.*/
#if defined(CH587W)
#define CH5_HAS_USBFS               TRUE
#else
#define CH5_HAS_USBFS               FALSE
#endif
#define WCH_USBFS_CH5               TRUE
#define WCH_USBFS_WIDE_DMA          TRUE
#define WCH_USBFS_SRAM_SIZE         (256U * 1024U)
#define WCH_USBFS_DEBUG_PINS        FALSE

/* Radio attributes. The type selects the register layout and the settings,
   the base address is the one of the memory that the radio can access. The
   CH587 has the baseband registers of the CH572 and the transceiver
   registers of the CH585.*/
#define CH5_HAS_RADIO               TRUE
#if defined(CH587W)
#define CH5_RADIO_TYPE              587U
#else
#define CH5_RADIO_TYPE              585U
#endif
#define CH5_RADIO_RAM_BASE          0x20000000U
/** @} */

#endif /* CH5_REGISTRY_H */

/** @} */
