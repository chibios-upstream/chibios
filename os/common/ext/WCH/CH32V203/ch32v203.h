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
 * @file    WCH/ch32v203.h
 * @brief   Device file for the WCH CH32V203.
 * @note    Register data derived from ch32-data
 *          (https://github.com/ch32-rs/ch32-data), Copyright (c) 2023
 *          Andelf, used under the Apache License 2.0. Generated from its
 *          revision 52e2ed8 by tools/wch/gen_ch32_header.py, with the
 *          corrections listed there, and with the register names of the
 *          CH32V203 reference manual. Change the generator and regenerate,
 *          do not edit by hand.
 * @note    The core peripherals, PFIC and SysTick, are defined by the
 *          RISCV-QINGKE kernel port.
 *
 * @defgroup CMSIS_CH32V203 CH32V203 Device File
 * @ingroup CMSIS_DEVICE
 * @{
 */

#ifndef CH32V203_H
#define CH32V203_H

#include <stdint.h>

#if !defined(__I)
#define __I                             volatile const
#endif
#if !defined(__O)
#define __O                             volatile
#endif
#if !defined(__IO)
#define __IO                            volatile
#endif

/**
 * @name    Interrupt numbers
 * @{
 */
#define WWDG_IRQn                               16U
#define PVD_IRQn                                17U
#define TAMPER_IRQn                             18U
#define RTC_IRQn                                19U
#define FLASH_IRQn                              20U
#define RCC_IRQn                                21U
#define EXTI0_IRQn                              22U
#define EXTI1_IRQn                              23U
#define EXTI2_IRQn                              24U
#define EXTI3_IRQn                              25U
#define EXTI4_IRQn                              26U
#define DMA1_CHANNEL1_IRQn                      27U
#define DMA1_CHANNEL2_IRQn                      28U
#define DMA1_CHANNEL3_IRQn                      29U
#define DMA1_CHANNEL4_IRQn                      30U
#define DMA1_CHANNEL5_IRQn                      31U
#define DMA1_CHANNEL6_IRQn                      32U
#define DMA1_CHANNEL7_IRQn                      33U
#define ADC_IRQn                                34U
#define USB_HP_CAN1_TX_IRQn                     35U
#define USB_LP_CAN1_RX0_IRQn                    36U
#define CAN1_RX1_IRQn                           37U
#define CAN1_SCE_IRQn                           38U
#define EXTI9_5_IRQn                            39U
#define TIM1_BRK_IRQn                           40U
#define TIM1_UP_IRQn                            41U
#define TIM1_TRG_COM_IRQn                       42U
#define TIM1_CC_IRQn                            43U
#define TIM2_IRQn                               44U
#define TIM3_IRQn                               45U
#define TIM4_IRQn                               46U
#define I2C1_EV_IRQn                            47U
#define I2C1_ER_IRQn                            48U
#define I2C2_EV_IRQn                            49U
#define I2C2_ER_IRQn                            50U
#define SPI1_IRQn                               51U
#define SPI2_IRQn                               52U
#define USART1_IRQn                             53U
#define USART2_IRQn                             54U
#define USART3_IRQn                             55U
#define EXTI15_10_IRQn                          56U
#define RTC_ALARM_IRQn                          57U
#define USB_WKUP_IRQn                           58U
#define USBFS_IRQn                              59U
#define USBFS_WKUP_IRQn                         60U
#define UART4_IRQn                              61U
#define DMA1_CHANNEL8_IRQn                      62U
/** @} */

/*===========================================================================*/
/* Register blocks.                                                          */
/*===========================================================================*/

/**
 * @brief   General purpose timer, 16bit.
 */
typedef struct {
  __IO uint32_t  CTLR1;  /* 0x00 control register 1. */
  __IO uint32_t  CTLR2;  /* 0x04 control register 2. */
  __IO uint32_t  SMCFGR;  /* 0x08 slave mode control register. */
  __IO uint32_t  DMAINTENR;  /* 0x0C DMA/Interrupt enable register. */
  __IO uint32_t  INTFR;  /* 0x10 status register. */
  __IO uint32_t  SWEVGR;  /* 0x14 event generation register. */
  union {
    __IO uint32_t  CHCTLR_Input[2];  /* 0x18 capture/compare mode register 1 (input mode). */
    __IO uint32_t  CHCTLR_Output[2];  /* 0x18 capture/compare mode register 1 (output mode). */
  };
  __IO uint32_t  CCER;  /* 0x20 capture/compare enable register. */
  __IO uint16_t  CNT;  /* 0x24 counter. */
       uint16_t  RESERVED0;
  __IO uint16_t  PSC;  /* 0x28 prescaler. */
       uint16_t  RESERVED1;
  __IO uint16_t  ATRLR;  /* 0x2C auto-reload register. */
       uint16_t  RESERVED2;
       uint32_t  RESERVED3;
  __IO uint16_t  CHCVR0;  /* 0x34 capture/compare register 1. */
       uint16_t  RESERVED4;
  __IO uint16_t  CHCVR1;  /* 0x38 capture/compare register 1. */
       uint16_t  RESERVED5;
  __IO uint16_t  CHCVR2;  /* 0x3C capture/compare register 1. */
       uint16_t  RESERVED6;
  __IO uint16_t  CHCVR3;  /* 0x40 capture/compare register 1. */
       uint16_t  RESERVED7;
       uint32_t  RESERVED8;
  __IO uint32_t  DMACFGR;  /* 0x48 DMA control register. */
  __IO uint32_t  DMAADR;  /* 0x4C DMA address for full transfer. */
} GPTM_TypeDef;

/**
 * @brief   Real time clock.
 */
typedef struct {
  __IO uint32_t  CTLRH;  /* 0x00 RTC Control Register High. */
  __IO uint32_t  CTLRL;  /* 0x04 RTC Control Register Low. */
  __O  uint32_t  PSCRH;  /* 0x08 RTC Prescaler Load Register High. */
  __O  uint32_t  PSCRL;  /* 0x0C RTC Prescaler Load Register Low. */
  __I  uint32_t  DIVH;  /* 0x10 RTC Prescaler Divider Register High. */
  __I  uint32_t  DIVL;  /* 0x14 RTC Prescaler Divider Register Low. */
  __IO uint32_t  CNTH;  /* 0x18 RTC Counter Register High. */
  __IO uint32_t  CNTL;  /* 0x1C RTC Counter Register Low. */
  __O  uint32_t  ALRMH;  /* 0x20 RTC Alarm Register High. */
  __O  uint32_t  ALRML;  /* 0x24 RTC Alarm Register Low. */
} RTC_TypeDef;

/**
 * @brief   Window watchdog.
 */
typedef struct {
  __IO uint16_t  CTLR;  /* 0x00 control register. */
       uint16_t  RESERVED0;
  __IO uint16_t  CFGR;  /* 0x04 configuration register. */
       uint16_t  RESERVED1;
  __IO uint16_t  STATR;  /* 0x08 status register. */
} WWDG_TypeDef;

/**
 * @brief   Independent watchdog.
 */
typedef struct {
  __IO uint16_t  CTLR;  /* 0x00 control register. */
       uint16_t  RESERVED0;
  __IO uint16_t  PSCR;  /* 0x04 prescaler register. */
       uint16_t  RESERVED1;
  __IO uint16_t  RLDR;  /* 0x08 reload register. */
       uint16_t  RESERVED2;
  __IO uint16_t  STATR;  /* 0x0C status register. */
} IWDG_TypeDef;

/**
 * @brief   Serial peripheral interface.
 */
typedef struct {
  __IO uint32_t  CTLR1;  /* 0x00 control register 1. */
  __IO uint32_t  CTLR2;  /* 0x04 control register 2. */
  __IO uint32_t  STATR;  /* 0x08 status register. */
  __IO uint32_t  DATAR;  /* 0x0C data register. */
  __IO uint32_t  CRCR;  /* 0x10 CRCR polynomial register. */
  __I  uint32_t  RCRCR;  /* 0x14 RX CRC register. */
  __I  uint32_t  TCRCR;  /* 0x18 TX CRC register. */
  __IO uint32_t  I2S_CFGR;  /* 0x1C SPI_I2S configure register. */
  __IO uint32_t  I2SPR;  /* 0x20 SPI_I2S prescaler register. */
  __IO uint32_t  HSCR;  /* 0x24 high speed control register. */
} SPI_TypeDef;

/**
 * @brief   Universal synchronous asynchronous receiver transmitter.
 */
typedef struct {
  __IO uint32_t  STATR;  /* 0x00 Status register. */
  __IO uint32_t  DATAR;  /* 0x04 Data register. */
  __IO uint32_t  BRR;  /* 0x08 Baud rate register. */
  __IO uint32_t  CTLR1;  /* 0x0C Control register 1. */
  __IO uint32_t  CTLR2;  /* 0x10 Control register 2. */
  __IO uint32_t  CTLR3;  /* 0x14 Control register 3. */
  __IO uint32_t  GPR;  /* 0x18 Guard time and prescaler register. */
} USART_TypeDef;

/**
 * @brief   Inter integrated circuit.
 */
typedef struct {
  __IO uint32_t  CTLR1;  /* 0x00 Control register 1. */
  __IO uint32_t  CTLR2;  /* 0x04 Control register 2. */
  __IO uint32_t  OADDR1;  /* 0x08 Own address register 1. */
  __IO uint32_t  OADDR2;  /* 0x0C Own address register 2. */
  __IO uint32_t  DATAR;  /* 0x10 Data register. */
  __IO uint32_t  STAR1;  /* 0x14 Status register 1. */
  __I  uint32_t  STAR2;  /* 0x18 Status register 2. */
  __IO uint32_t  CKCFGR;  /* 0x1C Clock control register. */
  __IO uint32_t  RTR;  /* 0x20 Raise time register. */
} I2C_TypeDef;

/**
 * @brief   Universal serial bus full-speed device interface.
 */
typedef struct {
  __IO uint16_t  EPR0;  /* 0x00 endpoint register. 0 to 7. */
       uint16_t  RESERVED0;
  __IO uint16_t  EPR1;  /* 0x04 endpoint register. 0 to 7. */
       uint16_t  RESERVED1;
  __IO uint16_t  EPR2;  /* 0x08 endpoint register. 0 to 7. */
       uint16_t  RESERVED2;
  __IO uint16_t  EPR3;  /* 0x0C endpoint register. 0 to 7. */
       uint16_t  RESERVED3;
  __IO uint16_t  EPR4;  /* 0x10 endpoint register. 0 to 7. */
       uint16_t  RESERVED4;
  __IO uint16_t  EPR5;  /* 0x14 endpoint register. 0 to 7. */
       uint16_t  RESERVED5;
  __IO uint16_t  EPR6;  /* 0x18 endpoint register. 0 to 7. */
       uint16_t  RESERVED6;
  __IO uint16_t  EPR7;  /* 0x1C endpoint register. 0 to 7. */
       uint16_t  RESERVED7;
       uint32_t  RESERVED8[8];
  __IO uint16_t  CNTR;  /* 0x40 control register. */
       uint16_t  RESERVED9;
  __IO uint16_t  ISTR;  /* 0x44 interrupt status register. */
       uint16_t  RESERVED10;
  __I  uint16_t  FNR;  /* 0x48 frame number register. */
       uint16_t  RESERVED11;
  __IO uint16_t  DADDR;  /* 0x4C device address. */
       uint16_t  RESERVED12;
  __IO uint32_t  BTABLE;  /* 0x50 Buffer table address. */
} USBD_USB_TypeDef;

/**
 * @brief   USB Endpoint memory
 */
typedef struct {
  __IO uint16_t  MEM0;  /* 0x00 USB Endpoint memory */
       uint16_t  RESERVED0;
  __IO uint16_t  MEM1;  /* 0x04 USB Endpoint memory */
       uint16_t  RESERVED1;
  __IO uint16_t  MEM2;  /* 0x08 USB Endpoint memory */
       uint16_t  RESERVED2;
  __IO uint16_t  MEM3;  /* 0x0C USB Endpoint memory */
       uint16_t  RESERVED3;
  __IO uint16_t  MEM4;  /* 0x10 USB Endpoint memory */
       uint16_t  RESERVED4;
  __IO uint16_t  MEM5;  /* 0x14 USB Endpoint memory */
       uint16_t  RESERVED5;
  __IO uint16_t  MEM6;  /* 0x18 USB Endpoint memory */
       uint16_t  RESERVED6;
  __IO uint16_t  MEM7;  /* 0x1C USB Endpoint memory */
       uint16_t  RESERVED7;
  __IO uint16_t  MEM8;  /* 0x20 USB Endpoint memory */
       uint16_t  RESERVED8;
  __IO uint16_t  MEM9;  /* 0x24 USB Endpoint memory */
       uint16_t  RESERVED9;
  __IO uint16_t  MEM10;  /* 0x28 USB Endpoint memory */
       uint16_t  RESERVED10;
  __IO uint16_t  MEM11;  /* 0x2C USB Endpoint memory */
       uint16_t  RESERVED11;
  __IO uint16_t  MEM12;  /* 0x30 USB Endpoint memory */
       uint16_t  RESERVED12;
  __IO uint16_t  MEM13;  /* 0x34 USB Endpoint memory */
       uint16_t  RESERVED13;
  __IO uint16_t  MEM14;  /* 0x38 USB Endpoint memory */
       uint16_t  RESERVED14;
  __IO uint16_t  MEM15;  /* 0x3C USB Endpoint memory */
       uint16_t  RESERVED15;
  __IO uint16_t  MEM16;  /* 0x40 USB Endpoint memory */
       uint16_t  RESERVED16;
  __IO uint16_t  MEM17;  /* 0x44 USB Endpoint memory */
       uint16_t  RESERVED17;
  __IO uint16_t  MEM18;  /* 0x48 USB Endpoint memory */
       uint16_t  RESERVED18;
  __IO uint16_t  MEM19;  /* 0x4C USB Endpoint memory */
       uint16_t  RESERVED19;
  __IO uint16_t  MEM20;  /* 0x50 USB Endpoint memory */
       uint16_t  RESERVED20;
  __IO uint16_t  MEM21;  /* 0x54 USB Endpoint memory */
       uint16_t  RESERVED21;
  __IO uint16_t  MEM22;  /* 0x58 USB Endpoint memory */
       uint16_t  RESERVED22;
  __IO uint16_t  MEM23;  /* 0x5C USB Endpoint memory */
       uint16_t  RESERVED23;
  __IO uint16_t  MEM24;  /* 0x60 USB Endpoint memory */
       uint16_t  RESERVED24;
  __IO uint16_t  MEM25;  /* 0x64 USB Endpoint memory */
       uint16_t  RESERVED25;
  __IO uint16_t  MEM26;  /* 0x68 USB Endpoint memory */
       uint16_t  RESERVED26;
  __IO uint16_t  MEM27;  /* 0x6C USB Endpoint memory */
       uint16_t  RESERVED27;
  __IO uint16_t  MEM28;  /* 0x70 USB Endpoint memory */
       uint16_t  RESERVED28;
  __IO uint16_t  MEM29;  /* 0x74 USB Endpoint memory */
       uint16_t  RESERVED29;
  __IO uint16_t  MEM30;  /* 0x78 USB Endpoint memory */
       uint16_t  RESERVED30;
  __IO uint16_t  MEM31;  /* 0x7C USB Endpoint memory */
       uint16_t  RESERVED31;
  __IO uint16_t  MEM32;  /* 0x80 USB Endpoint memory */
       uint16_t  RESERVED32;
  __IO uint16_t  MEM33;  /* 0x84 USB Endpoint memory */
       uint16_t  RESERVED33;
  __IO uint16_t  MEM34;  /* 0x88 USB Endpoint memory */
       uint16_t  RESERVED34;
  __IO uint16_t  MEM35;  /* 0x8C USB Endpoint memory */
       uint16_t  RESERVED35;
  __IO uint16_t  MEM36;  /* 0x90 USB Endpoint memory */
       uint16_t  RESERVED36;
  __IO uint16_t  MEM37;  /* 0x94 USB Endpoint memory */
       uint16_t  RESERVED37;
  __IO uint16_t  MEM38;  /* 0x98 USB Endpoint memory */
       uint16_t  RESERVED38;
  __IO uint16_t  MEM39;  /* 0x9C USB Endpoint memory */
       uint16_t  RESERVED39;
  __IO uint16_t  MEM40;  /* 0xA0 USB Endpoint memory */
       uint16_t  RESERVED40;
  __IO uint16_t  MEM41;  /* 0xA4 USB Endpoint memory */
       uint16_t  RESERVED41;
  __IO uint16_t  MEM42;  /* 0xA8 USB Endpoint memory */
       uint16_t  RESERVED42;
  __IO uint16_t  MEM43;  /* 0xAC USB Endpoint memory */
       uint16_t  RESERVED43;
  __IO uint16_t  MEM44;  /* 0xB0 USB Endpoint memory */
       uint16_t  RESERVED44;
  __IO uint16_t  MEM45;  /* 0xB4 USB Endpoint memory */
       uint16_t  RESERVED45;
  __IO uint16_t  MEM46;  /* 0xB8 USB Endpoint memory */
       uint16_t  RESERVED46;
  __IO uint16_t  MEM47;  /* 0xBC USB Endpoint memory */
       uint16_t  RESERVED47;
  __IO uint16_t  MEM48;  /* 0xC0 USB Endpoint memory */
       uint16_t  RESERVED48;
  __IO uint16_t  MEM49;  /* 0xC4 USB Endpoint memory */
       uint16_t  RESERVED49;
  __IO uint16_t  MEM50;  /* 0xC8 USB Endpoint memory */
       uint16_t  RESERVED50;
  __IO uint16_t  MEM51;  /* 0xCC USB Endpoint memory */
       uint16_t  RESERVED51;
  __IO uint16_t  MEM52;  /* 0xD0 USB Endpoint memory */
       uint16_t  RESERVED52;
  __IO uint16_t  MEM53;  /* 0xD4 USB Endpoint memory */
       uint16_t  RESERVED53;
  __IO uint16_t  MEM54;  /* 0xD8 USB Endpoint memory */
       uint16_t  RESERVED54;
  __IO uint16_t  MEM55;  /* 0xDC USB Endpoint memory */
       uint16_t  RESERVED55;
  __IO uint16_t  MEM56;  /* 0xE0 USB Endpoint memory */
       uint16_t  RESERVED56;
  __IO uint16_t  MEM57;  /* 0xE4 USB Endpoint memory */
       uint16_t  RESERVED57;
  __IO uint16_t  MEM58;  /* 0xE8 USB Endpoint memory */
       uint16_t  RESERVED58;
  __IO uint16_t  MEM59;  /* 0xEC USB Endpoint memory */
       uint16_t  RESERVED59;
  __IO uint16_t  MEM60;  /* 0xF0 USB Endpoint memory */
       uint16_t  RESERVED60;
  __IO uint16_t  MEM61;  /* 0xF4 USB Endpoint memory */
       uint16_t  RESERVED61;
  __IO uint16_t  MEM62;  /* 0xF8 USB Endpoint memory */
       uint16_t  RESERVED62;
  __IO uint16_t  MEM63;  /* 0xFC USB Endpoint memory */
       uint16_t  RESERVED63;
  __IO uint16_t  MEM64;  /* 0x100 USB Endpoint memory */
       uint16_t  RESERVED64;
  __IO uint16_t  MEM65;  /* 0x104 USB Endpoint memory */
       uint16_t  RESERVED65;
  __IO uint16_t  MEM66;  /* 0x108 USB Endpoint memory */
       uint16_t  RESERVED66;
  __IO uint16_t  MEM67;  /* 0x10C USB Endpoint memory */
       uint16_t  RESERVED67;
  __IO uint16_t  MEM68;  /* 0x110 USB Endpoint memory */
       uint16_t  RESERVED68;
  __IO uint16_t  MEM69;  /* 0x114 USB Endpoint memory */
       uint16_t  RESERVED69;
  __IO uint16_t  MEM70;  /* 0x118 USB Endpoint memory */
       uint16_t  RESERVED70;
  __IO uint16_t  MEM71;  /* 0x11C USB Endpoint memory */
       uint16_t  RESERVED71;
  __IO uint16_t  MEM72;  /* 0x120 USB Endpoint memory */
       uint16_t  RESERVED72;
  __IO uint16_t  MEM73;  /* 0x124 USB Endpoint memory */
       uint16_t  RESERVED73;
  __IO uint16_t  MEM74;  /* 0x128 USB Endpoint memory */
       uint16_t  RESERVED74;
  __IO uint16_t  MEM75;  /* 0x12C USB Endpoint memory */
       uint16_t  RESERVED75;
  __IO uint16_t  MEM76;  /* 0x130 USB Endpoint memory */
       uint16_t  RESERVED76;
  __IO uint16_t  MEM77;  /* 0x134 USB Endpoint memory */
       uint16_t  RESERVED77;
  __IO uint16_t  MEM78;  /* 0x138 USB Endpoint memory */
       uint16_t  RESERVED78;
  __IO uint16_t  MEM79;  /* 0x13C USB Endpoint memory */
       uint16_t  RESERVED79;
  __IO uint16_t  MEM80;  /* 0x140 USB Endpoint memory */
       uint16_t  RESERVED80;
  __IO uint16_t  MEM81;  /* 0x144 USB Endpoint memory */
       uint16_t  RESERVED81;
  __IO uint16_t  MEM82;  /* 0x148 USB Endpoint memory */
       uint16_t  RESERVED82;
  __IO uint16_t  MEM83;  /* 0x14C USB Endpoint memory */
       uint16_t  RESERVED83;
  __IO uint16_t  MEM84;  /* 0x150 USB Endpoint memory */
       uint16_t  RESERVED84;
  __IO uint16_t  MEM85;  /* 0x154 USB Endpoint memory */
       uint16_t  RESERVED85;
  __IO uint16_t  MEM86;  /* 0x158 USB Endpoint memory */
       uint16_t  RESERVED86;
  __IO uint16_t  MEM87;  /* 0x15C USB Endpoint memory */
       uint16_t  RESERVED87;
  __IO uint16_t  MEM88;  /* 0x160 USB Endpoint memory */
       uint16_t  RESERVED88;
  __IO uint16_t  MEM89;  /* 0x164 USB Endpoint memory */
       uint16_t  RESERVED89;
  __IO uint16_t  MEM90;  /* 0x168 USB Endpoint memory */
       uint16_t  RESERVED90;
  __IO uint16_t  MEM91;  /* 0x16C USB Endpoint memory */
       uint16_t  RESERVED91;
  __IO uint16_t  MEM92;  /* 0x170 USB Endpoint memory */
       uint16_t  RESERVED92;
  __IO uint16_t  MEM93;  /* 0x174 USB Endpoint memory */
       uint16_t  RESERVED93;
  __IO uint16_t  MEM94;  /* 0x178 USB Endpoint memory */
       uint16_t  RESERVED94;
  __IO uint16_t  MEM95;  /* 0x17C USB Endpoint memory */
       uint16_t  RESERVED95;
  __IO uint16_t  MEM96;  /* 0x180 USB Endpoint memory */
       uint16_t  RESERVED96;
  __IO uint16_t  MEM97;  /* 0x184 USB Endpoint memory */
       uint16_t  RESERVED97;
  __IO uint16_t  MEM98;  /* 0x188 USB Endpoint memory */
       uint16_t  RESERVED98;
  __IO uint16_t  MEM99;  /* 0x18C USB Endpoint memory */
       uint16_t  RESERVED99;
  __IO uint16_t  MEM100;  /* 0x190 USB Endpoint memory */
       uint16_t  RESERVED100;
  __IO uint16_t  MEM101;  /* 0x194 USB Endpoint memory */
       uint16_t  RESERVED101;
  __IO uint16_t  MEM102;  /* 0x198 USB Endpoint memory */
       uint16_t  RESERVED102;
  __IO uint16_t  MEM103;  /* 0x19C USB Endpoint memory */
       uint16_t  RESERVED103;
  __IO uint16_t  MEM104;  /* 0x1A0 USB Endpoint memory */
       uint16_t  RESERVED104;
  __IO uint16_t  MEM105;  /* 0x1A4 USB Endpoint memory */
       uint16_t  RESERVED105;
  __IO uint16_t  MEM106;  /* 0x1A8 USB Endpoint memory */
       uint16_t  RESERVED106;
  __IO uint16_t  MEM107;  /* 0x1AC USB Endpoint memory */
       uint16_t  RESERVED107;
  __IO uint16_t  MEM108;  /* 0x1B0 USB Endpoint memory */
       uint16_t  RESERVED108;
  __IO uint16_t  MEM109;  /* 0x1B4 USB Endpoint memory */
       uint16_t  RESERVED109;
  __IO uint16_t  MEM110;  /* 0x1B8 USB Endpoint memory */
       uint16_t  RESERVED110;
  __IO uint16_t  MEM111;  /* 0x1BC USB Endpoint memory */
       uint16_t  RESERVED111;
  __IO uint16_t  MEM112;  /* 0x1C0 USB Endpoint memory */
       uint16_t  RESERVED112;
  __IO uint16_t  MEM113;  /* 0x1C4 USB Endpoint memory */
       uint16_t  RESERVED113;
  __IO uint16_t  MEM114;  /* 0x1C8 USB Endpoint memory */
       uint16_t  RESERVED114;
  __IO uint16_t  MEM115;  /* 0x1CC USB Endpoint memory */
       uint16_t  RESERVED115;
  __IO uint16_t  MEM116;  /* 0x1D0 USB Endpoint memory */
       uint16_t  RESERVED116;
  __IO uint16_t  MEM117;  /* 0x1D4 USB Endpoint memory */
       uint16_t  RESERVED117;
  __IO uint16_t  MEM118;  /* 0x1D8 USB Endpoint memory */
       uint16_t  RESERVED118;
  __IO uint16_t  MEM119;  /* 0x1DC USB Endpoint memory */
       uint16_t  RESERVED119;
  __IO uint16_t  MEM120;  /* 0x1E0 USB Endpoint memory */
       uint16_t  RESERVED120;
  __IO uint16_t  MEM121;  /* 0x1E4 USB Endpoint memory */
       uint16_t  RESERVED121;
  __IO uint16_t  MEM122;  /* 0x1E8 USB Endpoint memory */
       uint16_t  RESERVED122;
  __IO uint16_t  MEM123;  /* 0x1EC USB Endpoint memory */
       uint16_t  RESERVED123;
  __IO uint16_t  MEM124;  /* 0x1F0 USB Endpoint memory */
       uint16_t  RESERVED124;
  __IO uint16_t  MEM125;  /* 0x1F4 USB Endpoint memory */
       uint16_t  RESERVED125;
  __IO uint16_t  MEM126;  /* 0x1F8 USB Endpoint memory */
       uint16_t  RESERVED126;
  __IO uint16_t  MEM127;  /* 0x1FC USB Endpoint memory */
       uint16_t  RESERVED127;
  __IO uint16_t  MEM128;  /* 0x200 USB Endpoint memory */
       uint16_t  RESERVED128;
  __IO uint16_t  MEM129;  /* 0x204 USB Endpoint memory */
       uint16_t  RESERVED129;
  __IO uint16_t  MEM130;  /* 0x208 USB Endpoint memory */
       uint16_t  RESERVED130;
  __IO uint16_t  MEM131;  /* 0x20C USB Endpoint memory */
       uint16_t  RESERVED131;
  __IO uint16_t  MEM132;  /* 0x210 USB Endpoint memory */
       uint16_t  RESERVED132;
  __IO uint16_t  MEM133;  /* 0x214 USB Endpoint memory */
       uint16_t  RESERVED133;
  __IO uint16_t  MEM134;  /* 0x218 USB Endpoint memory */
       uint16_t  RESERVED134;
  __IO uint16_t  MEM135;  /* 0x21C USB Endpoint memory */
       uint16_t  RESERVED135;
  __IO uint16_t  MEM136;  /* 0x220 USB Endpoint memory */
       uint16_t  RESERVED136;
  __IO uint16_t  MEM137;  /* 0x224 USB Endpoint memory */
       uint16_t  RESERVED137;
  __IO uint16_t  MEM138;  /* 0x228 USB Endpoint memory */
       uint16_t  RESERVED138;
  __IO uint16_t  MEM139;  /* 0x22C USB Endpoint memory */
       uint16_t  RESERVED139;
  __IO uint16_t  MEM140;  /* 0x230 USB Endpoint memory */
       uint16_t  RESERVED140;
  __IO uint16_t  MEM141;  /* 0x234 USB Endpoint memory */
       uint16_t  RESERVED141;
  __IO uint16_t  MEM142;  /* 0x238 USB Endpoint memory */
       uint16_t  RESERVED142;
  __IO uint16_t  MEM143;  /* 0x23C USB Endpoint memory */
       uint16_t  RESERVED143;
  __IO uint16_t  MEM144;  /* 0x240 USB Endpoint memory */
       uint16_t  RESERVED144;
  __IO uint16_t  MEM145;  /* 0x244 USB Endpoint memory */
       uint16_t  RESERVED145;
  __IO uint16_t  MEM146;  /* 0x248 USB Endpoint memory */
       uint16_t  RESERVED146;
  __IO uint16_t  MEM147;  /* 0x24C USB Endpoint memory */
       uint16_t  RESERVED147;
  __IO uint16_t  MEM148;  /* 0x250 USB Endpoint memory */
       uint16_t  RESERVED148;
  __IO uint16_t  MEM149;  /* 0x254 USB Endpoint memory */
       uint16_t  RESERVED149;
  __IO uint16_t  MEM150;  /* 0x258 USB Endpoint memory */
       uint16_t  RESERVED150;
  __IO uint16_t  MEM151;  /* 0x25C USB Endpoint memory */
       uint16_t  RESERVED151;
  __IO uint16_t  MEM152;  /* 0x260 USB Endpoint memory */
       uint16_t  RESERVED152;
  __IO uint16_t  MEM153;  /* 0x264 USB Endpoint memory */
       uint16_t  RESERVED153;
  __IO uint16_t  MEM154;  /* 0x268 USB Endpoint memory */
       uint16_t  RESERVED154;
  __IO uint16_t  MEM155;  /* 0x26C USB Endpoint memory */
       uint16_t  RESERVED155;
  __IO uint16_t  MEM156;  /* 0x270 USB Endpoint memory */
       uint16_t  RESERVED156;
  __IO uint16_t  MEM157;  /* 0x274 USB Endpoint memory */
       uint16_t  RESERVED157;
  __IO uint16_t  MEM158;  /* 0x278 USB Endpoint memory */
       uint16_t  RESERVED158;
  __IO uint16_t  MEM159;  /* 0x27C USB Endpoint memory */
       uint16_t  RESERVED159;
  __IO uint16_t  MEM160;  /* 0x280 USB Endpoint memory */
       uint16_t  RESERVED160;
  __IO uint16_t  MEM161;  /* 0x284 USB Endpoint memory */
       uint16_t  RESERVED161;
  __IO uint16_t  MEM162;  /* 0x288 USB Endpoint memory */
       uint16_t  RESERVED162;
  __IO uint16_t  MEM163;  /* 0x28C USB Endpoint memory */
       uint16_t  RESERVED163;
  __IO uint16_t  MEM164;  /* 0x290 USB Endpoint memory */
       uint16_t  RESERVED164;
  __IO uint16_t  MEM165;  /* 0x294 USB Endpoint memory */
       uint16_t  RESERVED165;
  __IO uint16_t  MEM166;  /* 0x298 USB Endpoint memory */
       uint16_t  RESERVED166;
  __IO uint16_t  MEM167;  /* 0x29C USB Endpoint memory */
       uint16_t  RESERVED167;
  __IO uint16_t  MEM168;  /* 0x2A0 USB Endpoint memory */
       uint16_t  RESERVED168;
  __IO uint16_t  MEM169;  /* 0x2A4 USB Endpoint memory */
       uint16_t  RESERVED169;
  __IO uint16_t  MEM170;  /* 0x2A8 USB Endpoint memory */
       uint16_t  RESERVED170;
  __IO uint16_t  MEM171;  /* 0x2AC USB Endpoint memory */
       uint16_t  RESERVED171;
  __IO uint16_t  MEM172;  /* 0x2B0 USB Endpoint memory */
       uint16_t  RESERVED172;
  __IO uint16_t  MEM173;  /* 0x2B4 USB Endpoint memory */
       uint16_t  RESERVED173;
  __IO uint16_t  MEM174;  /* 0x2B8 USB Endpoint memory */
       uint16_t  RESERVED174;
  __IO uint16_t  MEM175;  /* 0x2BC USB Endpoint memory */
       uint16_t  RESERVED175;
  __IO uint16_t  MEM176;  /* 0x2C0 USB Endpoint memory */
       uint16_t  RESERVED176;
  __IO uint16_t  MEM177;  /* 0x2C4 USB Endpoint memory */
       uint16_t  RESERVED177;
  __IO uint16_t  MEM178;  /* 0x2C8 USB Endpoint memory */
       uint16_t  RESERVED178;
  __IO uint16_t  MEM179;  /* 0x2CC USB Endpoint memory */
       uint16_t  RESERVED179;
  __IO uint16_t  MEM180;  /* 0x2D0 USB Endpoint memory */
       uint16_t  RESERVED180;
  __IO uint16_t  MEM181;  /* 0x2D4 USB Endpoint memory */
       uint16_t  RESERVED181;
  __IO uint16_t  MEM182;  /* 0x2D8 USB Endpoint memory */
       uint16_t  RESERVED182;
  __IO uint16_t  MEM183;  /* 0x2DC USB Endpoint memory */
       uint16_t  RESERVED183;
  __IO uint16_t  MEM184;  /* 0x2E0 USB Endpoint memory */
       uint16_t  RESERVED184;
  __IO uint16_t  MEM185;  /* 0x2E4 USB Endpoint memory */
       uint16_t  RESERVED185;
  __IO uint16_t  MEM186;  /* 0x2E8 USB Endpoint memory */
       uint16_t  RESERVED186;
  __IO uint16_t  MEM187;  /* 0x2EC USB Endpoint memory */
       uint16_t  RESERVED187;
  __IO uint16_t  MEM188;  /* 0x2F0 USB Endpoint memory */
       uint16_t  RESERVED188;
  __IO uint16_t  MEM189;  /* 0x2F4 USB Endpoint memory */
       uint16_t  RESERVED189;
  __IO uint16_t  MEM190;  /* 0x2F8 USB Endpoint memory */
       uint16_t  RESERVED190;
  __IO uint16_t  MEM191;  /* 0x2FC USB Endpoint memory */
       uint16_t  RESERVED191;
  __IO uint16_t  MEM192;  /* 0x300 USB Endpoint memory */
       uint16_t  RESERVED192;
  __IO uint16_t  MEM193;  /* 0x304 USB Endpoint memory */
       uint16_t  RESERVED193;
  __IO uint16_t  MEM194;  /* 0x308 USB Endpoint memory */
       uint16_t  RESERVED194;
  __IO uint16_t  MEM195;  /* 0x30C USB Endpoint memory */
       uint16_t  RESERVED195;
  __IO uint16_t  MEM196;  /* 0x310 USB Endpoint memory */
       uint16_t  RESERVED196;
  __IO uint16_t  MEM197;  /* 0x314 USB Endpoint memory */
       uint16_t  RESERVED197;
  __IO uint16_t  MEM198;  /* 0x318 USB Endpoint memory */
       uint16_t  RESERVED198;
  __IO uint16_t  MEM199;  /* 0x31C USB Endpoint memory */
       uint16_t  RESERVED199;
  __IO uint16_t  MEM200;  /* 0x320 USB Endpoint memory */
       uint16_t  RESERVED200;
  __IO uint16_t  MEM201;  /* 0x324 USB Endpoint memory */
       uint16_t  RESERVED201;
  __IO uint16_t  MEM202;  /* 0x328 USB Endpoint memory */
       uint16_t  RESERVED202;
  __IO uint16_t  MEM203;  /* 0x32C USB Endpoint memory */
       uint16_t  RESERVED203;
  __IO uint16_t  MEM204;  /* 0x330 USB Endpoint memory */
       uint16_t  RESERVED204;
  __IO uint16_t  MEM205;  /* 0x334 USB Endpoint memory */
       uint16_t  RESERVED205;
  __IO uint16_t  MEM206;  /* 0x338 USB Endpoint memory */
       uint16_t  RESERVED206;
  __IO uint16_t  MEM207;  /* 0x33C USB Endpoint memory */
       uint16_t  RESERVED207;
  __IO uint16_t  MEM208;  /* 0x340 USB Endpoint memory */
       uint16_t  RESERVED208;
  __IO uint16_t  MEM209;  /* 0x344 USB Endpoint memory */
       uint16_t  RESERVED209;
  __IO uint16_t  MEM210;  /* 0x348 USB Endpoint memory */
       uint16_t  RESERVED210;
  __IO uint16_t  MEM211;  /* 0x34C USB Endpoint memory */
       uint16_t  RESERVED211;
  __IO uint16_t  MEM212;  /* 0x350 USB Endpoint memory */
       uint16_t  RESERVED212;
  __IO uint16_t  MEM213;  /* 0x354 USB Endpoint memory */
       uint16_t  RESERVED213;
  __IO uint16_t  MEM214;  /* 0x358 USB Endpoint memory */
       uint16_t  RESERVED214;
  __IO uint16_t  MEM215;  /* 0x35C USB Endpoint memory */
       uint16_t  RESERVED215;
  __IO uint16_t  MEM216;  /* 0x360 USB Endpoint memory */
       uint16_t  RESERVED216;
  __IO uint16_t  MEM217;  /* 0x364 USB Endpoint memory */
       uint16_t  RESERVED217;
  __IO uint16_t  MEM218;  /* 0x368 USB Endpoint memory */
       uint16_t  RESERVED218;
  __IO uint16_t  MEM219;  /* 0x36C USB Endpoint memory */
       uint16_t  RESERVED219;
  __IO uint16_t  MEM220;  /* 0x370 USB Endpoint memory */
       uint16_t  RESERVED220;
  __IO uint16_t  MEM221;  /* 0x374 USB Endpoint memory */
       uint16_t  RESERVED221;
  __IO uint16_t  MEM222;  /* 0x378 USB Endpoint memory */
       uint16_t  RESERVED222;
  __IO uint16_t  MEM223;  /* 0x37C USB Endpoint memory */
       uint16_t  RESERVED223;
  __IO uint16_t  MEM224;  /* 0x380 USB Endpoint memory */
       uint16_t  RESERVED224;
  __IO uint16_t  MEM225;  /* 0x384 USB Endpoint memory */
       uint16_t  RESERVED225;
  __IO uint16_t  MEM226;  /* 0x388 USB Endpoint memory */
       uint16_t  RESERVED226;
  __IO uint16_t  MEM227;  /* 0x38C USB Endpoint memory */
       uint16_t  RESERVED227;
  __IO uint16_t  MEM228;  /* 0x390 USB Endpoint memory */
       uint16_t  RESERVED228;
  __IO uint16_t  MEM229;  /* 0x394 USB Endpoint memory */
       uint16_t  RESERVED229;
  __IO uint16_t  MEM230;  /* 0x398 USB Endpoint memory */
       uint16_t  RESERVED230;
  __IO uint16_t  MEM231;  /* 0x39C USB Endpoint memory */
       uint16_t  RESERVED231;
  __IO uint16_t  MEM232;  /* 0x3A0 USB Endpoint memory */
       uint16_t  RESERVED232;
  __IO uint16_t  MEM233;  /* 0x3A4 USB Endpoint memory */
       uint16_t  RESERVED233;
  __IO uint16_t  MEM234;  /* 0x3A8 USB Endpoint memory */
       uint16_t  RESERVED234;
  __IO uint16_t  MEM235;  /* 0x3AC USB Endpoint memory */
       uint16_t  RESERVED235;
  __IO uint16_t  MEM236;  /* 0x3B0 USB Endpoint memory */
       uint16_t  RESERVED236;
  __IO uint16_t  MEM237;  /* 0x3B4 USB Endpoint memory */
       uint16_t  RESERVED237;
  __IO uint16_t  MEM238;  /* 0x3B8 USB Endpoint memory */
       uint16_t  RESERVED238;
  __IO uint16_t  MEM239;  /* 0x3BC USB Endpoint memory */
       uint16_t  RESERVED239;
  __IO uint16_t  MEM240;  /* 0x3C0 USB Endpoint memory */
       uint16_t  RESERVED240;
  __IO uint16_t  MEM241;  /* 0x3C4 USB Endpoint memory */
       uint16_t  RESERVED241;
  __IO uint16_t  MEM242;  /* 0x3C8 USB Endpoint memory */
       uint16_t  RESERVED242;
  __IO uint16_t  MEM243;  /* 0x3CC USB Endpoint memory */
       uint16_t  RESERVED243;
  __IO uint16_t  MEM244;  /* 0x3D0 USB Endpoint memory */
       uint16_t  RESERVED244;
  __IO uint16_t  MEM245;  /* 0x3D4 USB Endpoint memory */
       uint16_t  RESERVED245;
  __IO uint16_t  MEM246;  /* 0x3D8 USB Endpoint memory */
       uint16_t  RESERVED246;
  __IO uint16_t  MEM247;  /* 0x3DC USB Endpoint memory */
       uint16_t  RESERVED247;
  __IO uint16_t  MEM248;  /* 0x3E0 USB Endpoint memory */
       uint16_t  RESERVED248;
  __IO uint16_t  MEM249;  /* 0x3E4 USB Endpoint memory */
       uint16_t  RESERVED249;
  __IO uint16_t  MEM250;  /* 0x3E8 USB Endpoint memory */
       uint16_t  RESERVED250;
  __IO uint16_t  MEM251;  /* 0x3EC USB Endpoint memory */
       uint16_t  RESERVED251;
  __IO uint16_t  MEM252;  /* 0x3F0 USB Endpoint memory */
       uint16_t  RESERVED252;
  __IO uint16_t  MEM253;  /* 0x3F4 USB Endpoint memory */
       uint16_t  RESERVED253;
  __IO uint16_t  MEM254;  /* 0x3F8 USB Endpoint memory */
       uint16_t  RESERVED254;
  __IO uint16_t  MEM255;  /* 0x3FC USB Endpoint memory */
} USBRAM_TypeDef;

/**
 * @brief   Controller area network.
 */
typedef struct {
  __IO uint32_t  CTLR;  /* 0x00 CAN Master control register. */
  __IO uint32_t  STATR;  /* 0x04 CAN master status register. */
  __IO uint32_t  TSTATR;  /* 0x08 CAN transmit status register. */
  __IO uint32_t  RFIFO[2];  /* 0x0C CAN receive FIFO register. */
  __IO uint32_t  INTENR;  /* 0x14 CAN interrupt enable register. */
  __IO uint32_t  ERRSR;  /* 0x18 CAN error status register. */
  __IO uint32_t  BTIMR;  /* 0x1C CAN bit timing register. */
  __IO uint32_t  TTCTLR;  /* 0x20 CAN time trigger control register. */
  __IO uint16_t  TTCNT;  /* 0x24 CAN Time Trigger Count Value Register. */
       uint16_t  RESERVED0;
       uint32_t  RESERVED1[86];
  __IO uint32_t  TXMIR0;  /* 0x180 CAN TX mailbox identifier register. */
  __IO uint32_t  TXMDTR0;  /* 0x184 CAN mailbox data length control and time stamp register. */
  __IO uint32_t  TXMDLR0;  /* 0x188 CAN mailbox data low register. */
  __IO uint32_t  TXMDHR0;  /* 0x18C CAN mailbox data high register. */
  __IO uint32_t  TXMIR1;  /* 0x190 CAN TX mailbox identifier register. */
  __IO uint32_t  TXMDTR1;  /* 0x194 CAN mailbox data length control and time stamp register. */
  __IO uint32_t  TXMDLR1;  /* 0x198 CAN mailbox data low register. */
  __IO uint32_t  TXMDHR1;  /* 0x19C CAN mailbox data high register. */
  __IO uint32_t  TXMIR2;  /* 0x1A0 CAN TX mailbox identifier register. */
  __IO uint32_t  TXMDTR2;  /* 0x1A4 CAN mailbox data length control and time stamp register. */
  __IO uint32_t  TXMDLR2;  /* 0x1A8 CAN mailbox data low register. */
  __IO uint32_t  TXMDHR2;  /* 0x1AC CAN mailbox data high register. */
  __I  uint32_t  RXMIR0;  /* 0x1B0 CAN receive FIFO mailbox identifier register. */
  __I  uint32_t  RXMDTR0;  /* 0x1B4 CAN receive FIFO mailbox data length control and time stamp register. */
  __I  uint32_t  RXMDLR0;  /* 0x1B8 CAN receive FIFO mailbox data low register. */
  __I  uint32_t  RXMDHR0;  /* 0x1BC CAN receive FIFO mailbox data high register. */
  __I  uint32_t  RXMIR1;  /* 0x1C0 CAN receive FIFO mailbox identifier register. */
  __I  uint32_t  RXMDTR1;  /* 0x1C4 CAN receive FIFO mailbox data length control and time stamp register. */
  __I  uint32_t  RXMDLR1;  /* 0x1C8 CAN receive FIFO mailbox data low register. */
  __I  uint32_t  RXMDHR1;  /* 0x1CC CAN receive FIFO mailbox data high register. */
       uint32_t  RESERVED2[12];
  __IO uint32_t  FCTLR;  /* 0x200 CAN filter master register. */
  __IO uint32_t  FMCFGR;  /* 0x204 CAN filter mode register. */
       uint32_t  RESERVED3;
  __IO uint32_t  FSCFGR;  /* 0x20C CAN filter scale register. */
       uint32_t  RESERVED4;
  __IO uint32_t  FAFIFOR;  /* 0x214 CAN filter FIFO assignment register. */
       uint32_t  RESERVED5;
  __IO uint32_t  FWR;  /* 0x21C CAN filter activation register. */
       uint32_t  RESERVED6[8];
  __IO uint32_t  FR[56];  /* 0x240 Filter bank 0 register 1. */
} CAN_TypeDef;

/**
 * @brief   Backup registers.
 */
typedef struct {
       uint32_t  RESERVED0;
  __IO uint32_t  DATAR[10];  /* 0x04 Backup data register 1. Index 0 is DATAR1. */
  __IO uint32_t  OCTLR;  /* 0x2C RTC clock calibration register. */
  __IO uint32_t  TPCTLR;  /* 0x30 Tamper control register. */
  __IO uint32_t  TPCSR;  /* 0x34 Tamper control/status register. */
} BKP_TypeDef;

/**
 * @brief   Power control.
 */
typedef struct {
  __IO uint32_t  CTLR;  /* 0x00 Power control register (PWR_CTLR). */
  __IO uint32_t  CSR;  /* 0x04 Power control/status register (PWR_CSR). */
} PWR_TypeDef;

/**
 * @brief   Alternate function I/O.
 */
typedef struct {
  __IO uint32_t  ECR;  /* 0x00 Event Control Register (AFIO_ECR). */
  __IO uint32_t  PCFR1;  /* 0x04 AF remap and debug I/O configuration register (AFIO_PCFR1). */
  __IO uint32_t  EXTICR[4];  /* 0x08 External interrupt configuration registers (AFIO_EXTICRs). */
       uint32_t  RESERVED0;
  __IO uint32_t  PCFR2;  /* 0x1C AF remap and debug I/O configuration register (AFIO_PCFR2). */
} AFIO_TypeDef;

/**
 * @brief   EXTI.
 */
typedef struct {
  __IO uint32_t  INTENR;  /* 0x00 Interrupt mask register (EXTI_INTENR). */
  __IO uint32_t  EVENR;  /* 0x04 Event mask register (EXTI_EVENR). */
  __IO uint32_t  RTENR;  /* 0x08 Rising Trigger selection register (EXTI_RTENR). */
  __IO uint32_t  FTENR;  /* 0x0C Falling Trigger selection register (EXTI_FTENR). */
  __IO uint32_t  SWIEVR;  /* 0x10 Software interrupt event register (EXTI_SWIEVR). */
  __IO uint32_t  INTFR;  /* 0x14 Interrupt flag register (EXTI_INTFR). */
} EXTI_TypeDef;

/**
 * @brief   General purpose I/O. 16 lines per port.
 */
typedef struct {
  __IO uint32_t  CFGLR;  /* 0x00 Port configuration register low (GPIOn_CFGLR). */
  __IO uint32_t  CFGHR;  /* 0x04 Port configuration register high (GPIOn_CFGHR). */
  __I  uint32_t  INDR;  /* 0x08 Port input data register (GPIOn_INDR). */
  __IO uint32_t  OUTDR;  /* 0x0C Port output data register (GPIOn_OUTDR). */
  __O  uint32_t  BSHR;  /* 0x10 Port bit set/reset register (GPIOn_BSHR). */
  __O  uint32_t  BCR;  /* 0x14 Port bit reset register (GPIOn_BCR). */
  __IO uint32_t  LCKR;  /* 0x18 Port configuration lock register. */
} GPIO_TypeDef;

/**
 * @brief   Analog to digital converter.
 */
typedef struct {
  __IO uint32_t  STATR;  /* 0x00 status register. */
  __IO uint32_t  CTLR1;  /* 0x04 control register 1. */
  __IO uint32_t  CTLR2;  /* 0x08 control register 2. */
  __IO uint32_t  SAMPTR1;  /* 0x0C sample time register 1. */
  __IO uint32_t  SAMPTR2;  /* 0x10 sample time register 2. */
  __IO uint32_t  IOFR[4];  /* 0x14 injected channel data offset register x. */
  __IO uint32_t  WDHTR;  /* 0x24 watchdog higher threshold register. */
  __IO uint32_t  WDLTR;  /* 0x28 watchdog lower threshold register. */
  __IO uint32_t  RSQR1;  /* 0x2C regular sequence register 1. */
  __IO uint32_t  RSQR2;  /* 0x30 regular sequence register 2. */
  __IO uint32_t  RSQR3;  /* 0x34 regular sequence register 3. */
  __IO uint32_t  ISQR;  /* 0x38 injected sequence register. */
  __I  uint32_t  IDATAR[4];  /* 0x3C injected data register x. */
  /* TKEY_CHGOFFSET overlaps the previous register (offset 0x3C). */
  __IO uint32_t  RDATAR;  /* 0x4C regular data register. */
  /* TKEY_ACT_DCG overlaps the previous register (offset 0x4C). */
  __IO uint32_t  CTLR3;  /* 0x50 ADC control register 3. */
} ADC_TypeDef;

/**
 * @brief   Advanced timer.
 */
typedef struct {
  __IO uint32_t  CTLR1;  /* 0x00 control register 1. */
  __IO uint32_t  CTLR2;  /* 0x04 control register 2. */
  __IO uint32_t  SMCFGR;  /* 0x08 slave mode control register. */
  __IO uint32_t  DMAINTENR;  /* 0x0C DMA/Interrupt enable register. */
  __IO uint32_t  INTFR;  /* 0x10 status register. */
  __IO uint32_t  SWEVGR;  /* 0x14 event generation register. */
  union {
    __IO uint32_t  CHCTLR_Input[2];  /* 0x18 capture/compare mode register 1 (input mode). */
    __IO uint32_t  CHCTLR_Output[2];  /* 0x18 capture/compare mode register (output mode). */
  };
  __IO uint32_t  CCER;  /* 0x20 capture/compare enable register. */
  __IO uint16_t  CNT;  /* 0x24 counter. */
       uint16_t  RESERVED0;
  __IO uint16_t  PSC;  /* 0x28 prescaler. */
       uint16_t  RESERVED1;
  __IO uint16_t  ATRLR;  /* 0x2C auto-reload register. */
       uint16_t  RESERVED2;
  __IO uint32_t  RPTCR;  /* 0x30 repetition counter register. */
  __IO uint16_t  CHCVR0;  /* 0x34 capture/compare register 1. */
       uint16_t  RESERVED3;
  __IO uint16_t  CHCVR1;  /* 0x38 capture/compare register 1. */
       uint16_t  RESERVED4;
  __IO uint16_t  CHCVR2;  /* 0x3C capture/compare register 1. */
       uint16_t  RESERVED5;
  __IO uint16_t  CHCVR3;  /* 0x40 capture/compare register 1. */
       uint16_t  RESERVED6;
  __IO uint32_t  BDTR;  /* 0x44 break and dead-time register. */
  __IO uint32_t  DMACFGR;  /* 0x48 DMA control register. */
  __IO uint32_t  DMAADR;  /* 0x4C DMA address for full transfer. */
  __IO uint16_t  SPEC;  /* 0x50 SPEC. */
} ADTM_TypeDef;

/**
 * @brief   DMA channel registers.
 */
typedef struct {
  __IO uint32_t  CFGR;  /* 0x00 DMA channel configuration register. */
  __IO uint32_t  CNTR;  /* 0x04 DMA channel number of data register. */
  __IO uint32_t  PADDR;  /* 0x08 DMA channel peripheral address register. */
  __IO uint32_t  MADDR;  /* 0x0C DMA channel memory address register. */
  __I  uint32_t  RESERVED;  /* 0x10 Reserved. */
} DMA_CH_TypeDef;

/**
 * @brief   DMA controller (8 channels).
 */
typedef struct {
  __I  uint32_t  INTFR;  /* 0x00 DMA interrupt status register (DMA_INTFR). */
  __O  uint32_t  INTFCR;  /* 0x04 DMA interrupt flag clear register (DMA_INTFCR). */
       DMA_CH_TypeDef CH[8];
} DMA_TypeDef;

/**
 * @brief   Reset and clock control.
 */
typedef struct {
  __IO uint32_t  CTLR;  /* 0x00 Clock control register. */
  __IO uint32_t  CFGR0;  /* 0x04 Clock configuration register (RCC_CFGR0). */
  __IO uint32_t  INTR;  /* 0x08 Clock interrupt register (RCC_INTR). */
  __IO uint32_t  APB2PRSTR;  /* 0x0C APB2 peripheral reset register (RCC_APB2PRSTR). */
  __IO uint32_t  APB1PRSTR;  /* 0x10 APB1 peripheral reset register (RCC_APB1PRSTR). */
  __IO uint32_t  AHBPCENR;  /* 0x14 AHB Peripheral Clock enable register (RCC_AHBPCENR). */
  __IO uint32_t  APB2PCENR;  /* 0x18 APB2 peripheral clock enable register (RCC_APB2PCENR). */
  __IO uint32_t  APB1PCENR;  /* 0x1C APB1 peripheral clock enable register (RCC_APB1PCENR). */
  __IO uint32_t  BDCTLR;  /* 0x20 Backup domain control register (RCC_BDCTLR). */
  __IO uint32_t  RSTSCKR;  /* 0x24 Control/status register (RCC_RSTSCKR). */
  __IO uint32_t  AHBRSTR;  /* 0x28 AHB reset register (RCC_APHBRSTR). */
  __IO uint32_t  CFGR2;  /* 0x2C Clock configuration register2 (RCC_CFGR2). */
} RCC_TypeDef;

/**
 * @brief   FLASH.
 */
typedef struct {
       uint32_t  RESERVED0;
  __O  uint32_t  KEYR;  /* 0x04 Flash key register. */
  __O  uint32_t  OBKEYR;  /* 0x08 Flash option key register. */
  __IO uint32_t  STATR;  /* 0x0C Status register. */
  __IO uint32_t  CTLR;  /* 0x10 Control register. */
  __O  uint32_t  ADDR;  /* 0x14 Flash address register. */
       uint32_t  RESERVED1;
  __I  uint32_t  OBR;  /* 0x1C Option byte register. */
  __I  uint32_t  WPR;  /* 0x20 Write protection register. */
  __O  uint32_t  MODEKEYR;  /* 0x24 Mode select register. */
} FLASH_TypeDef;

/**
 * @brief   CRC calculation unit.
 */
typedef struct {
  __IO uint32_t  DATAR;  /* 0x00 Data register. */
  __IO uint8_t   IDATAR;  /* 0x04 Independent Data register. */
       uint8_t   RESERVED0;
       uint16_t  RESERVED1;
  __O  uint32_t  CTLR;  /* 0x08 Control register. */
} CRC_TypeDef;

/**
 * @brief   Extend configuration.
 */
typedef struct {
  __IO uint32_t  CTR;  /* 0x00 EXTEND register. */
} EXTEND_TypeDef;

/**
 * @brief   OPA configuration register block. 4 independent operational amplifiers (OPA1..OPA4) on CH32F20x/CH32V20x/CH32V30x/CH32V31x.
 */
typedef struct {
  __IO uint32_t  CTLR;  /* 0x00 OPA control register. */
  __IO uint32_t  CTR2;  /* 0x04 OPA control register 2 (Configuration Extended Control Register 2 / EXTEN_CTR2). Per-OPA high-speed mode enable. */
} OPA_TypeDef;

/**
 * @brief   Universal serial bus FS register
 */
typedef struct {
  __IO uint8_t   CTRL;  /* 0x00 USB base control. */
       uint8_t   RESERVED0;
  __IO uint8_t   INT_EN;  /* 0x02 USB interrupt enable. */
  __IO uint8_t   DEV_AD;  /* 0x03 USB device address. */
       uint8_t   RESERVED1;
  __I  uint8_t   MIS_ST;  /* 0x05 USB miscellaneous status. */
  __IO uint8_t   INT_FG;  /* 0x06 USB interrupt flag. */
  __I  uint8_t   INT_ST;  /* 0x07 USB interrupt status. */
  __I  uint16_t  RX_LEN;  /* 0x08 USB receiving length. */
} USB_USB_TypeDef;

/*===========================================================================*/
/* Peripherals.                                                              */
/*===========================================================================*/

#define TIM2_BASE                               0x40000000U
#define TIM3_BASE                               0x40000400U
#define TIM4_BASE                               0x40000800U
#define RTC_BASE                                0x40002800U
#define WWDG_BASE                               0x40002C00U
#define IWDG_BASE                               0x40003000U
#define SPI2_BASE                               0x40003800U
#define USART2_BASE                             0x40004400U
#define USART3_BASE                             0x40004800U
#define USART4_BASE                             0x40004C00U
#define I2C1_BASE                               0x40005400U
#define I2C2_BASE                               0x40005800U
#define USBD_BASE                               0x40005C00U
#define USBRAM_BASE                             0x40006000U
#define CAN1_BASE                               0x40006400U
#define BKP_BASE                                0x40006C00U
#define PWR_BASE                                0x40007000U
#define AFIO_BASE                               0x40010000U
#define EXTI_BASE                               0x40010400U
#define GPIOA_BASE                              0x40010800U
#define GPIOB_BASE                              0x40010C00U
#define GPIOC_BASE                              0x40011000U
#define GPIOD_BASE                              0x40011400U
#define ADC1_BASE                               0x40012400U
#define ADC2_BASE                               0x40012800U
#define TIM1_BASE                               0x40012C00U
#define SPI1_BASE                               0x40013000U
#define USART1_BASE                             0x40013800U
#define DMA1_BASE                               0x40020000U
#define RCC_BASE                                0x40021000U
#define FLASH_BASE                              0x40022000U
#define CRC_BASE                                0x40023000U
#define EXTEND_BASE                             0x40023800U
#define OPA_BASE                                0x40023804U
#define USBFS_BASE                              0x50000000U

#define TIM2                                    ((GPTM_TypeDef *)TIM2_BASE)
#define TIM3                                    ((GPTM_TypeDef *)TIM3_BASE)
#define TIM4                                    ((GPTM_TypeDef *)TIM4_BASE)
#define RTC                                     ((RTC_TypeDef *)RTC_BASE)
#define WWDG                                    ((WWDG_TypeDef *)WWDG_BASE)
#define IWDG                                    ((IWDG_TypeDef *)IWDG_BASE)
#define SPI2                                    ((SPI_TypeDef *)SPI2_BASE)
#define USART2                                  ((USART_TypeDef *)USART2_BASE)
#define USART3                                  ((USART_TypeDef *)USART3_BASE)
#define USART4                                  ((USART_TypeDef *)USART4_BASE)
#define I2C1                                    ((I2C_TypeDef *)I2C1_BASE)
#define I2C2                                    ((I2C_TypeDef *)I2C2_BASE)
#define USBD                                    ((USBD_USB_TypeDef *)USBD_BASE)
#define USBRAM                                  ((USBRAM_TypeDef *)USBRAM_BASE)
#define CAN1                                    ((CAN_TypeDef *)CAN1_BASE)
#define BKP                                     ((BKP_TypeDef *)BKP_BASE)
#define PWR                                     ((PWR_TypeDef *)PWR_BASE)
#define AFIO                                    ((AFIO_TypeDef *)AFIO_BASE)
#define EXTI                                    ((EXTI_TypeDef *)EXTI_BASE)
#define GPIOA                                   ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB                                   ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC                                   ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD                                   ((GPIO_TypeDef *)GPIOD_BASE)
#define ADC1                                    ((ADC_TypeDef *)ADC1_BASE)
#define ADC2                                    ((ADC_TypeDef *)ADC2_BASE)
#define TIM1                                    ((ADTM_TypeDef *)TIM1_BASE)
#define SPI1                                    ((SPI_TypeDef *)SPI1_BASE)
#define USART1                                  ((USART_TypeDef *)USART1_BASE)
#define DMA1                                    ((DMA_TypeDef *)DMA1_BASE)
#define RCC                                     ((RCC_TypeDef *)RCC_BASE)
#define FLASH                                   ((FLASH_TypeDef *)FLASH_BASE)
#define CRC                                     ((CRC_TypeDef *)CRC_BASE)
#define EXTEND                                  ((EXTEND_TypeDef *)EXTEND_BASE)
#define OPA                                     ((OPA_TypeDef *)OPA_BASE)
#define USBFS                                   ((USB_USB_TypeDef *)USBFS_BASE)

/*===========================================================================*/
/* Electronic signature.                                                     */
/*===========================================================================*/

#define ESIG_FLACAP_BASE                        0x1FFFF7E0U
#define ESIG_UNIID_BASE                         0x1FFFF7E8U
#define FLASHSIZE_BASE                          ESIG_FLACAP_BASE
#define UID_BASE                                ESIG_UNIID_BASE

/*===========================================================================*/
/* Register fields.                                                          */
/*===========================================================================*/

/*===========================================================================*/
/* ADC (v3) fields.                                                          */
/*===========================================================================*/

/* ADC_STATR */
#define ADC_STATR_AWD_Pos                       0U
#define ADC_STATR_AWD_Msk                       (0x1U << ADC_STATR_AWD_Pos)
#define ADC_STATR_AWD                           ADC_STATR_AWD_Msk
#define ADC_STATR_EOC_Pos                       1U
#define ADC_STATR_EOC_Msk                       (0x1U << ADC_STATR_EOC_Pos)
#define ADC_STATR_EOC                           ADC_STATR_EOC_Msk
#define ADC_STATR_JEOC_Pos                      2U
#define ADC_STATR_JEOC_Msk                      (0x1U << ADC_STATR_JEOC_Pos)
#define ADC_STATR_JEOC                          ADC_STATR_JEOC_Msk
#define ADC_STATR_JSTRT_Pos                     3U
#define ADC_STATR_JSTRT_Msk                     (0x1U << ADC_STATR_JSTRT_Pos)
#define ADC_STATR_JSTRT                         ADC_STATR_JSTRT_Msk
#define ADC_STATR_STRT_Pos                      4U
#define ADC_STATR_STRT_Msk                      (0x1U << ADC_STATR_STRT_Pos)
#define ADC_STATR_STRT                          ADC_STATR_STRT_Msk

/* ADC_CTLR1 */
#define ADC_CTLR1_AWDCH_Pos                     0U
#define ADC_CTLR1_AWDCH_Msk                     (0xFU << ADC_CTLR1_AWDCH_Pos)
#define ADC_CTLR1_AWDCH                         ADC_CTLR1_AWDCH_Msk
#define ADC_CTLR1_EOCIE_Pos                     5U
#define ADC_CTLR1_EOCIE_Msk                     (0x1U << ADC_CTLR1_EOCIE_Pos)
#define ADC_CTLR1_EOCIE                         ADC_CTLR1_EOCIE_Msk
#define ADC_CTLR1_AWDIE_Pos                     6U
#define ADC_CTLR1_AWDIE_Msk                     (0x1U << ADC_CTLR1_AWDIE_Pos)
#define ADC_CTLR1_AWDIE                         ADC_CTLR1_AWDIE_Msk
#define ADC_CTLR1_JEOCIE_Pos                    7U
#define ADC_CTLR1_JEOCIE_Msk                    (0x1U << ADC_CTLR1_JEOCIE_Pos)
#define ADC_CTLR1_JEOCIE                        ADC_CTLR1_JEOCIE_Msk
#define ADC_CTLR1_SCAN_Pos                      8U
#define ADC_CTLR1_SCAN_Msk                      (0x1U << ADC_CTLR1_SCAN_Pos)
#define ADC_CTLR1_SCAN                          ADC_CTLR1_SCAN_Msk
#define ADC_CTLR1_AWDSGL_Pos                    9U
#define ADC_CTLR1_AWDSGL_Msk                    (0x1U << ADC_CTLR1_AWDSGL_Pos)
#define ADC_CTLR1_AWDSGL                        ADC_CTLR1_AWDSGL_Msk
#define ADC_CTLR1_JAUTO_Pos                     10U
#define ADC_CTLR1_JAUTO_Msk                     (0x1U << ADC_CTLR1_JAUTO_Pos)
#define ADC_CTLR1_JAUTO                         ADC_CTLR1_JAUTO_Msk
#define ADC_CTLR1_DISCEN_Pos                    11U
#define ADC_CTLR1_DISCEN_Msk                    (0x1U << ADC_CTLR1_DISCEN_Pos)
#define ADC_CTLR1_DISCEN                        ADC_CTLR1_DISCEN_Msk
#define ADC_CTLR1_JDISCEN_Pos                   12U
#define ADC_CTLR1_JDISCEN_Msk                   (0x1U << ADC_CTLR1_JDISCEN_Pos)
#define ADC_CTLR1_JDISCEN                       ADC_CTLR1_JDISCEN_Msk
#define ADC_CTLR1_DISCNUM_Pos                   13U
#define ADC_CTLR1_DISCNUM_Msk                   (0x7U << ADC_CTLR1_DISCNUM_Pos)
#define ADC_CTLR1_DISCNUM                       ADC_CTLR1_DISCNUM_Msk
#define ADC_CTLR1_DUALMOD_Pos                   16U
#define ADC_CTLR1_DUALMOD_Msk                   (0xFU << ADC_CTLR1_DUALMOD_Pos)
#define ADC_CTLR1_DUALMOD                       ADC_CTLR1_DUALMOD_Msk
#define ADC_CTLR1_JAWDEN_Pos                    22U
#define ADC_CTLR1_JAWDEN_Msk                    (0x1U << ADC_CTLR1_JAWDEN_Pos)
#define ADC_CTLR1_JAWDEN                        ADC_CTLR1_JAWDEN_Msk
#define ADC_CTLR1_AWDEN_Pos                     23U
#define ADC_CTLR1_AWDEN_Msk                     (0x1U << ADC_CTLR1_AWDEN_Pos)
#define ADC_CTLR1_AWDEN                         ADC_CTLR1_AWDEN_Msk
#define ADC_CTLR1_TKENABLE_Pos                  24U
#define ADC_CTLR1_TKENABLE_Msk                  (0x1U << ADC_CTLR1_TKENABLE_Pos)
#define ADC_CTLR1_TKENABLE                      ADC_CTLR1_TKENABLE_Msk
#define ADC_CTLR1_TKITUNE_Pos                   25U
#define ADC_CTLR1_TKITUNE_Msk                   (0x1U << ADC_CTLR1_TKITUNE_Pos)
#define ADC_CTLR1_TKITUNE                       ADC_CTLR1_TKITUNE_Msk
#define ADC_CTLR1_TKITUNE_Full                  (0U << ADC_CTLR1_TKITUNE_Pos)
#define ADC_CTLR1_TKITUNE_Half                  (1U << ADC_CTLR1_TKITUNE_Pos)
#define ADC_CTLR1_BUFEN_Pos                     26U
#define ADC_CTLR1_BUFEN_Msk                     (0x1U << ADC_CTLR1_BUFEN_Pos)
#define ADC_CTLR1_BUFEN                         ADC_CTLR1_BUFEN_Msk
#define ADC_CTLR1_PGA_Pos                       27U
#define ADC_CTLR1_PGA_Msk                       (0x3U << ADC_CTLR1_PGA_Pos)
#define ADC_CTLR1_PGA                           ADC_CTLR1_PGA_Msk
#define ADC_CTLR1_PGA_X1                        (0U << ADC_CTLR1_PGA_Pos)
#define ADC_CTLR1_PGA_X4                        (1U << ADC_CTLR1_PGA_Pos)
#define ADC_CTLR1_PGA_X16                       (2U << ADC_CTLR1_PGA_Pos)
#define ADC_CTLR1_PGA_X64                       (3U << ADC_CTLR1_PGA_Pos)

/* ADC_CTLR2 */
#define ADC_CTLR2_ADON_Pos                      0U
#define ADC_CTLR2_ADON_Msk                      (0x1U << ADC_CTLR2_ADON_Pos)
#define ADC_CTLR2_ADON                          ADC_CTLR2_ADON_Msk
#define ADC_CTLR2_CONT_Pos                      1U
#define ADC_CTLR2_CONT_Msk                      (0x1U << ADC_CTLR2_CONT_Pos)
#define ADC_CTLR2_CONT                          ADC_CTLR2_CONT_Msk
#define ADC_CTLR2_CAL_Pos                       2U
#define ADC_CTLR2_CAL_Msk                       (0x1U << ADC_CTLR2_CAL_Pos)
#define ADC_CTLR2_CAL                           ADC_CTLR2_CAL_Msk
#define ADC_CTLR2_RSTCAL_Pos                    3U
#define ADC_CTLR2_RSTCAL_Msk                    (0x1U << ADC_CTLR2_RSTCAL_Pos)
#define ADC_CTLR2_RSTCAL                        ADC_CTLR2_RSTCAL_Msk
#define ADC_CTLR2_DMA_Pos                       8U
#define ADC_CTLR2_DMA_Msk                       (0x1U << ADC_CTLR2_DMA_Pos)
#define ADC_CTLR2_DMA                           ADC_CTLR2_DMA_Msk
#define ADC_CTLR2_ALIGN_Pos                     11U
#define ADC_CTLR2_ALIGN_Msk                     (0x1U << ADC_CTLR2_ALIGN_Pos)
#define ADC_CTLR2_ALIGN                         ADC_CTLR2_ALIGN_Msk
#define ADC_CTLR2_JEXTSEL_Pos                   12U
#define ADC_CTLR2_JEXTSEL_Msk                   (0x7U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL                       ADC_CTLR2_JEXTSEL_Msk
#define ADC_CTLR2_JEXTSEL_TIM1_TRGO             (0U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM1_CC4              (1U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM2_TRGO             (2U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM2_CC1              (3U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM3_CC4              (4U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM4_TRGO             (5U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_TIM8_CC4_EXTI15       (6U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTSEL_JSWSTART              (7U << ADC_CTLR2_JEXTSEL_Pos)
#define ADC_CTLR2_JEXTTRIG_Pos                  15U
#define ADC_CTLR2_JEXTTRIG_Msk                  (0x1U << ADC_CTLR2_JEXTTRIG_Pos)
#define ADC_CTLR2_JEXTTRIG                      ADC_CTLR2_JEXTTRIG_Msk
#define ADC_CTLR2_EXTSEL_Pos                    17U
#define ADC_CTLR2_EXTSEL_Msk                    (0x7U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL                        ADC_CTLR2_EXTSEL_Msk
#define ADC_CTLR2_EXTSEL_TIM1_CC1               (0U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM1_CC2               (1U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM1_CC3               (2U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM2_CC2               (3U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM3_TRGO              (4U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM4_CC4               (5U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_TIM8_CC1_EXTI11        (6U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTSEL_SWSTART                (7U << ADC_CTLR2_EXTSEL_Pos)
#define ADC_CTLR2_EXTTRIG_Pos                   20U
#define ADC_CTLR2_EXTTRIG_Msk                   (0x1U << ADC_CTLR2_EXTTRIG_Pos)
#define ADC_CTLR2_EXTTRIG                       ADC_CTLR2_EXTTRIG_Msk
#define ADC_CTLR2_JSWSTART_Pos                  21U
#define ADC_CTLR2_JSWSTART_Msk                  (0x1U << ADC_CTLR2_JSWSTART_Pos)
#define ADC_CTLR2_JSWSTART                      ADC_CTLR2_JSWSTART_Msk
#define ADC_CTLR2_SWSTART_Pos                   22U
#define ADC_CTLR2_SWSTART_Msk                   (0x1U << ADC_CTLR2_SWSTART_Pos)
#define ADC_CTLR2_SWSTART                       ADC_CTLR2_SWSTART_Msk
#define ADC_CTLR2_TSVREFE_Pos                   23U
#define ADC_CTLR2_TSVREFE_Msk                   (0x1U << ADC_CTLR2_TSVREFE_Pos)
#define ADC_CTLR2_TSVREFE                       ADC_CTLR2_TSVREFE_Msk

/* ADC_SAMPTR1 */
#define ADC_SAMPTR1_SMP_Pos(n)                  (0U + ((n) * 3U))
#define ADC_SAMPTR1_SMP_Msk(n)                  (0x7U << ADC_SAMPTR1_SMP_Pos(n))

/* ADC_SAMPTR2 */
#define ADC_SAMPTR2_SMP_Pos(n)                  (0U + ((n) * 3U))
#define ADC_SAMPTR2_SMP_Msk(n)                  (0x7U << ADC_SAMPTR2_SMP_Pos(n))

/* ADC_IOFR */
#define ADC_IOFR_JOFFSET_Pos(n)                 (0U + ((n) * 0U))
#define ADC_IOFR_JOFFSET_Msk(n)                 (0xFFFU << ADC_IOFR_JOFFSET_Pos(n))

/* ADC_WDHTR */
#define ADC_WDHTR_HT_Pos                        0U
#define ADC_WDHTR_HT_Msk                        (0xFFFU << ADC_WDHTR_HT_Pos)
#define ADC_WDHTR_HT                            ADC_WDHTR_HT_Msk

/* ADC_WDLTR */
#define ADC_WDLTR_LT_Pos                        0U
#define ADC_WDLTR_LT_Msk                        (0xFFFU << ADC_WDLTR_LT_Pos)
#define ADC_WDLTR_LT                            ADC_WDLTR_LT_Msk

/* ADC_RSQR1 */
#define ADC_RSQR1_SQ_Pos(n)                     (0U + ((n) * 5U))
#define ADC_RSQR1_SQ_Msk(n)                     (0x1FU << ADC_RSQR1_SQ_Pos(n))
#define ADC_RSQR1_L_Pos                         20U
#define ADC_RSQR1_L_Msk                         (0xFU << ADC_RSQR1_L_Pos)
#define ADC_RSQR1_L                             ADC_RSQR1_L_Msk

/* ADC_RSQR2 */
#define ADC_RSQR2_SQ_Pos(n)                     (0U + ((n) * 5U))
#define ADC_RSQR2_SQ_Msk(n)                     (0x1FU << ADC_RSQR2_SQ_Pos(n))

/* ADC_RSQR3 */
#define ADC_RSQR3_SQ_Pos(n)                     (0U + ((n) * 5U))
#define ADC_RSQR3_SQ_Msk(n)                     (0x1FU << ADC_RSQR3_SQ_Pos(n))

/* ADC_ISQR */
#define ADC_ISQR_JSQ_Pos(n)                     (0U + ((n) * 5U))
#define ADC_ISQR_JSQ_Msk(n)                     (0x1FU << ADC_ISQR_JSQ_Pos(n))
#define ADC_ISQR_JL_Pos                         20U
#define ADC_ISQR_JL_Msk                         (0x3U << ADC_ISQR_JL_Pos)
#define ADC_ISQR_JL                             ADC_ISQR_JL_Msk

/* ADC_IDATAR */
#define ADC_IDATAR_JDATA_Pos                    0U
#define ADC_IDATAR_JDATA_Msk                    (0xFFFFU << ADC_IDATAR_JDATA_Pos)
#define ADC_IDATAR_JDATA                        ADC_IDATAR_JDATA_Msk

/* ADC_RDATAR */
#define ADC_RDATAR_DATA_Pos                     0U
#define ADC_RDATAR_DATA_Msk                     (0xFFFFU << ADC_RDATAR_DATA_Pos)
#define ADC_RDATAR_DATA                         ADC_RDATAR_DATA_Msk
#define ADC_RDATAR_ADC2DATA_Pos                 16U
#define ADC_RDATAR_ADC2DATA_Msk                 (0xFFFFU << ADC_RDATAR_ADC2DATA_Pos)
#define ADC_RDATAR_ADC2DATA                     ADC_RDATAR_ADC2DATA_Msk

/* ADC_CTLR3 */
#define ADC_CTLR3_CLK_DIV_Pos                   0U
#define ADC_CTLR3_CLK_DIV_Msk                   (0xFU << ADC_CTLR3_CLK_DIV_Pos)
#define ADC_CTLR3_CLK_DIV                       ADC_CTLR3_CLK_DIV_Msk

/*===========================================================================*/
/* AFIO (v3) fields.                                                         */
/*===========================================================================*/

/* AFIO_ECR */
#define AFIO_ECR_PIN_Pos                        0U
#define AFIO_ECR_PIN_Msk                        (0xFU << AFIO_ECR_PIN_Pos)
#define AFIO_ECR_PIN                            AFIO_ECR_PIN_Msk
#define AFIO_ECR_PORT_Pos                       4U
#define AFIO_ECR_PORT_Msk                       (0x7U << AFIO_ECR_PORT_Pos)
#define AFIO_ECR_PORT                           AFIO_ECR_PORT_Msk
#define AFIO_ECR_EVOE_Pos                       7U
#define AFIO_ECR_EVOE_Msk                       (0x1U << AFIO_ECR_EVOE_Pos)
#define AFIO_ECR_EVOE                           AFIO_ECR_EVOE_Msk

/* AFIO_PCFR1 */
#define AFIO_PCFR1_SPI1_RM_Pos                  0U
#define AFIO_PCFR1_SPI1_RM_Msk                  (0x1U << AFIO_PCFR1_SPI1_RM_Pos)
#define AFIO_PCFR1_SPI1_RM                      AFIO_PCFR1_SPI1_RM_Msk
#define AFIO_PCFR1_I2C1_RM_Pos                  1U
#define AFIO_PCFR1_I2C1_RM_Msk                  (0x1U << AFIO_PCFR1_I2C1_RM_Pos)
#define AFIO_PCFR1_I2C1_RM                      AFIO_PCFR1_I2C1_RM_Msk
#define AFIO_PCFR1_USART1_RM_Pos                2U
#define AFIO_PCFR1_USART1_RM_Msk                (0x1U << AFIO_PCFR1_USART1_RM_Pos)
#define AFIO_PCFR1_USART1_RM                    AFIO_PCFR1_USART1_RM_Msk
#define AFIO_PCFR1_USART2_RM_Pos                3U
#define AFIO_PCFR1_USART2_RM_Msk                (0x1U << AFIO_PCFR1_USART2_RM_Pos)
#define AFIO_PCFR1_USART2_RM                    AFIO_PCFR1_USART2_RM_Msk
#define AFIO_PCFR1_USART3_RM_Pos                4U
#define AFIO_PCFR1_USART3_RM_Msk                (0x3U << AFIO_PCFR1_USART3_RM_Pos)
#define AFIO_PCFR1_USART3_RM                    AFIO_PCFR1_USART3_RM_Msk
#define AFIO_PCFR1_TIM1_RM_Pos                  6U
#define AFIO_PCFR1_TIM1_RM_Msk                  (0x3U << AFIO_PCFR1_TIM1_RM_Pos)
#define AFIO_PCFR1_TIM1_RM                      AFIO_PCFR1_TIM1_RM_Msk
#define AFIO_PCFR1_TIM2_RM_Pos                  8U
#define AFIO_PCFR1_TIM2_RM_Msk                  (0x3U << AFIO_PCFR1_TIM2_RM_Pos)
#define AFIO_PCFR1_TIM2_RM                      AFIO_PCFR1_TIM2_RM_Msk
#define AFIO_PCFR1_TIM3_RM_Pos                  10U
#define AFIO_PCFR1_TIM3_RM_Msk                  (0x3U << AFIO_PCFR1_TIM3_RM_Pos)
#define AFIO_PCFR1_TIM3_RM                      AFIO_PCFR1_TIM3_RM_Msk
#define AFIO_PCFR1_TIM4_RM_Pos                  12U
#define AFIO_PCFR1_TIM4_RM_Msk                  (0x1U << AFIO_PCFR1_TIM4_RM_Pos)
#define AFIO_PCFR1_TIM4_RM                      AFIO_PCFR1_TIM4_RM_Msk
#define AFIO_PCFR1_CAN1_RM_Pos                  13U
#define AFIO_PCFR1_CAN1_RM_Msk                  (0x3U << AFIO_PCFR1_CAN1_RM_Pos)
#define AFIO_PCFR1_CAN1_RM                      AFIO_PCFR1_CAN1_RM_Msk
#define AFIO_PCFR1_PD01_RM_Pos                  15U
#define AFIO_PCFR1_PD01_RM_Msk                  (0x1U << AFIO_PCFR1_PD01_RM_Pos)
#define AFIO_PCFR1_PD01_RM                      AFIO_PCFR1_PD01_RM_Msk
#define AFIO_PCFR1_TIM5CH4_RM_Pos               16U
#define AFIO_PCFR1_TIM5CH4_RM_Msk               (0x1U << AFIO_PCFR1_TIM5CH4_RM_Pos)
#define AFIO_PCFR1_TIM5CH4_RM                   AFIO_PCFR1_TIM5CH4_RM_Msk
#define AFIO_PCFR1_ADC1_ETRGINJ_RM_Pos          17U
#define AFIO_PCFR1_ADC1_ETRGINJ_RM_Msk          (0x1U << AFIO_PCFR1_ADC1_ETRGINJ_RM_Pos)
#define AFIO_PCFR1_ADC1_ETRGINJ_RM              AFIO_PCFR1_ADC1_ETRGINJ_RM_Msk
#define AFIO_PCFR1_ADC1_ETRGREG_RM_Pos          18U
#define AFIO_PCFR1_ADC1_ETRGREG_RM_Msk          (0x1U << AFIO_PCFR1_ADC1_ETRGREG_RM_Pos)
#define AFIO_PCFR1_ADC1_ETRGREG_RM              AFIO_PCFR1_ADC1_ETRGREG_RM_Msk
#define AFIO_PCFR1_ADC2_ETRGINJ_RM_Pos          19U
#define AFIO_PCFR1_ADC2_ETRGINJ_RM_Msk          (0x1U << AFIO_PCFR1_ADC2_ETRGINJ_RM_Pos)
#define AFIO_PCFR1_ADC2_ETRGINJ_RM              AFIO_PCFR1_ADC2_ETRGINJ_RM_Msk
#define AFIO_PCFR1_ADC2_ETRGREG_RM_Pos          20U
#define AFIO_PCFR1_ADC2_ETRGREG_RM_Msk          (0x1U << AFIO_PCFR1_ADC2_ETRGREG_RM_Pos)
#define AFIO_PCFR1_ADC2_ETRGREG_RM              AFIO_PCFR1_ADC2_ETRGREG_RM_Msk
#define AFIO_PCFR1_ETH_RM_Pos                   21U
#define AFIO_PCFR1_ETH_RM_Msk                   (0x1U << AFIO_PCFR1_ETH_RM_Pos)
#define AFIO_PCFR1_ETH_RM                       AFIO_PCFR1_ETH_RM_Msk
#define AFIO_PCFR1_CAN2_RM_Pos                  22U
#define AFIO_PCFR1_CAN2_RM_Msk                  (0x1U << AFIO_PCFR1_CAN2_RM_Pos)
#define AFIO_PCFR1_CAN2_RM                      AFIO_PCFR1_CAN2_RM_Msk
#define AFIO_PCFR1_MII_RMII_SEL_Pos             23U
#define AFIO_PCFR1_MII_RMII_SEL_Msk             (0x1U << AFIO_PCFR1_MII_RMII_SEL_Pos)
#define AFIO_PCFR1_MII_RMII_SEL                 AFIO_PCFR1_MII_RMII_SEL_Msk
#define AFIO_PCFR1_SW_CFG_Pos                   24U
#define AFIO_PCFR1_SW_CFG_Msk                   (0x7U << AFIO_PCFR1_SW_CFG_Pos)
#define AFIO_PCFR1_SW_CFG                       AFIO_PCFR1_SW_CFG_Msk
#define AFIO_PCFR1_SPI3_RM_Pos                  28U
#define AFIO_PCFR1_SPI3_RM_Msk                  (0x1U << AFIO_PCFR1_SPI3_RM_Pos)
#define AFIO_PCFR1_SPI3_RM                      AFIO_PCFR1_SPI3_RM_Msk
#define AFIO_PCFR1_TIM2ITRA_RM_Pos              29U
#define AFIO_PCFR1_TIM2ITRA_RM_Msk              (0x1U << AFIO_PCFR1_TIM2ITRA_RM_Pos)
#define AFIO_PCFR1_TIM2ITRA_RM                  AFIO_PCFR1_TIM2ITRA_RM_Msk
#define AFIO_PCFR1_PTP_PPSP_RM_Pos              30U
#define AFIO_PCFR1_PTP_PPSP_RM_Msk              (0x1U << AFIO_PCFR1_PTP_PPSP_RM_Pos)
#define AFIO_PCFR1_PTP_PPSP_RM                  AFIO_PCFR1_PTP_PPSP_RM_Msk

/* AFIO_EXTICR */
#define AFIO_EXTICR_EXTI_Pos(n)                 (0U + ((n) * 4U))
#define AFIO_EXTICR_EXTI_Msk(n)                 (0xFU << AFIO_EXTICR_EXTI_Pos(n))

/* AFIO_PCFR2 */
#define AFIO_PCFR2_TIM8_RM_Pos                  2U
#define AFIO_PCFR2_TIM8_RM_Msk                  (0x1U << AFIO_PCFR2_TIM8_RM_Pos)
#define AFIO_PCFR2_TIM8_RM                      AFIO_PCFR2_TIM8_RM_Msk
#define AFIO_PCFR2_TIM9_RM_Pos                  3U
#define AFIO_PCFR2_TIM9_RM_Msk                  (0x3U << AFIO_PCFR2_TIM9_RM_Pos)
#define AFIO_PCFR2_TIM9_RM                      AFIO_PCFR2_TIM9_RM_Msk
#define AFIO_PCFR2_TIM10_RM_Pos                 5U
#define AFIO_PCFR2_TIM10_RM_Msk                 (0x3U << AFIO_PCFR2_TIM10_RM_Pos)
#define AFIO_PCFR2_TIM10_RM                     AFIO_PCFR2_TIM10_RM_Msk
#define AFIO_PCFR2_FSMC_NADV_Pos                10U
#define AFIO_PCFR2_FSMC_NADV_Msk                (0x1U << AFIO_PCFR2_FSMC_NADV_Pos)
#define AFIO_PCFR2_FSMC_NADV                    AFIO_PCFR2_FSMC_NADV_Msk
#define AFIO_PCFR2_USART4_RM_Pos                16U
#define AFIO_PCFR2_USART4_RM_Msk                (0x3U << AFIO_PCFR2_USART4_RM_Pos)
#define AFIO_PCFR2_USART4_RM                    AFIO_PCFR2_USART4_RM_Msk
#define AFIO_PCFR2_USART5_RM_Pos                18U
#define AFIO_PCFR2_USART5_RM_Msk                (0x3U << AFIO_PCFR2_USART5_RM_Pos)
#define AFIO_PCFR2_USART5_RM                    AFIO_PCFR2_USART5_RM_Msk
#define AFIO_PCFR2_USART6_RM_Pos                20U
#define AFIO_PCFR2_USART6_RM_Msk                (0x3U << AFIO_PCFR2_USART6_RM_Pos)
#define AFIO_PCFR2_USART6_RM                    AFIO_PCFR2_USART6_RM_Msk
#define AFIO_PCFR2_USART7_RM_Pos                22U
#define AFIO_PCFR2_USART7_RM_Msk                (0x3U << AFIO_PCFR2_USART7_RM_Pos)
#define AFIO_PCFR2_USART7_RM                    AFIO_PCFR2_USART7_RM_Msk
#define AFIO_PCFR2_USART8_RM_Pos                24U
#define AFIO_PCFR2_USART8_RM_Msk                (0x3U << AFIO_PCFR2_USART8_RM_Pos)
#define AFIO_PCFR2_USART8_RM                    AFIO_PCFR2_USART8_RM_Msk
#define AFIO_PCFR2_USART1_RM2_Pos               26U
#define AFIO_PCFR2_USART1_RM2_Msk               (0x1U << AFIO_PCFR2_USART1_RM2_Pos)
#define AFIO_PCFR2_USART1_RM2                   AFIO_PCFR2_USART1_RM2_Msk

/*===========================================================================*/
/* BKP (v3_d6) fields.                                                       */
/*===========================================================================*/

/* BKP_DATAR */
#define BKP_DATAR_D_Pos                         0U
#define BKP_DATAR_D_Msk                         (0xFFFFU << BKP_DATAR_D_Pos)
#define BKP_DATAR_D                             BKP_DATAR_D_Msk

/* BKP_OCTLR */
#define BKP_OCTLR_CAL_Pos                       0U
#define BKP_OCTLR_CAL_Msk                       (0x7FU << BKP_OCTLR_CAL_Pos)
#define BKP_OCTLR_CAL                           BKP_OCTLR_CAL_Msk
#define BKP_OCTLR_CCO_Pos                       7U
#define BKP_OCTLR_CCO_Msk                       (0x1U << BKP_OCTLR_CCO_Pos)
#define BKP_OCTLR_CCO                           BKP_OCTLR_CCO_Msk
#define BKP_OCTLR_ASOE_Pos                      8U
#define BKP_OCTLR_ASOE_Msk                      (0x1U << BKP_OCTLR_ASOE_Pos)
#define BKP_OCTLR_ASOE                          BKP_OCTLR_ASOE_Msk
#define BKP_OCTLR_ASOS_Pos                      9U
#define BKP_OCTLR_ASOS_Msk                      (0x1U << BKP_OCTLR_ASOS_Pos)
#define BKP_OCTLR_ASOS                          BKP_OCTLR_ASOS_Msk

/* BKP_TPCTLR */
#define BKP_TPCTLR_TPE_Pos                      0U
#define BKP_TPCTLR_TPE_Msk                      (0x1U << BKP_TPCTLR_TPE_Pos)
#define BKP_TPCTLR_TPE                          BKP_TPCTLR_TPE_Msk
#define BKP_TPCTLR_TPAL_Pos                     1U
#define BKP_TPCTLR_TPAL_Msk                     (0x1U << BKP_TPCTLR_TPAL_Pos)
#define BKP_TPCTLR_TPAL                         BKP_TPCTLR_TPAL_Msk

/* BKP_TPCSR */
#define BKP_TPCSR_CTE_Pos                       0U
#define BKP_TPCSR_CTE_Msk                       (0x1U << BKP_TPCSR_CTE_Pos)
#define BKP_TPCSR_CTE                           BKP_TPCSR_CTE_Msk
#define BKP_TPCSR_CTI_Pos                       1U
#define BKP_TPCSR_CTI_Msk                       (0x1U << BKP_TPCSR_CTI_Pos)
#define BKP_TPCSR_CTI                           BKP_TPCSR_CTI_Msk
#define BKP_TPCSR_TPIE_Pos                      2U
#define BKP_TPCSR_TPIE_Msk                      (0x1U << BKP_TPCSR_TPIE_Pos)
#define BKP_TPCSR_TPIE                          BKP_TPCSR_TPIE_Msk
#define BKP_TPCSR_TEF_Pos                       8U
#define BKP_TPCSR_TEF_Msk                       (0x1U << BKP_TPCSR_TEF_Pos)
#define BKP_TPCSR_TEF                           BKP_TPCSR_TEF_Msk
#define BKP_TPCSR_TIF_Pos                       9U
#define BKP_TPCSR_TIF_Msk                       (0x1U << BKP_TPCSR_TIF_Pos)
#define BKP_TPCSR_TIF                           BKP_TPCSR_TIF_Msk

/*===========================================================================*/
/* CAN (v3) fields.                                                          */
/*===========================================================================*/

/* CAN_CTLR */
#define CAN_CTLR_INRQ_Pos                       0U
#define CAN_CTLR_INRQ_Msk                       (0x1U << CAN_CTLR_INRQ_Pos)
#define CAN_CTLR_INRQ                           CAN_CTLR_INRQ_Msk
#define CAN_CTLR_SLEEP_Pos                      1U
#define CAN_CTLR_SLEEP_Msk                      (0x1U << CAN_CTLR_SLEEP_Pos)
#define CAN_CTLR_SLEEP                          CAN_CTLR_SLEEP_Msk
#define CAN_CTLR_TXFP_Pos                       2U
#define CAN_CTLR_TXFP_Msk                       (0x1U << CAN_CTLR_TXFP_Pos)
#define CAN_CTLR_TXFP                           CAN_CTLR_TXFP_Msk
#define CAN_CTLR_RFLM_Pos                       3U
#define CAN_CTLR_RFLM_Msk                       (0x1U << CAN_CTLR_RFLM_Pos)
#define CAN_CTLR_RFLM                           CAN_CTLR_RFLM_Msk
#define CAN_CTLR_NART_Pos                       4U
#define CAN_CTLR_NART_Msk                       (0x1U << CAN_CTLR_NART_Pos)
#define CAN_CTLR_NART                           CAN_CTLR_NART_Msk
#define CAN_CTLR_AWUM_Pos                       5U
#define CAN_CTLR_AWUM_Msk                       (0x1U << CAN_CTLR_AWUM_Pos)
#define CAN_CTLR_AWUM                           CAN_CTLR_AWUM_Msk
#define CAN_CTLR_ABOM_Pos                       6U
#define CAN_CTLR_ABOM_Msk                       (0x1U << CAN_CTLR_ABOM_Pos)
#define CAN_CTLR_ABOM                           CAN_CTLR_ABOM_Msk
#define CAN_CTLR_TTCM_Pos                       7U
#define CAN_CTLR_TTCM_Msk                       (0x1U << CAN_CTLR_TTCM_Pos)
#define CAN_CTLR_TTCM                           CAN_CTLR_TTCM_Msk
#define CAN_CTLR_RESET_Pos                      15U
#define CAN_CTLR_RESET_Msk                      (0x1U << CAN_CTLR_RESET_Pos)
#define CAN_CTLR_RESET                          CAN_CTLR_RESET_Msk
#define CAN_CTLR_DBF_Pos                        16U
#define CAN_CTLR_DBF_Msk                        (0x1U << CAN_CTLR_DBF_Pos)
#define CAN_CTLR_DBF                            CAN_CTLR_DBF_Msk

/* CAN_STATR */
#define CAN_STATR_INAK_Pos                      0U
#define CAN_STATR_INAK_Msk                      (0x1U << CAN_STATR_INAK_Pos)
#define CAN_STATR_INAK                          CAN_STATR_INAK_Msk
#define CAN_STATR_SLAK_Pos                      1U
#define CAN_STATR_SLAK_Msk                      (0x1U << CAN_STATR_SLAK_Pos)
#define CAN_STATR_SLAK                          CAN_STATR_SLAK_Msk
#define CAN_STATR_ERRI_Pos                      2U
#define CAN_STATR_ERRI_Msk                      (0x1U << CAN_STATR_ERRI_Pos)
#define CAN_STATR_ERRI                          CAN_STATR_ERRI_Msk
#define CAN_STATR_WKUI_Pos                      3U
#define CAN_STATR_WKUI_Msk                      (0x1U << CAN_STATR_WKUI_Pos)
#define CAN_STATR_WKUI                          CAN_STATR_WKUI_Msk
#define CAN_STATR_SLAKI_Pos                     4U
#define CAN_STATR_SLAKI_Msk                     (0x1U << CAN_STATR_SLAKI_Pos)
#define CAN_STATR_SLAKI                         CAN_STATR_SLAKI_Msk
#define CAN_STATR_TXM_Pos                       8U
#define CAN_STATR_TXM_Msk                       (0x1U << CAN_STATR_TXM_Pos)
#define CAN_STATR_TXM                           CAN_STATR_TXM_Msk
#define CAN_STATR_RXM_Pos                       9U
#define CAN_STATR_RXM_Msk                       (0x1U << CAN_STATR_RXM_Pos)
#define CAN_STATR_RXM                           CAN_STATR_RXM_Msk
#define CAN_STATR_SAMP_Pos                      10U
#define CAN_STATR_SAMP_Msk                      (0x1U << CAN_STATR_SAMP_Pos)
#define CAN_STATR_SAMP                          CAN_STATR_SAMP_Msk
#define CAN_STATR_RX_Pos                        11U
#define CAN_STATR_RX_Msk                        (0x1U << CAN_STATR_RX_Pos)
#define CAN_STATR_RX                            CAN_STATR_RX_Msk

/* CAN_TSTATR */
#define CAN_TSTATR_RQCP_Pos(n)                  (0U + ((n) * 8U))
#define CAN_TSTATR_RQCP_Msk(n)                  (0x1U << CAN_TSTATR_RQCP_Pos(n))
#define CAN_TSTATR_TXOK_Pos(n)                  (1U + ((n) * 8U))
#define CAN_TSTATR_TXOK_Msk(n)                  (0x1U << CAN_TSTATR_TXOK_Pos(n))
#define CAN_TSTATR_ALST_Pos(n)                  (2U + ((n) * 8U))
#define CAN_TSTATR_ALST_Msk(n)                  (0x1U << CAN_TSTATR_ALST_Pos(n))
#define CAN_TSTATR_TERR_Pos(n)                  (3U + ((n) * 8U))
#define CAN_TSTATR_TERR_Msk(n)                  (0x1U << CAN_TSTATR_TERR_Pos(n))
#define CAN_TSTATR_ABRQ_Pos(n)                  (7U + ((n) * 8U))
#define CAN_TSTATR_ABRQ_Msk(n)                  (0x1U << CAN_TSTATR_ABRQ_Pos(n))
#define CAN_TSTATR_CODE_Pos                     24U
#define CAN_TSTATR_CODE_Msk                     (0x3U << CAN_TSTATR_CODE_Pos)
#define CAN_TSTATR_CODE                         CAN_TSTATR_CODE_Msk
#define CAN_TSTATR_TME_Pos(n)                   (26U + ((n) * 1U))
#define CAN_TSTATR_TME_Msk(n)                   (0x1U << CAN_TSTATR_TME_Pos(n))
#define CAN_TSTATR_LOW_Pos(n)                   (29U + ((n) * 1U))
#define CAN_TSTATR_LOW_Msk(n)                   (0x1U << CAN_TSTATR_LOW_Pos(n))

/* CAN_RFIFO */
#define CAN_RFIFO_FMP_Pos                       0U
#define CAN_RFIFO_FMP_Msk                       (0x3U << CAN_RFIFO_FMP_Pos)
#define CAN_RFIFO_FMP                           CAN_RFIFO_FMP_Msk
#define CAN_RFIFO_FULL_Pos                      3U
#define CAN_RFIFO_FULL_Msk                      (0x1U << CAN_RFIFO_FULL_Pos)
#define CAN_RFIFO_FULL                          CAN_RFIFO_FULL_Msk
#define CAN_RFIFO_FOVR_Pos                      4U
#define CAN_RFIFO_FOVR_Msk                      (0x1U << CAN_RFIFO_FOVR_Pos)
#define CAN_RFIFO_FOVR                          CAN_RFIFO_FOVR_Msk
#define CAN_RFIFO_RFOM_Pos                      5U
#define CAN_RFIFO_RFOM_Msk                      (0x1U << CAN_RFIFO_RFOM_Pos)
#define CAN_RFIFO_RFOM                          CAN_RFIFO_RFOM_Msk

/* CAN_INTENR */
#define CAN_INTENR_TMEIE_Pos                    0U
#define CAN_INTENR_TMEIE_Msk                    (0x1U << CAN_INTENR_TMEIE_Pos)
#define CAN_INTENR_TMEIE                        CAN_INTENR_TMEIE_Msk
#define CAN_INTENR_FMPIE0_Pos                   1U
#define CAN_INTENR_FMPIE0_Msk                   (0x1U << CAN_INTENR_FMPIE0_Pos)
#define CAN_INTENR_FMPIE0                       CAN_INTENR_FMPIE0_Msk
#define CAN_INTENR_FFIE0_Pos                    2U
#define CAN_INTENR_FFIE0_Msk                    (0x1U << CAN_INTENR_FFIE0_Pos)
#define CAN_INTENR_FFIE0                        CAN_INTENR_FFIE0_Msk
#define CAN_INTENR_FOVIE0_Pos                   3U
#define CAN_INTENR_FOVIE0_Msk                   (0x1U << CAN_INTENR_FOVIE0_Pos)
#define CAN_INTENR_FOVIE0                       CAN_INTENR_FOVIE0_Msk
#define CAN_INTENR_FMPIE1_Pos                   4U
#define CAN_INTENR_FMPIE1_Msk                   (0x1U << CAN_INTENR_FMPIE1_Pos)
#define CAN_INTENR_FMPIE1                       CAN_INTENR_FMPIE1_Msk
#define CAN_INTENR_FFIE1_Pos                    5U
#define CAN_INTENR_FFIE1_Msk                    (0x1U << CAN_INTENR_FFIE1_Pos)
#define CAN_INTENR_FFIE1                        CAN_INTENR_FFIE1_Msk
#define CAN_INTENR_FOVIE1_Pos                   6U
#define CAN_INTENR_FOVIE1_Msk                   (0x1U << CAN_INTENR_FOVIE1_Pos)
#define CAN_INTENR_FOVIE1                       CAN_INTENR_FOVIE1_Msk
#define CAN_INTENR_EWGIE_Pos                    8U
#define CAN_INTENR_EWGIE_Msk                    (0x1U << CAN_INTENR_EWGIE_Pos)
#define CAN_INTENR_EWGIE                        CAN_INTENR_EWGIE_Msk
#define CAN_INTENR_EPVIE_Pos                    9U
#define CAN_INTENR_EPVIE_Msk                    (0x1U << CAN_INTENR_EPVIE_Pos)
#define CAN_INTENR_EPVIE                        CAN_INTENR_EPVIE_Msk
#define CAN_INTENR_BOFIE_Pos                    10U
#define CAN_INTENR_BOFIE_Msk                    (0x1U << CAN_INTENR_BOFIE_Pos)
#define CAN_INTENR_BOFIE                        CAN_INTENR_BOFIE_Msk
#define CAN_INTENR_LECIE_Pos                    11U
#define CAN_INTENR_LECIE_Msk                    (0x1U << CAN_INTENR_LECIE_Pos)
#define CAN_INTENR_LECIE                        CAN_INTENR_LECIE_Msk
#define CAN_INTENR_ERRIE_Pos                    15U
#define CAN_INTENR_ERRIE_Msk                    (0x1U << CAN_INTENR_ERRIE_Pos)
#define CAN_INTENR_ERRIE                        CAN_INTENR_ERRIE_Msk
#define CAN_INTENR_WKUIE_Pos                    16U
#define CAN_INTENR_WKUIE_Msk                    (0x1U << CAN_INTENR_WKUIE_Pos)
#define CAN_INTENR_WKUIE                        CAN_INTENR_WKUIE_Msk
#define CAN_INTENR_SLKIE_Pos                    17U
#define CAN_INTENR_SLKIE_Msk                    (0x1U << CAN_INTENR_SLKIE_Pos)
#define CAN_INTENR_SLKIE                        CAN_INTENR_SLKIE_Msk

/* CAN_ERRSR */
#define CAN_ERRSR_EWGF_Pos                      0U
#define CAN_ERRSR_EWGF_Msk                      (0x1U << CAN_ERRSR_EWGF_Pos)
#define CAN_ERRSR_EWGF                          CAN_ERRSR_EWGF_Msk
#define CAN_ERRSR_EPVF_Pos                      1U
#define CAN_ERRSR_EPVF_Msk                      (0x1U << CAN_ERRSR_EPVF_Pos)
#define CAN_ERRSR_EPVF                          CAN_ERRSR_EPVF_Msk
#define CAN_ERRSR_BOFF_Pos                      2U
#define CAN_ERRSR_BOFF_Msk                      (0x1U << CAN_ERRSR_BOFF_Pos)
#define CAN_ERRSR_BOFF                          CAN_ERRSR_BOFF_Msk
#define CAN_ERRSR_LEC_Pos                       4U
#define CAN_ERRSR_LEC_Msk                       (0x7U << CAN_ERRSR_LEC_Pos)
#define CAN_ERRSR_LEC                           CAN_ERRSR_LEC_Msk
#define CAN_ERRSR_TEC_Pos                       16U
#define CAN_ERRSR_TEC_Msk                       (0xFFU << CAN_ERRSR_TEC_Pos)
#define CAN_ERRSR_TEC                           CAN_ERRSR_TEC_Msk
#define CAN_ERRSR_REC_Pos                       24U
#define CAN_ERRSR_REC_Msk                       (0xFFU << CAN_ERRSR_REC_Pos)
#define CAN_ERRSR_REC                           CAN_ERRSR_REC_Msk

/* CAN_BTIMR */
#define CAN_BTIMR_BRP_Pos                       0U
#define CAN_BTIMR_BRP_Msk                       (0x3FFU << CAN_BTIMR_BRP_Pos)
#define CAN_BTIMR_BRP                           CAN_BTIMR_BRP_Msk
#define CAN_BTIMR_TS1_Pos                       16U
#define CAN_BTIMR_TS1_Msk                       (0xFU << CAN_BTIMR_TS1_Pos)
#define CAN_BTIMR_TS1                           CAN_BTIMR_TS1_Msk
#define CAN_BTIMR_TS2_Pos                       20U
#define CAN_BTIMR_TS2_Msk                       (0x7U << CAN_BTIMR_TS2_Pos)
#define CAN_BTIMR_TS2                           CAN_BTIMR_TS2_Msk
#define CAN_BTIMR_SJW_Pos                       24U
#define CAN_BTIMR_SJW_Msk                       (0x3U << CAN_BTIMR_SJW_Pos)
#define CAN_BTIMR_SJW                           CAN_BTIMR_SJW_Msk
#define CAN_BTIMR_LBKM_Pos                      30U
#define CAN_BTIMR_LBKM_Msk                      (0x1U << CAN_BTIMR_LBKM_Pos)
#define CAN_BTIMR_LBKM                          CAN_BTIMR_LBKM_Msk
#define CAN_BTIMR_SILM_Pos                      31U
#define CAN_BTIMR_SILM_Msk                      (0x1U << CAN_BTIMR_SILM_Pos)
#define CAN_BTIMR_SILM                          CAN_BTIMR_SILM_Msk

/* CAN_TTCTLR */
#define CAN_TTCTLR_TIMCMV_Pos                   0U
#define CAN_TTCTLR_TIMCMV_Msk                   (0xFFFFU << CAN_TTCTLR_TIMCMV_Pos)
#define CAN_TTCTLR_TIMCMV                       CAN_TTCTLR_TIMCMV_Msk
#define CAN_TTCTLR_TIMRST_Pos                   16U
#define CAN_TTCTLR_TIMRST_Msk                   (0x1U << CAN_TTCTLR_TIMRST_Pos)
#define CAN_TTCTLR_TIMRST                       CAN_TTCTLR_TIMRST_Msk
#define CAN_TTCTLR_MODE_Pos                     17U
#define CAN_TTCTLR_MODE_Msk                     (0x1U << CAN_TTCTLR_MODE_Pos)
#define CAN_TTCTLR_MODE                         CAN_TTCTLR_MODE_Msk

/* CAN_TXMIR */
#define CAN_TXMIR_TXRQ_Pos                      0U
#define CAN_TXMIR_TXRQ_Msk                      (0x1U << CAN_TXMIR_TXRQ_Pos)
#define CAN_TXMIR_TXRQ                          CAN_TXMIR_TXRQ_Msk
#define CAN_TXMIR_RTR_Pos                       1U
#define CAN_TXMIR_RTR_Msk                       (0x1U << CAN_TXMIR_RTR_Pos)
#define CAN_TXMIR_RTR                           CAN_TXMIR_RTR_Msk
#define CAN_TXMIR_IDE_Pos                       2U
#define CAN_TXMIR_IDE_Msk                       (0x1U << CAN_TXMIR_IDE_Pos)
#define CAN_TXMIR_IDE                           CAN_TXMIR_IDE_Msk
#define CAN_TXMIR_EXID_Pos                      3U
#define CAN_TXMIR_EXID_Msk                      (0x3FFFFU << CAN_TXMIR_EXID_Pos)
#define CAN_TXMIR_EXID                          CAN_TXMIR_EXID_Msk
#define CAN_TXMIR_STID_Pos                      21U
#define CAN_TXMIR_STID_Msk                      (0x7FFU << CAN_TXMIR_STID_Pos)
#define CAN_TXMIR_STID                          CAN_TXMIR_STID_Msk

/* CAN_TXMDTR */
#define CAN_TXMDTR_DLC_Pos                      0U
#define CAN_TXMDTR_DLC_Msk                      (0xFU << CAN_TXMDTR_DLC_Pos)
#define CAN_TXMDTR_DLC                          CAN_TXMDTR_DLC_Msk
#define CAN_TXMDTR_TGT_Pos                      8U
#define CAN_TXMDTR_TGT_Msk                      (0x1U << CAN_TXMDTR_TGT_Pos)
#define CAN_TXMDTR_TGT                          CAN_TXMDTR_TGT_Msk
#define CAN_TXMDTR_TIME_Pos                     16U
#define CAN_TXMDTR_TIME_Msk                     (0xFFFFU << CAN_TXMDTR_TIME_Pos)
#define CAN_TXMDTR_TIME                         CAN_TXMDTR_TIME_Msk

/* CAN_TXMDLR */
#define CAN_TXMDLR_DATA_Pos(n)                  (0U + ((n) * 8U))
#define CAN_TXMDLR_DATA_Msk(n)                  (0xFFU << CAN_TXMDLR_DATA_Pos(n))

/* CAN_TXMDHR */
#define CAN_TXMDHR_DATA_Pos(n)                  (0U + ((n) * 8U))
#define CAN_TXMDHR_DATA_Msk(n)                  (0xFFU << CAN_TXMDHR_DATA_Pos(n))

/* CAN_RXMIR */
#define CAN_RXMIR_RTR_Pos                       1U
#define CAN_RXMIR_RTR_Msk                       (0x1U << CAN_RXMIR_RTR_Pos)
#define CAN_RXMIR_RTR                           CAN_RXMIR_RTR_Msk
#define CAN_RXMIR_IDE_Pos                       2U
#define CAN_RXMIR_IDE_Msk                       (0x1U << CAN_RXMIR_IDE_Pos)
#define CAN_RXMIR_IDE                           CAN_RXMIR_IDE_Msk
#define CAN_RXMIR_EXID_Pos                      3U
#define CAN_RXMIR_EXID_Msk                      (0x3FFFFU << CAN_RXMIR_EXID_Pos)
#define CAN_RXMIR_EXID                          CAN_RXMIR_EXID_Msk
#define CAN_RXMIR_STID_Pos                      21U
#define CAN_RXMIR_STID_Msk                      (0x7FFU << CAN_RXMIR_STID_Pos)
#define CAN_RXMIR_STID                          CAN_RXMIR_STID_Msk

/* CAN_RXMDTR */
#define CAN_RXMDTR_DLC_Pos                      0U
#define CAN_RXMDTR_DLC_Msk                      (0xFU << CAN_RXMDTR_DLC_Pos)
#define CAN_RXMDTR_DLC                          CAN_RXMDTR_DLC_Msk
#define CAN_RXMDTR_FMI_Pos                      8U
#define CAN_RXMDTR_FMI_Msk                      (0xFFU << CAN_RXMDTR_FMI_Pos)
#define CAN_RXMDTR_FMI                          CAN_RXMDTR_FMI_Msk
#define CAN_RXMDTR_TIME_Pos                     16U
#define CAN_RXMDTR_TIME_Msk                     (0xFFFFU << CAN_RXMDTR_TIME_Pos)
#define CAN_RXMDTR_TIME                         CAN_RXMDTR_TIME_Msk

/* CAN_RXMDLR */
#define CAN_RXMDLR_DATA_Pos(n)                  (0U + ((n) * 8U))
#define CAN_RXMDLR_DATA_Msk(n)                  (0xFFU << CAN_RXMDLR_DATA_Pos(n))

/* CAN_RXMDHR */
#define CAN_RXMDHR_DATA_Pos(n)                  (0U + ((n) * 8U))
#define CAN_RXMDHR_DATA_Msk(n)                  (0xFFU << CAN_RXMDHR_DATA_Pos(n))

/* CAN_FCTLR */
#define CAN_FCTLR_FINIT_Pos                     0U
#define CAN_FCTLR_FINIT_Msk                     (0x1U << CAN_FCTLR_FINIT_Pos)
#define CAN_FCTLR_FINIT                         CAN_FCTLR_FINIT_Msk
#define CAN_FCTLR_CAN2SB_Pos                    8U
#define CAN_FCTLR_CAN2SB_Msk                    (0x3FU << CAN_FCTLR_CAN2SB_Pos)
#define CAN_FCTLR_CAN2SB                        CAN_FCTLR_CAN2SB_Msk

/* CAN_FMCFGR */
#define CAN_FMCFGR_FBM_Pos(n)                   (0U + ((n) * 1U))
#define CAN_FMCFGR_FBM_Msk(n)                   (0x1U << CAN_FMCFGR_FBM_Pos(n))

/* CAN_FSCFGR */
#define CAN_FSCFGR_FSC_Pos(n)                   (0U + ((n) * 1U))
#define CAN_FSCFGR_FSC_Msk(n)                   (0x1U << CAN_FSCFGR_FSC_Pos(n))

/* CAN_FAFIFOR */
#define CAN_FAFIFOR_FFA_Pos(n)                  (0U + ((n) * 1U))
#define CAN_FAFIFOR_FFA_Msk(n)                  (0x1U << CAN_FAFIFOR_FFA_Pos(n))

/* CAN_FWR */
#define CAN_FWR_FACT_Pos(n)                     (0U + ((n) * 1U))
#define CAN_FWR_FACT_Msk(n)                     (0x1U << CAN_FWR_FACT_Pos(n))

/* CAN_FR */
#define CAN_FR_FB_Pos(n)                        (0U + ((n) * 1U))
#define CAN_FR_FB_Msk(n)                        (0x1U << CAN_FR_FB_Pos(n))

/*===========================================================================*/
/* CRC (h4) fields.                                                          */
/*===========================================================================*/

/* CRC_DATAR */
#define CRC_DATAR_DR_Pos                        0U
#define CRC_DATAR_DR_Msk                        (0xFFFFFFFFU << CRC_DATAR_DR_Pos)
#define CRC_DATAR_DR                            CRC_DATAR_DR_Msk

/* CRC_IDATAR */
#define CRC_IDATAR_IDR_Pos                      0U
#define CRC_IDATAR_IDR_Msk                      (0xFFU << CRC_IDATAR_IDR_Pos)
#define CRC_IDATAR_IDR                          CRC_IDATAR_IDR_Msk

/* CRC_CTLR */
#define CRC_CTLR_RESET_Pos                      0U
#define CRC_CTLR_RESET_Msk                      (0x1U << CRC_CTLR_RESET_Pos)
#define CRC_CTLR_RESET                          CRC_CTLR_RESET_Msk

/*===========================================================================*/
/* DMA (v205) fields.                                                        */
/*===========================================================================*/

/* DMA_INTFR */
#define DMA_INTFR_GIF1_Pos                      0U
#define DMA_INTFR_GIF1_Msk                      (0x1U << DMA_INTFR_GIF1_Pos)
#define DMA_INTFR_GIF1                          DMA_INTFR_GIF1_Msk
#define DMA_INTFR_TCIF1_Pos                     1U
#define DMA_INTFR_TCIF1_Msk                     (0x1U << DMA_INTFR_TCIF1_Pos)
#define DMA_INTFR_TCIF1                         DMA_INTFR_TCIF1_Msk
#define DMA_INTFR_HTIF1_Pos                     2U
#define DMA_INTFR_HTIF1_Msk                     (0x1U << DMA_INTFR_HTIF1_Pos)
#define DMA_INTFR_HTIF1                         DMA_INTFR_HTIF1_Msk
#define DMA_INTFR_TEIF1_Pos                     3U
#define DMA_INTFR_TEIF1_Msk                     (0x1U << DMA_INTFR_TEIF1_Pos)
#define DMA_INTFR_TEIF1                         DMA_INTFR_TEIF1_Msk
#define DMA_INTFR_GIF2_Pos                      4U
#define DMA_INTFR_GIF2_Msk                      (0x1U << DMA_INTFR_GIF2_Pos)
#define DMA_INTFR_GIF2                          DMA_INTFR_GIF2_Msk
#define DMA_INTFR_TCIF2_Pos                     5U
#define DMA_INTFR_TCIF2_Msk                     (0x1U << DMA_INTFR_TCIF2_Pos)
#define DMA_INTFR_TCIF2                         DMA_INTFR_TCIF2_Msk
#define DMA_INTFR_HTIF2_Pos                     6U
#define DMA_INTFR_HTIF2_Msk                     (0x1U << DMA_INTFR_HTIF2_Pos)
#define DMA_INTFR_HTIF2                         DMA_INTFR_HTIF2_Msk
#define DMA_INTFR_TEIF2_Pos                     7U
#define DMA_INTFR_TEIF2_Msk                     (0x1U << DMA_INTFR_TEIF2_Pos)
#define DMA_INTFR_TEIF2                         DMA_INTFR_TEIF2_Msk
#define DMA_INTFR_GIF3_Pos                      8U
#define DMA_INTFR_GIF3_Msk                      (0x1U << DMA_INTFR_GIF3_Pos)
#define DMA_INTFR_GIF3                          DMA_INTFR_GIF3_Msk
#define DMA_INTFR_TCIF3_Pos                     9U
#define DMA_INTFR_TCIF3_Msk                     (0x1U << DMA_INTFR_TCIF3_Pos)
#define DMA_INTFR_TCIF3                         DMA_INTFR_TCIF3_Msk
#define DMA_INTFR_HTIF3_Pos                     10U
#define DMA_INTFR_HTIF3_Msk                     (0x1U << DMA_INTFR_HTIF3_Pos)
#define DMA_INTFR_HTIF3                         DMA_INTFR_HTIF3_Msk
#define DMA_INTFR_TEIF3_Pos                     11U
#define DMA_INTFR_TEIF3_Msk                     (0x1U << DMA_INTFR_TEIF3_Pos)
#define DMA_INTFR_TEIF3                         DMA_INTFR_TEIF3_Msk
#define DMA_INTFR_GIF4_Pos                      12U
#define DMA_INTFR_GIF4_Msk                      (0x1U << DMA_INTFR_GIF4_Pos)
#define DMA_INTFR_GIF4                          DMA_INTFR_GIF4_Msk
#define DMA_INTFR_TCIF4_Pos                     13U
#define DMA_INTFR_TCIF4_Msk                     (0x1U << DMA_INTFR_TCIF4_Pos)
#define DMA_INTFR_TCIF4                         DMA_INTFR_TCIF4_Msk
#define DMA_INTFR_HTIF4_Pos                     14U
#define DMA_INTFR_HTIF4_Msk                     (0x1U << DMA_INTFR_HTIF4_Pos)
#define DMA_INTFR_HTIF4                         DMA_INTFR_HTIF4_Msk
#define DMA_INTFR_TEIF4_Pos                     15U
#define DMA_INTFR_TEIF4_Msk                     (0x1U << DMA_INTFR_TEIF4_Pos)
#define DMA_INTFR_TEIF4                         DMA_INTFR_TEIF4_Msk
#define DMA_INTFR_GIF5_Pos                      16U
#define DMA_INTFR_GIF5_Msk                      (0x1U << DMA_INTFR_GIF5_Pos)
#define DMA_INTFR_GIF5                          DMA_INTFR_GIF5_Msk
#define DMA_INTFR_TCIF5_Pos                     17U
#define DMA_INTFR_TCIF5_Msk                     (0x1U << DMA_INTFR_TCIF5_Pos)
#define DMA_INTFR_TCIF5                         DMA_INTFR_TCIF5_Msk
#define DMA_INTFR_HTIF5_Pos                     18U
#define DMA_INTFR_HTIF5_Msk                     (0x1U << DMA_INTFR_HTIF5_Pos)
#define DMA_INTFR_HTIF5                         DMA_INTFR_HTIF5_Msk
#define DMA_INTFR_TEIF5_Pos                     19U
#define DMA_INTFR_TEIF5_Msk                     (0x1U << DMA_INTFR_TEIF5_Pos)
#define DMA_INTFR_TEIF5                         DMA_INTFR_TEIF5_Msk
#define DMA_INTFR_GIF6_Pos                      20U
#define DMA_INTFR_GIF6_Msk                      (0x1U << DMA_INTFR_GIF6_Pos)
#define DMA_INTFR_GIF6                          DMA_INTFR_GIF6_Msk
#define DMA_INTFR_TCIF6_Pos                     21U
#define DMA_INTFR_TCIF6_Msk                     (0x1U << DMA_INTFR_TCIF6_Pos)
#define DMA_INTFR_TCIF6                         DMA_INTFR_TCIF6_Msk
#define DMA_INTFR_HTIF6_Pos                     22U
#define DMA_INTFR_HTIF6_Msk                     (0x1U << DMA_INTFR_HTIF6_Pos)
#define DMA_INTFR_HTIF6                         DMA_INTFR_HTIF6_Msk
#define DMA_INTFR_TEIF6_Pos                     23U
#define DMA_INTFR_TEIF6_Msk                     (0x1U << DMA_INTFR_TEIF6_Pos)
#define DMA_INTFR_TEIF6                         DMA_INTFR_TEIF6_Msk
#define DMA_INTFR_GIF7_Pos                      24U
#define DMA_INTFR_GIF7_Msk                      (0x1U << DMA_INTFR_GIF7_Pos)
#define DMA_INTFR_GIF7                          DMA_INTFR_GIF7_Msk
#define DMA_INTFR_TCIF7_Pos                     25U
#define DMA_INTFR_TCIF7_Msk                     (0x1U << DMA_INTFR_TCIF7_Pos)
#define DMA_INTFR_TCIF7                         DMA_INTFR_TCIF7_Msk
#define DMA_INTFR_HTIF7_Pos                     26U
#define DMA_INTFR_HTIF7_Msk                     (0x1U << DMA_INTFR_HTIF7_Pos)
#define DMA_INTFR_HTIF7                         DMA_INTFR_HTIF7_Msk
#define DMA_INTFR_TEIF7_Pos                     27U
#define DMA_INTFR_TEIF7_Msk                     (0x1U << DMA_INTFR_TEIF7_Pos)
#define DMA_INTFR_TEIF7                         DMA_INTFR_TEIF7_Msk
#define DMA_INTFR_GIF8_Pos                      28U
#define DMA_INTFR_GIF8_Msk                      (0x1U << DMA_INTFR_GIF8_Pos)
#define DMA_INTFR_GIF8                          DMA_INTFR_GIF8_Msk
#define DMA_INTFR_TCIF8_Pos                     29U
#define DMA_INTFR_TCIF8_Msk                     (0x1U << DMA_INTFR_TCIF8_Pos)
#define DMA_INTFR_TCIF8                         DMA_INTFR_TCIF8_Msk
#define DMA_INTFR_HTIF8_Pos                     30U
#define DMA_INTFR_HTIF8_Msk                     (0x1U << DMA_INTFR_HTIF8_Pos)
#define DMA_INTFR_HTIF8                         DMA_INTFR_HTIF8_Msk
#define DMA_INTFR_TEIF8_Pos                     31U
#define DMA_INTFR_TEIF8_Msk                     (0x1U << DMA_INTFR_TEIF8_Pos)
#define DMA_INTFR_TEIF8                         DMA_INTFR_TEIF8_Msk

/* DMA_INTFCR */
#define DMA_INTFCR_CGIF1_Pos                    0U
#define DMA_INTFCR_CGIF1_Msk                    (0x1U << DMA_INTFCR_CGIF1_Pos)
#define DMA_INTFCR_CGIF1                        DMA_INTFCR_CGIF1_Msk
#define DMA_INTFCR_CTCIF1_Pos                   1U
#define DMA_INTFCR_CTCIF1_Msk                   (0x1U << DMA_INTFCR_CTCIF1_Pos)
#define DMA_INTFCR_CTCIF1                       DMA_INTFCR_CTCIF1_Msk
#define DMA_INTFCR_CHTIF1_Pos                   2U
#define DMA_INTFCR_CHTIF1_Msk                   (0x1U << DMA_INTFCR_CHTIF1_Pos)
#define DMA_INTFCR_CHTIF1                       DMA_INTFCR_CHTIF1_Msk
#define DMA_INTFCR_CTEIF1_Pos                   3U
#define DMA_INTFCR_CTEIF1_Msk                   (0x1U << DMA_INTFCR_CTEIF1_Pos)
#define DMA_INTFCR_CTEIF1                       DMA_INTFCR_CTEIF1_Msk
#define DMA_INTFCR_CGIF2_Pos                    4U
#define DMA_INTFCR_CGIF2_Msk                    (0x1U << DMA_INTFCR_CGIF2_Pos)
#define DMA_INTFCR_CGIF2                        DMA_INTFCR_CGIF2_Msk
#define DMA_INTFCR_CTCIF2_Pos                   5U
#define DMA_INTFCR_CTCIF2_Msk                   (0x1U << DMA_INTFCR_CTCIF2_Pos)
#define DMA_INTFCR_CTCIF2                       DMA_INTFCR_CTCIF2_Msk
#define DMA_INTFCR_CHTIF2_Pos                   6U
#define DMA_INTFCR_CHTIF2_Msk                   (0x1U << DMA_INTFCR_CHTIF2_Pos)
#define DMA_INTFCR_CHTIF2                       DMA_INTFCR_CHTIF2_Msk
#define DMA_INTFCR_CTEIF2_Pos                   7U
#define DMA_INTFCR_CTEIF2_Msk                   (0x1U << DMA_INTFCR_CTEIF2_Pos)
#define DMA_INTFCR_CTEIF2                       DMA_INTFCR_CTEIF2_Msk
#define DMA_INTFCR_CGIF3_Pos                    8U
#define DMA_INTFCR_CGIF3_Msk                    (0x1U << DMA_INTFCR_CGIF3_Pos)
#define DMA_INTFCR_CGIF3                        DMA_INTFCR_CGIF3_Msk
#define DMA_INTFCR_CTCIF3_Pos                   9U
#define DMA_INTFCR_CTCIF3_Msk                   (0x1U << DMA_INTFCR_CTCIF3_Pos)
#define DMA_INTFCR_CTCIF3                       DMA_INTFCR_CTCIF3_Msk
#define DMA_INTFCR_CHTIF3_Pos                   10U
#define DMA_INTFCR_CHTIF3_Msk                   (0x1U << DMA_INTFCR_CHTIF3_Pos)
#define DMA_INTFCR_CHTIF3                       DMA_INTFCR_CHTIF3_Msk
#define DMA_INTFCR_CTEIF3_Pos                   11U
#define DMA_INTFCR_CTEIF3_Msk                   (0x1U << DMA_INTFCR_CTEIF3_Pos)
#define DMA_INTFCR_CTEIF3                       DMA_INTFCR_CTEIF3_Msk
#define DMA_INTFCR_CGIF4_Pos                    12U
#define DMA_INTFCR_CGIF4_Msk                    (0x1U << DMA_INTFCR_CGIF4_Pos)
#define DMA_INTFCR_CGIF4                        DMA_INTFCR_CGIF4_Msk
#define DMA_INTFCR_CTCIF4_Pos                   13U
#define DMA_INTFCR_CTCIF4_Msk                   (0x1U << DMA_INTFCR_CTCIF4_Pos)
#define DMA_INTFCR_CTCIF4                       DMA_INTFCR_CTCIF4_Msk
#define DMA_INTFCR_CHTIF4_Pos                   14U
#define DMA_INTFCR_CHTIF4_Msk                   (0x1U << DMA_INTFCR_CHTIF4_Pos)
#define DMA_INTFCR_CHTIF4                       DMA_INTFCR_CHTIF4_Msk
#define DMA_INTFCR_CTEIF4_Pos                   15U
#define DMA_INTFCR_CTEIF4_Msk                   (0x1U << DMA_INTFCR_CTEIF4_Pos)
#define DMA_INTFCR_CTEIF4                       DMA_INTFCR_CTEIF4_Msk
#define DMA_INTFCR_CGIF5_Pos                    16U
#define DMA_INTFCR_CGIF5_Msk                    (0x1U << DMA_INTFCR_CGIF5_Pos)
#define DMA_INTFCR_CGIF5                        DMA_INTFCR_CGIF5_Msk
#define DMA_INTFCR_CTCIF5_Pos                   17U
#define DMA_INTFCR_CTCIF5_Msk                   (0x1U << DMA_INTFCR_CTCIF5_Pos)
#define DMA_INTFCR_CTCIF5                       DMA_INTFCR_CTCIF5_Msk
#define DMA_INTFCR_CHTIF5_Pos                   18U
#define DMA_INTFCR_CHTIF5_Msk                   (0x1U << DMA_INTFCR_CHTIF5_Pos)
#define DMA_INTFCR_CHTIF5                       DMA_INTFCR_CHTIF5_Msk
#define DMA_INTFCR_CTEIF5_Pos                   19U
#define DMA_INTFCR_CTEIF5_Msk                   (0x1U << DMA_INTFCR_CTEIF5_Pos)
#define DMA_INTFCR_CTEIF5                       DMA_INTFCR_CTEIF5_Msk
#define DMA_INTFCR_CGIF6_Pos                    20U
#define DMA_INTFCR_CGIF6_Msk                    (0x1U << DMA_INTFCR_CGIF6_Pos)
#define DMA_INTFCR_CGIF6                        DMA_INTFCR_CGIF6_Msk
#define DMA_INTFCR_CTCIF6_Pos                   21U
#define DMA_INTFCR_CTCIF6_Msk                   (0x1U << DMA_INTFCR_CTCIF6_Pos)
#define DMA_INTFCR_CTCIF6                       DMA_INTFCR_CTCIF6_Msk
#define DMA_INTFCR_CHTIF6_Pos                   22U
#define DMA_INTFCR_CHTIF6_Msk                   (0x1U << DMA_INTFCR_CHTIF6_Pos)
#define DMA_INTFCR_CHTIF6                       DMA_INTFCR_CHTIF6_Msk
#define DMA_INTFCR_CTEIF6_Pos                   23U
#define DMA_INTFCR_CTEIF6_Msk                   (0x1U << DMA_INTFCR_CTEIF6_Pos)
#define DMA_INTFCR_CTEIF6                       DMA_INTFCR_CTEIF6_Msk
#define DMA_INTFCR_CGIF7_Pos                    24U
#define DMA_INTFCR_CGIF7_Msk                    (0x1U << DMA_INTFCR_CGIF7_Pos)
#define DMA_INTFCR_CGIF7                        DMA_INTFCR_CGIF7_Msk
#define DMA_INTFCR_CTCIF7_Pos                   25U
#define DMA_INTFCR_CTCIF7_Msk                   (0x1U << DMA_INTFCR_CTCIF7_Pos)
#define DMA_INTFCR_CTCIF7                       DMA_INTFCR_CTCIF7_Msk
#define DMA_INTFCR_CHTIF7_Pos                   26U
#define DMA_INTFCR_CHTIF7_Msk                   (0x1U << DMA_INTFCR_CHTIF7_Pos)
#define DMA_INTFCR_CHTIF7                       DMA_INTFCR_CHTIF7_Msk
#define DMA_INTFCR_CTEIF7_Pos                   27U
#define DMA_INTFCR_CTEIF7_Msk                   (0x1U << DMA_INTFCR_CTEIF7_Pos)
#define DMA_INTFCR_CTEIF7                       DMA_INTFCR_CTEIF7_Msk
#define DMA_INTFCR_CGIF8_Pos                    28U
#define DMA_INTFCR_CGIF8_Msk                    (0x1U << DMA_INTFCR_CGIF8_Pos)
#define DMA_INTFCR_CGIF8                        DMA_INTFCR_CGIF8_Msk
#define DMA_INTFCR_CTCIF8_Pos                   29U
#define DMA_INTFCR_CTCIF8_Msk                   (0x1U << DMA_INTFCR_CTCIF8_Pos)
#define DMA_INTFCR_CTCIF8                       DMA_INTFCR_CTCIF8_Msk
#define DMA_INTFCR_CHTIF8_Pos                   30U
#define DMA_INTFCR_CHTIF8_Msk                   (0x1U << DMA_INTFCR_CHTIF8_Pos)
#define DMA_INTFCR_CHTIF8                       DMA_INTFCR_CHTIF8_Msk
#define DMA_INTFCR_CTEIF8_Pos                   31U
#define DMA_INTFCR_CTEIF8_Msk                   (0x1U << DMA_INTFCR_CTEIF8_Pos)
#define DMA_INTFCR_CTEIF8                       DMA_INTFCR_CTEIF8_Msk

/* DMA_CH_CFGR */
#define DMA_CH_CFGR_EN_Pos                      0U
#define DMA_CH_CFGR_EN_Msk                      (0x1U << DMA_CH_CFGR_EN_Pos)
#define DMA_CH_CFGR_EN                          DMA_CH_CFGR_EN_Msk
#define DMA_CH_CFGR_TCIE_Pos                    1U
#define DMA_CH_CFGR_TCIE_Msk                    (0x1U << DMA_CH_CFGR_TCIE_Pos)
#define DMA_CH_CFGR_TCIE                        DMA_CH_CFGR_TCIE_Msk
#define DMA_CH_CFGR_HTIE_Pos                    2U
#define DMA_CH_CFGR_HTIE_Msk                    (0x1U << DMA_CH_CFGR_HTIE_Pos)
#define DMA_CH_CFGR_HTIE                        DMA_CH_CFGR_HTIE_Msk
#define DMA_CH_CFGR_TEIE_Pos                    3U
#define DMA_CH_CFGR_TEIE_Msk                    (0x1U << DMA_CH_CFGR_TEIE_Pos)
#define DMA_CH_CFGR_TEIE                        DMA_CH_CFGR_TEIE_Msk
#define DMA_CH_CFGR_DIR_Pos                     4U
#define DMA_CH_CFGR_DIR_Msk                     (0x1U << DMA_CH_CFGR_DIR_Pos)
#define DMA_CH_CFGR_DIR                         DMA_CH_CFGR_DIR_Msk
#define DMA_CH_CFGR_CIRC_Pos                    5U
#define DMA_CH_CFGR_CIRC_Msk                    (0x1U << DMA_CH_CFGR_CIRC_Pos)
#define DMA_CH_CFGR_CIRC                        DMA_CH_CFGR_CIRC_Msk
#define DMA_CH_CFGR_PINC_Pos                    6U
#define DMA_CH_CFGR_PINC_Msk                    (0x1U << DMA_CH_CFGR_PINC_Pos)
#define DMA_CH_CFGR_PINC                        DMA_CH_CFGR_PINC_Msk
#define DMA_CH_CFGR_MINC_Pos                    7U
#define DMA_CH_CFGR_MINC_Msk                    (0x1U << DMA_CH_CFGR_MINC_Pos)
#define DMA_CH_CFGR_MINC                        DMA_CH_CFGR_MINC_Msk
#define DMA_CH_CFGR_PSIZE_Pos                   8U
#define DMA_CH_CFGR_PSIZE_Msk                   (0x3U << DMA_CH_CFGR_PSIZE_Pos)
#define DMA_CH_CFGR_PSIZE                       DMA_CH_CFGR_PSIZE_Msk
#define DMA_CH_CFGR_MSIZE_Pos                   10U
#define DMA_CH_CFGR_MSIZE_Msk                   (0x3U << DMA_CH_CFGR_MSIZE_Pos)
#define DMA_CH_CFGR_MSIZE                       DMA_CH_CFGR_MSIZE_Msk
#define DMA_CH_CFGR_PL_Pos                      12U
#define DMA_CH_CFGR_PL_Msk                      (0x3U << DMA_CH_CFGR_PL_Pos)
#define DMA_CH_CFGR_PL                          DMA_CH_CFGR_PL_Msk
#define DMA_CH_CFGR_MEM2MEM_Pos                 14U
#define DMA_CH_CFGR_MEM2MEM_Msk                 (0x1U << DMA_CH_CFGR_MEM2MEM_Pos)
#define DMA_CH_CFGR_MEM2MEM                     DMA_CH_CFGR_MEM2MEM_Msk

/* DMA_CH_CNTR */
#define DMA_CH_CNTR_NDT_Pos                     0U
#define DMA_CH_CNTR_NDT_Msk                     (0xFFFFU << DMA_CH_CNTR_NDT_Pos)
#define DMA_CH_CNTR_NDT                         DMA_CH_CNTR_NDT_Msk

/*===========================================================================*/
/* EXTEND (v3) fields.                                                       */
/*===========================================================================*/

/* EXTEND_CTR */
#define EXTEND_CTR_USBDLS_Pos                   0U
#define EXTEND_CTR_USBDLS_Msk                   (0x1U << EXTEND_CTR_USBDLS_Pos)
#define EXTEND_CTR_USBDLS                       EXTEND_CTR_USBDLS_Msk
#define EXTEND_CTR_USBDPU_Pos                   1U
#define EXTEND_CTR_USBDPU_Msk                   (0x1U << EXTEND_CTR_USBDPU_Pos)
#define EXTEND_CTR_USBDPU                       EXTEND_CTR_USBDPU_Msk
#define EXTEND_CTR_ETH_10M_EN_Pos               2U
#define EXTEND_CTR_ETH_10M_EN_Msk               (0x1U << EXTEND_CTR_ETH_10M_EN_Pos)
#define EXTEND_CTR_ETH_10M_EN                   EXTEND_CTR_ETH_10M_EN_Msk
#define EXTEND_CTR_ETH_RGMII_EN_Pos             3U
#define EXTEND_CTR_ETH_RGMII_EN_Msk             (0x1U << EXTEND_CTR_ETH_RGMII_EN_Pos)
#define EXTEND_CTR_ETH_RGMII_EN                 EXTEND_CTR_ETH_RGMII_EN_Msk
#define EXTEND_CTR_PLL_HSI_PRE_Pos              4U
#define EXTEND_CTR_PLL_HSI_PRE_Msk              (0x1U << EXTEND_CTR_PLL_HSI_PRE_Pos)
#define EXTEND_CTR_PLL_HSI_PRE                  EXTEND_CTR_PLL_HSI_PRE_Msk
#define EXTEND_CTR_LOCKUP_EN_Pos                6U
#define EXTEND_CTR_LOCKUP_EN_Msk                (0x1U << EXTEND_CTR_LOCKUP_EN_Pos)
#define EXTEND_CTR_LOCKUP_EN                    EXTEND_CTR_LOCKUP_EN_Msk
#define EXTEND_CTR_LOCKUP_RSTF_Pos              7U
#define EXTEND_CTR_LOCKUP_RSTF_Msk              (0x1U << EXTEND_CTR_LOCKUP_RSTF_Pos)
#define EXTEND_CTR_LOCKUP_RSTF                  EXTEND_CTR_LOCKUP_RSTF_Msk
#define EXTEND_CTR_ULLDO_TRIM_Pos               8U
#define EXTEND_CTR_ULLDO_TRIM_Msk               (0x3U << EXTEND_CTR_ULLDO_TRIM_Pos)
#define EXTEND_CTR_ULLDO_TRIM                   EXTEND_CTR_ULLDO_TRIM_Msk
#define EXTEND_CTR_LDO_TRIM_Pos                 10U
#define EXTEND_CTR_LDO_TRIM_Msk                 (0x3U << EXTEND_CTR_LDO_TRIM_Pos)
#define EXTEND_CTR_LDO_TRIM                     EXTEND_CTR_LDO_TRIM_Msk
#define EXTEND_CTR_HSE_KEEP_LP_Pos              12U
#define EXTEND_CTR_HSE_KEEP_LP_Msk              (0x1U << EXTEND_CTR_HSE_KEEP_LP_Pos)
#define EXTEND_CTR_HSE_KEEP_LP                  EXTEND_CTR_HSE_KEEP_LP_Msk

/*===========================================================================*/
/* EXTI (common) fields.                                                     */
/*===========================================================================*/

/* EXTI_INTENR */
#define EXTI_INTENR_MR_Pos(n)                   (0U + ((n) * 1U))
#define EXTI_INTENR_MR_Msk(n)                   (0x1U << EXTI_INTENR_MR_Pos(n))

/* EXTI_EVENR */
#define EXTI_EVENR_MR_Pos(n)                    (0U + ((n) * 1U))
#define EXTI_EVENR_MR_Msk(n)                    (0x1U << EXTI_EVENR_MR_Pos(n))

/* EXTI_RTENR */
#define EXTI_RTENR_TR_Pos(n)                    (0U + ((n) * 1U))
#define EXTI_RTENR_TR_Msk(n)                    (0x1U << EXTI_RTENR_TR_Pos(n))

/* EXTI_FTENR */
#define EXTI_FTENR_TR_Pos(n)                    (0U + ((n) * 1U))
#define EXTI_FTENR_TR_Msk(n)                    (0x1U << EXTI_FTENR_TR_Pos(n))

/* EXTI_SWIEVR */
#define EXTI_SWIEVR_SWIE_Pos(n)                 (0U + ((n) * 1U))
#define EXTI_SWIEVR_SWIE_Msk(n)                 (0x1U << EXTI_SWIEVR_SWIE_Pos(n))

/* EXTI_INTFR */
#define EXTI_INTFR_IF_Pos(n)                    (0U + ((n) * 1U))
#define EXTI_INTFR_IF_Msk(n)                    (0x1U << EXTI_INTFR_IF_Pos(n))

/*===========================================================================*/
/* FLASH (v3) fields.                                                        */
/*===========================================================================*/

/* FLASH_KEYR */
#define FLASH_KEYR_KEYR_Pos                     0U
#define FLASH_KEYR_KEYR_Msk                     (0xFFFFFFFFU << FLASH_KEYR_KEYR_Pos)
#define FLASH_KEYR_KEYR                         FLASH_KEYR_KEYR_Msk

/* FLASH_OBKEYR */
#define FLASH_OBKEYR_OPTKEY_Pos                 0U
#define FLASH_OBKEYR_OPTKEY_Msk                 (0xFFFFFFFFU << FLASH_OBKEYR_OPTKEY_Pos)
#define FLASH_OBKEYR_OPTKEY                     FLASH_OBKEYR_OPTKEY_Msk

/* FLASH_STATR */
#define FLASH_STATR_BSY_Pos                     0U
#define FLASH_STATR_BSY_Msk                     (0x1U << FLASH_STATR_BSY_Pos)
#define FLASH_STATR_BSY                         FLASH_STATR_BSY_Msk
#define FLASH_STATR_WR_BSY_Pos                  1U
#define FLASH_STATR_WR_BSY_Msk                  (0x1U << FLASH_STATR_WR_BSY_Pos)
#define FLASH_STATR_WR_BSY                      FLASH_STATR_WR_BSY_Msk
#define FLASH_STATR_WRPRTERR_Pos                4U
#define FLASH_STATR_WRPRTERR_Msk                (0x1U << FLASH_STATR_WRPRTERR_Pos)
#define FLASH_STATR_WRPRTERR                    FLASH_STATR_WRPRTERR_Msk
#define FLASH_STATR_EOP_Pos                     5U
#define FLASH_STATR_EOP_Msk                     (0x1U << FLASH_STATR_EOP_Pos)
#define FLASH_STATR_EOP                         FLASH_STATR_EOP_Msk
#define FLASH_STATR_ENHANCE_MOD_STA_Pos         7U
#define FLASH_STATR_ENHANCE_MOD_STA_Msk         (0x1U << FLASH_STATR_ENHANCE_MOD_STA_Pos)
#define FLASH_STATR_ENHANCE_MOD_STA             FLASH_STATR_ENHANCE_MOD_STA_Msk

/* FLASH_CTLR */
#define FLASH_CTLR_PG_Pos                       0U
#define FLASH_CTLR_PG_Msk                       (0x1U << FLASH_CTLR_PG_Pos)
#define FLASH_CTLR_PG                           FLASH_CTLR_PG_Msk
#define FLASH_CTLR_PER_Pos                      1U
#define FLASH_CTLR_PER_Msk                      (0x1U << FLASH_CTLR_PER_Pos)
#define FLASH_CTLR_PER                          FLASH_CTLR_PER_Msk
#define FLASH_CTLR_MER_Pos                      2U
#define FLASH_CTLR_MER_Msk                      (0x1U << FLASH_CTLR_MER_Pos)
#define FLASH_CTLR_MER                          FLASH_CTLR_MER_Msk
#define FLASH_CTLR_OBPG_Pos                     4U
#define FLASH_CTLR_OBPG_Msk                     (0x1U << FLASH_CTLR_OBPG_Pos)
#define FLASH_CTLR_OBPG                         FLASH_CTLR_OBPG_Msk
#define FLASH_CTLR_OBER_Pos                     5U
#define FLASH_CTLR_OBER_Msk                     (0x1U << FLASH_CTLR_OBER_Pos)
#define FLASH_CTLR_OBER                         FLASH_CTLR_OBER_Msk
#define FLASH_CTLR_STRT_Pos                     6U
#define FLASH_CTLR_STRT_Msk                     (0x1U << FLASH_CTLR_STRT_Pos)
#define FLASH_CTLR_STRT                         FLASH_CTLR_STRT_Msk
#define FLASH_CTLR_LOCK_Pos                     7U
#define FLASH_CTLR_LOCK_Msk                     (0x1U << FLASH_CTLR_LOCK_Pos)
#define FLASH_CTLR_LOCK                         FLASH_CTLR_LOCK_Msk
#define FLASH_CTLR_OBWRE_Pos                    9U
#define FLASH_CTLR_OBWRE_Msk                    (0x1U << FLASH_CTLR_OBWRE_Pos)
#define FLASH_CTLR_OBWRE                        FLASH_CTLR_OBWRE_Msk
#define FLASH_CTLR_ERRIE_Pos                    10U
#define FLASH_CTLR_ERRIE_Msk                    (0x1U << FLASH_CTLR_ERRIE_Pos)
#define FLASH_CTLR_ERRIE                        FLASH_CTLR_ERRIE_Msk
#define FLASH_CTLR_EOPIE_Pos                    12U
#define FLASH_CTLR_EOPIE_Msk                    (0x1U << FLASH_CTLR_EOPIE_Pos)
#define FLASH_CTLR_EOPIE                        FLASH_CTLR_EOPIE_Msk
#define FLASH_CTLR_FLOCK_Pos                    15U
#define FLASH_CTLR_FLOCK_Msk                    (0x1U << FLASH_CTLR_FLOCK_Pos)
#define FLASH_CTLR_FLOCK                        FLASH_CTLR_FLOCK_Msk
#define FLASH_CTLR_PAGE_PG_Pos                  16U
#define FLASH_CTLR_PAGE_PG_Msk                  (0x1U << FLASH_CTLR_PAGE_PG_Pos)
#define FLASH_CTLR_PAGE_PG                      FLASH_CTLR_PAGE_PG_Msk
#define FLASH_CTLR_PAGE_ER_Pos                  17U
#define FLASH_CTLR_PAGE_ER_Msk                  (0x1U << FLASH_CTLR_PAGE_ER_Pos)
#define FLASH_CTLR_PAGE_ER                      FLASH_CTLR_PAGE_ER_Msk
#define FLASH_CTLR_BER32_Pos                    18U
#define FLASH_CTLR_BER32_Msk                    (0x1U << FLASH_CTLR_BER32_Pos)
#define FLASH_CTLR_BER32                        FLASH_CTLR_BER32_Msk
#define FLASH_CTLR_BER64_Pos                    19U
#define FLASH_CTLR_BER64_Msk                    (0x1U << FLASH_CTLR_BER64_Pos)
#define FLASH_CTLR_BER64                        FLASH_CTLR_BER64_Msk
#define FLASH_CTLR_PGSTART_Pos                  21U
#define FLASH_CTLR_PGSTART_Msk                  (0x1U << FLASH_CTLR_PGSTART_Pos)
#define FLASH_CTLR_PGSTART                      FLASH_CTLR_PGSTART_Msk
#define FLASH_CTLR_RSENACT_Pos                  22U
#define FLASH_CTLR_RSENACT_Msk                  (0x1U << FLASH_CTLR_RSENACT_Pos)
#define FLASH_CTLR_RSENACT                      FLASH_CTLR_RSENACT_Msk
#define FLASH_CTLR_ENHANCEMODE_Pos              24U
#define FLASH_CTLR_ENHANCEMODE_Msk              (0x1U << FLASH_CTLR_ENHANCEMODE_Pos)
#define FLASH_CTLR_ENHANCEMODE                  FLASH_CTLR_ENHANCEMODE_Msk
#define FLASH_CTLR_SCKMODE_Pos                  25U
#define FLASH_CTLR_SCKMODE_Msk                  (0x1U << FLASH_CTLR_SCKMODE_Pos)
#define FLASH_CTLR_SCKMODE                      FLASH_CTLR_SCKMODE_Msk
#define FLASH_CTLR_BTPG_Pos                     29U
#define FLASH_CTLR_BTPG_Msk                     (0x1U << FLASH_CTLR_BTPG_Pos)
#define FLASH_CTLR_BTPG                         FLASH_CTLR_BTPG_Msk
#define FLASH_CTLR_BTER_Pos                     30U
#define FLASH_CTLR_BTER_Msk                     (0x1U << FLASH_CTLR_BTER_Pos)
#define FLASH_CTLR_BTER                         FLASH_CTLR_BTER_Msk

/* FLASH_ADDR */
#define FLASH_ADDR_FAR_Pos                      0U
#define FLASH_ADDR_FAR_Msk                      (0xFFFFFFFFU << FLASH_ADDR_FAR_Pos)
#define FLASH_ADDR_FAR                          FLASH_ADDR_FAR_Msk

/* FLASH_OBR */
#define FLASH_OBR_OBERR_Pos                     0U
#define FLASH_OBR_OBERR_Msk                     (0x1U << FLASH_OBR_OBERR_Pos)
#define FLASH_OBR_OBERR                         FLASH_OBR_OBERR_Msk
#define FLASH_OBR_RDPRT_Pos                     1U
#define FLASH_OBR_RDPRT_Msk                     (0x1U << FLASH_OBR_RDPRT_Pos)
#define FLASH_OBR_RDPRT                         FLASH_OBR_RDPRT_Msk
#define FLASH_OBR_IWDG_SW_Pos                   2U
#define FLASH_OBR_IWDG_SW_Msk                   (0x1U << FLASH_OBR_IWDG_SW_Pos)
#define FLASH_OBR_IWDG_SW                       FLASH_OBR_IWDG_SW_Msk
#define FLASH_OBR_IWDG_SW_HARDWARE              (0U << FLASH_OBR_IWDG_SW_Pos)
#define FLASH_OBR_IWDG_SW_SOFTWARE              (1U << FLASH_OBR_IWDG_SW_Pos)
#define FLASH_OBR_STOP_RST_Pos                  3U
#define FLASH_OBR_STOP_RST_Msk                  (0x1U << FLASH_OBR_STOP_RST_Pos)
#define FLASH_OBR_STOP_RST                      FLASH_OBR_STOP_RST_Msk
#define FLASH_OBR_STOP_RST_RESET                (0U << FLASH_OBR_STOP_RST_Pos)
#define FLASH_OBR_STOP_RST_NO_RESET             (1U << FLASH_OBR_STOP_RST_Pos)
#define FLASH_OBR_STANDY_RST_Pos                4U
#define FLASH_OBR_STANDY_RST_Msk                (0x1U << FLASH_OBR_STANDY_RST_Pos)
#define FLASH_OBR_STANDY_RST                    FLASH_OBR_STANDY_RST_Msk
#define FLASH_OBR_STANDY_RST_RESET              (0U << FLASH_OBR_STANDY_RST_Pos)
#define FLASH_OBR_STANDY_RST_NO_RESET           (1U << FLASH_OBR_STANDY_RST_Pos)
#define FLASH_OBR_SRAM_CODE_MODE_Pos            8U
#define FLASH_OBR_SRAM_CODE_MODE_Msk            (0x3U << FLASH_OBR_SRAM_CODE_MODE_Pos)
#define FLASH_OBR_SRAM_CODE_MODE                FLASH_OBR_SRAM_CODE_MODE_Msk

/* FLASH_WPR */
#define FLASH_WPR_WRP_Pos                       0U
#define FLASH_WPR_WRP_Msk                       (0xFFFFFFFFU << FLASH_WPR_WRP_Pos)
#define FLASH_WPR_WRP                           FLASH_WPR_WRP_Msk

/* FLASH_MODEKEYR */
#define FLASH_MODEKEYR_MODEKEYR_Pos             0U
#define FLASH_MODEKEYR_MODEKEYR_Msk             (0xFFFFFFFFU << FLASH_MODEKEYR_MODEKEYR_Pos)
#define FLASH_MODEKEYR_MODEKEYR                 FLASH_MODEKEYR_MODEKEYR_Msk

/*===========================================================================*/
/* GPIO (v3) fields.                                                         */
/*===========================================================================*/

/* GPIO_CFGLR */
#define GPIO_CFGLR_MODE_Pos(n)                  (0U + ((n) * 4U))
#define GPIO_CFGLR_MODE_Msk(n)                  (0x3U << GPIO_CFGLR_MODE_Pos(n))
#define GPIO_CFGLR_CNF_Pos(n)                   (2U + ((n) * 4U))
#define GPIO_CFGLR_CNF_Msk(n)                   (0x3U << GPIO_CFGLR_CNF_Pos(n))

/* GPIO_CFGHR */
#define GPIO_CFGHR_MODE_Pos(n)                  (0U + ((n) * 4U))
#define GPIO_CFGHR_MODE_Msk(n)                  (0x3U << GPIO_CFGHR_MODE_Pos(n))
#define GPIO_CFGHR_CNF_Pos(n)                   (2U + ((n) * 4U))
#define GPIO_CFGHR_CNF_Msk(n)                   (0x3U << GPIO_CFGHR_CNF_Pos(n))

/* GPIO_INDR */
#define GPIO_INDR_IDR_Pos(n)                    (0U + ((n) * 1U))
#define GPIO_INDR_IDR_Msk(n)                    (0x1U << GPIO_INDR_IDR_Pos(n))

/* GPIO_OUTDR */
#define GPIO_OUTDR_ODR_Pos(n)                   (0U + ((n) * 1U))
#define GPIO_OUTDR_ODR_Msk(n)                   (0x1U << GPIO_OUTDR_ODR_Pos(n))

/* GPIO_BSHR */
#define GPIO_BSHR_BS_Pos(n)                     (0U + ((n) * 1U))
#define GPIO_BSHR_BS_Msk(n)                     (0x1U << GPIO_BSHR_BS_Pos(n))
#define GPIO_BSHR_BR_Pos(n)                     (16U + ((n) * 1U))
#define GPIO_BSHR_BR_Msk(n)                     (0x1U << GPIO_BSHR_BR_Pos(n))

/* GPIO_BCR */
#define GPIO_BCR_BR_Pos(n)                      (0U + ((n) * 1U))
#define GPIO_BCR_BR_Msk(n)                      (0x1U << GPIO_BCR_BR_Pos(n))

/* GPIO_LCKR */
#define GPIO_LCKR_LCK_Pos(n)                    (0U + ((n) * 1U))
#define GPIO_LCKR_LCK_Msk(n)                    (0x1U << GPIO_LCKR_LCK_Pos(n))
#define GPIO_LCKR_LCKK_Pos                      16U
#define GPIO_LCKR_LCKK_Msk                      (0x1U << GPIO_LCKR_LCKK_Pos)
#define GPIO_LCKR_LCKK                          GPIO_LCKR_LCKK_Msk

/*===========================================================================*/
/* I2C (v3) fields.                                                          */
/*===========================================================================*/

/* I2C_CTLR1 */
#define I2C_CTLR1_PE_Pos                        0U
#define I2C_CTLR1_PE_Msk                        (0x1U << I2C_CTLR1_PE_Pos)
#define I2C_CTLR1_PE                            I2C_CTLR1_PE_Msk
#define I2C_CTLR1_SMBUS_Pos                     1U
#define I2C_CTLR1_SMBUS_Msk                     (0x1U << I2C_CTLR1_SMBUS_Pos)
#define I2C_CTLR1_SMBUS                         I2C_CTLR1_SMBUS_Msk
#define I2C_CTLR1_SMBTYPE_Pos                   3U
#define I2C_CTLR1_SMBTYPE_Msk                   (0x1U << I2C_CTLR1_SMBTYPE_Pos)
#define I2C_CTLR1_SMBTYPE                       I2C_CTLR1_SMBTYPE_Msk
#define I2C_CTLR1_ENARP_Pos                     4U
#define I2C_CTLR1_ENARP_Msk                     (0x1U << I2C_CTLR1_ENARP_Pos)
#define I2C_CTLR1_ENARP                         I2C_CTLR1_ENARP_Msk
#define I2C_CTLR1_ENPEC_Pos                     5U
#define I2C_CTLR1_ENPEC_Msk                     (0x1U << I2C_CTLR1_ENPEC_Pos)
#define I2C_CTLR1_ENPEC                         I2C_CTLR1_ENPEC_Msk
#define I2C_CTLR1_ENGC_Pos                      6U
#define I2C_CTLR1_ENGC_Msk                      (0x1U << I2C_CTLR1_ENGC_Pos)
#define I2C_CTLR1_ENGC                          I2C_CTLR1_ENGC_Msk
#define I2C_CTLR1_NOSTRETCH_Pos                 7U
#define I2C_CTLR1_NOSTRETCH_Msk                 (0x1U << I2C_CTLR1_NOSTRETCH_Pos)
#define I2C_CTLR1_NOSTRETCH                     I2C_CTLR1_NOSTRETCH_Msk
#define I2C_CTLR1_START_Pos                     8U
#define I2C_CTLR1_START_Msk                     (0x1U << I2C_CTLR1_START_Pos)
#define I2C_CTLR1_START                         I2C_CTLR1_START_Msk
#define I2C_CTLR1_STOP_Pos                      9U
#define I2C_CTLR1_STOP_Msk                      (0x1U << I2C_CTLR1_STOP_Pos)
#define I2C_CTLR1_STOP                          I2C_CTLR1_STOP_Msk
#define I2C_CTLR1_ACK_Pos                       10U
#define I2C_CTLR1_ACK_Msk                       (0x1U << I2C_CTLR1_ACK_Pos)
#define I2C_CTLR1_ACK                           I2C_CTLR1_ACK_Msk
#define I2C_CTLR1_POS_Pos                       11U
#define I2C_CTLR1_POS_Msk                       (0x1U << I2C_CTLR1_POS_Pos)
#define I2C_CTLR1_POS                           I2C_CTLR1_POS_Msk
#define I2C_CTLR1_PEC_Pos                       12U
#define I2C_CTLR1_PEC_Msk                       (0x1U << I2C_CTLR1_PEC_Pos)
#define I2C_CTLR1_PEC                           I2C_CTLR1_PEC_Msk
#define I2C_CTLR1_ALERT_Pos                     13U
#define I2C_CTLR1_ALERT_Msk                     (0x1U << I2C_CTLR1_ALERT_Pos)
#define I2C_CTLR1_ALERT                         I2C_CTLR1_ALERT_Msk
#define I2C_CTLR1_SWRST_Pos                     15U
#define I2C_CTLR1_SWRST_Msk                     (0x1U << I2C_CTLR1_SWRST_Pos)
#define I2C_CTLR1_SWRST                         I2C_CTLR1_SWRST_Msk

/* I2C_CTLR2 */
#define I2C_CTLR2_FREQ_Pos                      0U
#define I2C_CTLR2_FREQ_Msk                      (0x3FU << I2C_CTLR2_FREQ_Pos)
#define I2C_CTLR2_FREQ                          I2C_CTLR2_FREQ_Msk
#define I2C_CTLR2_ITERREN_Pos                   8U
#define I2C_CTLR2_ITERREN_Msk                   (0x1U << I2C_CTLR2_ITERREN_Pos)
#define I2C_CTLR2_ITERREN                       I2C_CTLR2_ITERREN_Msk
#define I2C_CTLR2_ITEVTEN_Pos                   9U
#define I2C_CTLR2_ITEVTEN_Msk                   (0x1U << I2C_CTLR2_ITEVTEN_Pos)
#define I2C_CTLR2_ITEVTEN                       I2C_CTLR2_ITEVTEN_Msk
#define I2C_CTLR2_ITBUFEN_Pos                   10U
#define I2C_CTLR2_ITBUFEN_Msk                   (0x1U << I2C_CTLR2_ITBUFEN_Pos)
#define I2C_CTLR2_ITBUFEN                       I2C_CTLR2_ITBUFEN_Msk
#define I2C_CTLR2_DMAEN_Pos                     11U
#define I2C_CTLR2_DMAEN_Msk                     (0x1U << I2C_CTLR2_DMAEN_Pos)
#define I2C_CTLR2_DMAEN                         I2C_CTLR2_DMAEN_Msk
#define I2C_CTLR2_LAST_Pos                      12U
#define I2C_CTLR2_LAST_Msk                      (0x1U << I2C_CTLR2_LAST_Pos)
#define I2C_CTLR2_LAST                          I2C_CTLR2_LAST_Msk

/* I2C_OADDR1 */
#define I2C_OADDR1_ADD0_Pos                     0U
#define I2C_OADDR1_ADD0_Msk                     (0x1U << I2C_OADDR1_ADD0_Pos)
#define I2C_OADDR1_ADD0                         I2C_OADDR1_ADD0_Msk
#define I2C_OADDR1_ADD7_1_Pos                   1U
#define I2C_OADDR1_ADD7_1_Msk                   (0x7FU << I2C_OADDR1_ADD7_1_Pos)
#define I2C_OADDR1_ADD7_1                       I2C_OADDR1_ADD7_1_Msk
#define I2C_OADDR1_ADD9_8_Pos                   8U
#define I2C_OADDR1_ADD9_8_Msk                   (0x3U << I2C_OADDR1_ADD9_8_Pos)
#define I2C_OADDR1_ADD9_8                       I2C_OADDR1_ADD9_8_Msk
#define I2C_OADDR1_MUST1_Pos                    14U
#define I2C_OADDR1_MUST1_Msk                    (0x1U << I2C_OADDR1_MUST1_Pos)
#define I2C_OADDR1_MUST1                        I2C_OADDR1_MUST1_Msk
#define I2C_OADDR1_ADDMODE_Pos                  15U
#define I2C_OADDR1_ADDMODE_Msk                  (0x1U << I2C_OADDR1_ADDMODE_Pos)
#define I2C_OADDR1_ADDMODE                      I2C_OADDR1_ADDMODE_Msk

/* I2C_OADDR2 */
#define I2C_OADDR2_ENDUAL_Pos                   0U
#define I2C_OADDR2_ENDUAL_Msk                   (0x1U << I2C_OADDR2_ENDUAL_Pos)
#define I2C_OADDR2_ENDUAL                       I2C_OADDR2_ENDUAL_Msk
#define I2C_OADDR2_ADD2_Pos                     1U
#define I2C_OADDR2_ADD2_Msk                     (0x7FU << I2C_OADDR2_ADD2_Pos)
#define I2C_OADDR2_ADD2                         I2C_OADDR2_ADD2_Msk

/* I2C_DATAR */
#define I2C_DATAR_DATAR_Pos                     0U
#define I2C_DATAR_DATAR_Msk                     (0xFFU << I2C_DATAR_DATAR_Pos)
#define I2C_DATAR_DATAR                         I2C_DATAR_DATAR_Msk

/* I2C_STAR1 */
#define I2C_STAR1_SB_Pos                        0U
#define I2C_STAR1_SB_Msk                        (0x1U << I2C_STAR1_SB_Pos)
#define I2C_STAR1_SB                            I2C_STAR1_SB_Msk
#define I2C_STAR1_ADDR_Pos                      1U
#define I2C_STAR1_ADDR_Msk                      (0x1U << I2C_STAR1_ADDR_Pos)
#define I2C_STAR1_ADDR                          I2C_STAR1_ADDR_Msk
#define I2C_STAR1_BTF_Pos                       2U
#define I2C_STAR1_BTF_Msk                       (0x1U << I2C_STAR1_BTF_Pos)
#define I2C_STAR1_BTF                           I2C_STAR1_BTF_Msk
#define I2C_STAR1_ADD10_Pos                     3U
#define I2C_STAR1_ADD10_Msk                     (0x1U << I2C_STAR1_ADD10_Pos)
#define I2C_STAR1_ADD10                         I2C_STAR1_ADD10_Msk
#define I2C_STAR1_STOPF_Pos                     4U
#define I2C_STAR1_STOPF_Msk                     (0x1U << I2C_STAR1_STOPF_Pos)
#define I2C_STAR1_STOPF                         I2C_STAR1_STOPF_Msk
#define I2C_STAR1_RxNE_Pos                      6U
#define I2C_STAR1_RxNE_Msk                      (0x1U << I2C_STAR1_RxNE_Pos)
#define I2C_STAR1_RxNE                          I2C_STAR1_RxNE_Msk
#define I2C_STAR1_TxE_Pos                       7U
#define I2C_STAR1_TxE_Msk                       (0x1U << I2C_STAR1_TxE_Pos)
#define I2C_STAR1_TxE                           I2C_STAR1_TxE_Msk
#define I2C_STAR1_BERR_Pos                      8U
#define I2C_STAR1_BERR_Msk                      (0x1U << I2C_STAR1_BERR_Pos)
#define I2C_STAR1_BERR                          I2C_STAR1_BERR_Msk
#define I2C_STAR1_ARLO_Pos                      9U
#define I2C_STAR1_ARLO_Msk                      (0x1U << I2C_STAR1_ARLO_Pos)
#define I2C_STAR1_ARLO                          I2C_STAR1_ARLO_Msk
#define I2C_STAR1_AF_Pos                        10U
#define I2C_STAR1_AF_Msk                        (0x1U << I2C_STAR1_AF_Pos)
#define I2C_STAR1_AF                            I2C_STAR1_AF_Msk
#define I2C_STAR1_OVR_Pos                       11U
#define I2C_STAR1_OVR_Msk                       (0x1U << I2C_STAR1_OVR_Pos)
#define I2C_STAR1_OVR                           I2C_STAR1_OVR_Msk
#define I2C_STAR1_PECERR_Pos                    12U
#define I2C_STAR1_PECERR_Msk                    (0x1U << I2C_STAR1_PECERR_Pos)
#define I2C_STAR1_PECERR                        I2C_STAR1_PECERR_Msk
#define I2C_STAR1_TIMEOUT_Pos                   14U
#define I2C_STAR1_TIMEOUT_Msk                   (0x1U << I2C_STAR1_TIMEOUT_Pos)
#define I2C_STAR1_TIMEOUT                       I2C_STAR1_TIMEOUT_Msk
#define I2C_STAR1_SMBALERT_Pos                  15U
#define I2C_STAR1_SMBALERT_Msk                  (0x1U << I2C_STAR1_SMBALERT_Pos)
#define I2C_STAR1_SMBALERT                      I2C_STAR1_SMBALERT_Msk

/* I2C_STAR2 */
#define I2C_STAR2_MSL_Pos                       0U
#define I2C_STAR2_MSL_Msk                       (0x1U << I2C_STAR2_MSL_Pos)
#define I2C_STAR2_MSL                           I2C_STAR2_MSL_Msk
#define I2C_STAR2_BUSY_Pos                      1U
#define I2C_STAR2_BUSY_Msk                      (0x1U << I2C_STAR2_BUSY_Pos)
#define I2C_STAR2_BUSY                          I2C_STAR2_BUSY_Msk
#define I2C_STAR2_TRA_Pos                       2U
#define I2C_STAR2_TRA_Msk                       (0x1U << I2C_STAR2_TRA_Pos)
#define I2C_STAR2_TRA                           I2C_STAR2_TRA_Msk
#define I2C_STAR2_GENCALL_Pos                   4U
#define I2C_STAR2_GENCALL_Msk                   (0x1U << I2C_STAR2_GENCALL_Pos)
#define I2C_STAR2_GENCALL                       I2C_STAR2_GENCALL_Msk
#define I2C_STAR2_SMBDEFAULT_Pos                5U
#define I2C_STAR2_SMBDEFAULT_Msk                (0x1U << I2C_STAR2_SMBDEFAULT_Pos)
#define I2C_STAR2_SMBDEFAULT                    I2C_STAR2_SMBDEFAULT_Msk
#define I2C_STAR2_SMBHOST_Pos                   6U
#define I2C_STAR2_SMBHOST_Msk                   (0x1U << I2C_STAR2_SMBHOST_Pos)
#define I2C_STAR2_SMBHOST                       I2C_STAR2_SMBHOST_Msk
#define I2C_STAR2_DUALF_Pos                     7U
#define I2C_STAR2_DUALF_Msk                     (0x1U << I2C_STAR2_DUALF_Pos)
#define I2C_STAR2_DUALF                         I2C_STAR2_DUALF_Msk
#define I2C_STAR2_PEC_Pos                       8U
#define I2C_STAR2_PEC_Msk                       (0xFFU << I2C_STAR2_PEC_Pos)
#define I2C_STAR2_PEC                           I2C_STAR2_PEC_Msk

/* I2C_CKCFGR */
#define I2C_CKCFGR_CCR_Pos                      0U
#define I2C_CKCFGR_CCR_Msk                      (0xFFFU << I2C_CKCFGR_CCR_Pos)
#define I2C_CKCFGR_CCR                          I2C_CKCFGR_CCR_Msk
#define I2C_CKCFGR_DUTY_Pos                     14U
#define I2C_CKCFGR_DUTY_Msk                     (0x1U << I2C_CKCFGR_DUTY_Pos)
#define I2C_CKCFGR_DUTY                         I2C_CKCFGR_DUTY_Msk
#define I2C_CKCFGR_F_S_Pos                      15U
#define I2C_CKCFGR_F_S_Msk                      (0x1U << I2C_CKCFGR_F_S_Pos)
#define I2C_CKCFGR_F_S                          I2C_CKCFGR_F_S_Msk

/* I2C_RTR */
#define I2C_RTR_TRISE_Pos                       0U
#define I2C_RTR_TRISE_Msk                       (0x3FU << I2C_RTR_TRISE_Pos)
#define I2C_RTR_TRISE                           I2C_RTR_TRISE_Msk

/*===========================================================================*/
/* IWDG (v00x) fields.                                                       */
/*===========================================================================*/

/* IWDG_CTLR */
#define IWDG_CTLR_KEY_Pos                       0U
#define IWDG_CTLR_KEY_Msk                       (0xFFFFU << IWDG_CTLR_KEY_Pos)
#define IWDG_CTLR_KEY                           IWDG_CTLR_KEY_Msk

/* IWDG_PSCR */
#define IWDG_PSCR_PR_Pos                        0U
#define IWDG_PSCR_PR_Msk                        (0x7U << IWDG_PSCR_PR_Pos)
#define IWDG_PSCR_PR                            IWDG_PSCR_PR_Msk

/* IWDG_RLDR */
#define IWDG_RLDR_RL_Pos                        0U
#define IWDG_RLDR_RL_Msk                        (0xFFFU << IWDG_RLDR_RL_Pos)
#define IWDG_RLDR_RL                            IWDG_RLDR_RL_Msk

/* IWDG_STATR */
#define IWDG_STATR_PVU_Pos                      0U
#define IWDG_STATR_PVU_Msk                      (0x1U << IWDG_STATR_PVU_Pos)
#define IWDG_STATR_PVU                          IWDG_STATR_PVU_Msk
#define IWDG_STATR_RVU_Pos                      1U
#define IWDG_STATR_RVU_Msk                      (0x1U << IWDG_STATR_RVU_Pos)
#define IWDG_STATR_RVU                          IWDG_STATR_RVU_Msk

/*===========================================================================*/
/* OPA (v3) fields.                                                          */
/*===========================================================================*/

/* OPA_CTLR */
#define OPA_CTLR_EN1_Pos                        0U
#define OPA_CTLR_EN1_Msk                        (0x1U << OPA_CTLR_EN1_Pos)
#define OPA_CTLR_EN1                            OPA_CTLR_EN1_Msk
#define OPA_CTLR_MODE1_Pos                      1U
#define OPA_CTLR_MODE1_Msk                      (0x1U << OPA_CTLR_MODE1_Pos)
#define OPA_CTLR_MODE1                          OPA_CTLR_MODE1_Msk
#define OPA_CTLR_NSEL1_Pos                      2U
#define OPA_CTLR_NSEL1_Msk                      (0x1U << OPA_CTLR_NSEL1_Pos)
#define OPA_CTLR_NSEL1                          OPA_CTLR_NSEL1_Msk
#define OPA_CTLR_PSEL1_Pos                      3U
#define OPA_CTLR_PSEL1_Msk                      (0x1U << OPA_CTLR_PSEL1_Pos)
#define OPA_CTLR_PSEL1                          OPA_CTLR_PSEL1_Msk
#define OPA_CTLR_EN2_Pos                        4U
#define OPA_CTLR_EN2_Msk                        (0x1U << OPA_CTLR_EN2_Pos)
#define OPA_CTLR_EN2                            OPA_CTLR_EN2_Msk
#define OPA_CTLR_MODE2_Pos                      5U
#define OPA_CTLR_MODE2_Msk                      (0x1U << OPA_CTLR_MODE2_Pos)
#define OPA_CTLR_MODE2                          OPA_CTLR_MODE2_Msk
#define OPA_CTLR_NSEL2_Pos                      6U
#define OPA_CTLR_NSEL2_Msk                      (0x1U << OPA_CTLR_NSEL2_Pos)
#define OPA_CTLR_NSEL2                          OPA_CTLR_NSEL2_Msk
#define OPA_CTLR_PSEL2_Pos                      7U
#define OPA_CTLR_PSEL2_Msk                      (0x1U << OPA_CTLR_PSEL2_Pos)
#define OPA_CTLR_PSEL2                          OPA_CTLR_PSEL2_Msk
#define OPA_CTLR_EN3_Pos                        8U
#define OPA_CTLR_EN3_Msk                        (0x1U << OPA_CTLR_EN3_Pos)
#define OPA_CTLR_EN3                            OPA_CTLR_EN3_Msk
#define OPA_CTLR_MODE3_Pos                      9U
#define OPA_CTLR_MODE3_Msk                      (0x1U << OPA_CTLR_MODE3_Pos)
#define OPA_CTLR_MODE3                          OPA_CTLR_MODE3_Msk
#define OPA_CTLR_NSEL3_Pos                      10U
#define OPA_CTLR_NSEL3_Msk                      (0x1U << OPA_CTLR_NSEL3_Pos)
#define OPA_CTLR_NSEL3                          OPA_CTLR_NSEL3_Msk
#define OPA_CTLR_PSEL3_Pos                      11U
#define OPA_CTLR_PSEL3_Msk                      (0x1U << OPA_CTLR_PSEL3_Pos)
#define OPA_CTLR_PSEL3                          OPA_CTLR_PSEL3_Msk
#define OPA_CTLR_EN4_Pos                        12U
#define OPA_CTLR_EN4_Msk                        (0x1U << OPA_CTLR_EN4_Pos)
#define OPA_CTLR_EN4                            OPA_CTLR_EN4_Msk
#define OPA_CTLR_MODE4_Pos                      13U
#define OPA_CTLR_MODE4_Msk                      (0x1U << OPA_CTLR_MODE4_Pos)
#define OPA_CTLR_MODE4                          OPA_CTLR_MODE4_Msk
#define OPA_CTLR_NSEL4_Pos                      14U
#define OPA_CTLR_NSEL4_Msk                      (0x1U << OPA_CTLR_NSEL4_Pos)
#define OPA_CTLR_NSEL4                          OPA_CTLR_NSEL4_Msk
#define OPA_CTLR_PSEL4_Pos                      15U
#define OPA_CTLR_PSEL4_Msk                      (0x1U << OPA_CTLR_PSEL4_Pos)
#define OPA_CTLR_PSEL4                          OPA_CTLR_PSEL4_Msk

/* OPA_CTR2 */
#define OPA_CTR2_HSMD1_Pos                      0U
#define OPA_CTR2_HSMD1_Msk                      (0x1U << OPA_CTR2_HSMD1_Pos)
#define OPA_CTR2_HSMD1                          OPA_CTR2_HSMD1_Msk
#define OPA_CTR2_HSMD2_Pos                      1U
#define OPA_CTR2_HSMD2_Msk                      (0x1U << OPA_CTR2_HSMD2_Pos)
#define OPA_CTR2_HSMD2                          OPA_CTR2_HSMD2_Msk
#define OPA_CTR2_HSMD3_Pos                      2U
#define OPA_CTR2_HSMD3_Msk                      (0x1U << OPA_CTR2_HSMD3_Pos)
#define OPA_CTR2_HSMD3                          OPA_CTR2_HSMD3_Msk
#define OPA_CTR2_HSMD4_Pos                      3U
#define OPA_CTR2_HSMD4_Msk                      (0x1U << OPA_CTR2_HSMD4_Pos)
#define OPA_CTR2_HSMD4                          OPA_CTR2_HSMD4_Msk

/*===========================================================================*/
/* PWR (v3) fields.                                                          */
/*===========================================================================*/

/* PWR_CTLR */
#define PWR_CTLR_LPDS_Pos                       0U
#define PWR_CTLR_LPDS_Msk                       (0x1U << PWR_CTLR_LPDS_Pos)
#define PWR_CTLR_LPDS                           PWR_CTLR_LPDS_Msk
#define PWR_CTLR_PDDS_Pos                       1U
#define PWR_CTLR_PDDS_Msk                       (0x1U << PWR_CTLR_PDDS_Pos)
#define PWR_CTLR_PDDS                           PWR_CTLR_PDDS_Msk
#define PWR_CTLR_CWUF_Pos                       2U
#define PWR_CTLR_CWUF_Msk                       (0x1U << PWR_CTLR_CWUF_Pos)
#define PWR_CTLR_CWUF                           PWR_CTLR_CWUF_Msk
#define PWR_CTLR_CSBF_Pos                       3U
#define PWR_CTLR_CSBF_Msk                       (0x1U << PWR_CTLR_CSBF_Pos)
#define PWR_CTLR_CSBF                           PWR_CTLR_CSBF_Msk
#define PWR_CTLR_PVDE_Pos                       4U
#define PWR_CTLR_PVDE_Msk                       (0x1U << PWR_CTLR_PVDE_Pos)
#define PWR_CTLR_PVDE                           PWR_CTLR_PVDE_Msk
#define PWR_CTLR_PLS_Pos                        5U
#define PWR_CTLR_PLS_Msk                        (0x7U << PWR_CTLR_PLS_Pos)
#define PWR_CTLR_PLS                            PWR_CTLR_PLS_Msk
#define PWR_CTLR_DBP_Pos                        8U
#define PWR_CTLR_DBP_Msk                        (0x1U << PWR_CTLR_DBP_Pos)
#define PWR_CTLR_DBP                            PWR_CTLR_DBP_Msk
#define PWR_CTLR_R2KSTY_Pos                     16U
#define PWR_CTLR_R2KSTY_Msk                     (0x1U << PWR_CTLR_R2KSTY_Pos)
#define PWR_CTLR_R2KSTY                         PWR_CTLR_R2KSTY_Msk
#define PWR_CTLR_R30KSTY_Pos                    17U
#define PWR_CTLR_R30KSTY_Msk                    (0x1U << PWR_CTLR_R30KSTY_Pos)
#define PWR_CTLR_R30KSTY                        PWR_CTLR_R30KSTY_Msk
#define PWR_CTLR_R2KVBAT_Pos                    18U
#define PWR_CTLR_R2KVBAT_Msk                    (0x1U << PWR_CTLR_R2KVBAT_Pos)
#define PWR_CTLR_R2KVBAT                        PWR_CTLR_R2KVBAT_Msk
#define PWR_CTLR_R30KVBAT_Pos                   19U
#define PWR_CTLR_R30KVBAT_Msk                   (0x1U << PWR_CTLR_R30KVBAT_Pos)
#define PWR_CTLR_R30KVBAT                       PWR_CTLR_R30KVBAT_Msk
#define PWR_CTLR_RAMLV_Pos                      20U
#define PWR_CTLR_RAMLV_Msk                      (0x1U << PWR_CTLR_RAMLV_Pos)
#define PWR_CTLR_RAMLV                          PWR_CTLR_RAMLV_Msk

/* PWR_CSR */
#define PWR_CSR_WUF_Pos                         0U
#define PWR_CSR_WUF_Msk                         (0x1U << PWR_CSR_WUF_Pos)
#define PWR_CSR_WUF                             PWR_CSR_WUF_Msk
#define PWR_CSR_SBF_Pos                         1U
#define PWR_CSR_SBF_Msk                         (0x1U << PWR_CSR_SBF_Pos)
#define PWR_CSR_SBF                             PWR_CSR_SBF_Msk
#define PWR_CSR_PVDO_Pos                        2U
#define PWR_CSR_PVDO_Msk                        (0x1U << PWR_CSR_PVDO_Pos)
#define PWR_CSR_PVDO                            PWR_CSR_PVDO_Msk
#define PWR_CSR_EWUP_Pos                        8U
#define PWR_CSR_EWUP_Msk                        (0x1U << PWR_CSR_EWUP_Pos)
#define PWR_CSR_EWUP                            PWR_CSR_EWUP_Msk

/*===========================================================================*/
/* RCC (v3) fields.                                                          */
/*===========================================================================*/

/* RCC_CTLR */
#define RCC_CTLR_HSION_Pos                      0U
#define RCC_CTLR_HSION_Msk                      (0x1U << RCC_CTLR_HSION_Pos)
#define RCC_CTLR_HSION                          RCC_CTLR_HSION_Msk
#define RCC_CTLR_HSIRDY_Pos                     1U
#define RCC_CTLR_HSIRDY_Msk                     (0x1U << RCC_CTLR_HSIRDY_Pos)
#define RCC_CTLR_HSIRDY                         RCC_CTLR_HSIRDY_Msk
#define RCC_CTLR_HSITRIM_Pos                    3U
#define RCC_CTLR_HSITRIM_Msk                    (0x1FU << RCC_CTLR_HSITRIM_Pos)
#define RCC_CTLR_HSITRIM                        RCC_CTLR_HSITRIM_Msk
#define RCC_CTLR_HSICAL_Pos                     8U
#define RCC_CTLR_HSICAL_Msk                     (0xFFU << RCC_CTLR_HSICAL_Pos)
#define RCC_CTLR_HSICAL                         RCC_CTLR_HSICAL_Msk
#define RCC_CTLR_HSEON_Pos                      16U
#define RCC_CTLR_HSEON_Msk                      (0x1U << RCC_CTLR_HSEON_Pos)
#define RCC_CTLR_HSEON                          RCC_CTLR_HSEON_Msk
#define RCC_CTLR_HSERDY_Pos                     17U
#define RCC_CTLR_HSERDY_Msk                     (0x1U << RCC_CTLR_HSERDY_Pos)
#define RCC_CTLR_HSERDY                         RCC_CTLR_HSERDY_Msk
#define RCC_CTLR_HSEBYP_Pos                     18U
#define RCC_CTLR_HSEBYP_Msk                     (0x1U << RCC_CTLR_HSEBYP_Pos)
#define RCC_CTLR_HSEBYP                         RCC_CTLR_HSEBYP_Msk
#define RCC_CTLR_CSSON_Pos                      19U
#define RCC_CTLR_CSSON_Msk                      (0x1U << RCC_CTLR_CSSON_Pos)
#define RCC_CTLR_CSSON                          RCC_CTLR_CSSON_Msk
#define RCC_CTLR_PLLON_Pos                      24U
#define RCC_CTLR_PLLON_Msk                      (0x1U << RCC_CTLR_PLLON_Pos)
#define RCC_CTLR_PLLON                          RCC_CTLR_PLLON_Msk
#define RCC_CTLR_PLLRDY_Pos                     25U
#define RCC_CTLR_PLLRDY_Msk                     (0x1U << RCC_CTLR_PLLRDY_Pos)
#define RCC_CTLR_PLLRDY                         RCC_CTLR_PLLRDY_Msk
#define RCC_CTLR_PLL2ON_Pos                     26U
#define RCC_CTLR_PLL2ON_Msk                     (0x1U << RCC_CTLR_PLL2ON_Pos)
#define RCC_CTLR_PLL2ON                         RCC_CTLR_PLL2ON_Msk
#define RCC_CTLR_PLL2RDY_Pos                    27U
#define RCC_CTLR_PLL2RDY_Msk                    (0x1U << RCC_CTLR_PLL2RDY_Pos)
#define RCC_CTLR_PLL2RDY                        RCC_CTLR_PLL2RDY_Msk
#define RCC_CTLR_PLL3ON_Pos                     28U
#define RCC_CTLR_PLL3ON_Msk                     (0x1U << RCC_CTLR_PLL3ON_Pos)
#define RCC_CTLR_PLL3ON                         RCC_CTLR_PLL3ON_Msk
#define RCC_CTLR_PLL3RDY_Pos                    29U
#define RCC_CTLR_PLL3RDY_Msk                    (0x1U << RCC_CTLR_PLL3RDY_Pos)
#define RCC_CTLR_PLL3RDY                        RCC_CTLR_PLL3RDY_Msk

/* RCC_CFGR0 */
#define RCC_CFGR0_SW_Pos                        0U
#define RCC_CFGR0_SW_Msk                        (0x3U << RCC_CFGR0_SW_Pos)
#define RCC_CFGR0_SW                            RCC_CFGR0_SW_Msk
#define RCC_CFGR0_SW_HSI                        (0U << RCC_CFGR0_SW_Pos)
#define RCC_CFGR0_SW_HSE                        (1U << RCC_CFGR0_SW_Pos)
#define RCC_CFGR0_SW_PLL                        (2U << RCC_CFGR0_SW_Pos)
#define RCC_CFGR0_SWS_Pos                       2U
#define RCC_CFGR0_SWS_Msk                       (0x3U << RCC_CFGR0_SWS_Pos)
#define RCC_CFGR0_SWS                           RCC_CFGR0_SWS_Msk
#define RCC_CFGR0_SWS_HSI                       (0U << RCC_CFGR0_SWS_Pos)
#define RCC_CFGR0_SWS_HSE                       (1U << RCC_CFGR0_SWS_Pos)
#define RCC_CFGR0_SWS_PLL                       (2U << RCC_CFGR0_SWS_Pos)
#define RCC_CFGR0_HPRE_Pos                      4U
#define RCC_CFGR0_HPRE_Msk                      (0xFU << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE                          RCC_CFGR0_HPRE_Msk
#define RCC_CFGR0_HPRE_DIV1                     (0U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV2                     (8U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV4                     (9U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV8                     (10U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV16                    (11U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV64                    (12U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV128                   (13U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV256                   (14U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_HPRE_DIV512                   (15U << RCC_CFGR0_HPRE_Pos)
#define RCC_CFGR0_PPRE1_Pos                     8U
#define RCC_CFGR0_PPRE1_Msk                     (0x7U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE1                         RCC_CFGR0_PPRE1_Msk
#define RCC_CFGR0_PPRE1_DIV1                    (0U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE1_DIV2                    (4U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE1_DIV4                    (5U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE1_DIV8                    (6U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE1_DIV16                   (7U << RCC_CFGR0_PPRE1_Pos)
#define RCC_CFGR0_PPRE2_Pos                     11U
#define RCC_CFGR0_PPRE2_Msk                     (0x7U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_PPRE2                         RCC_CFGR0_PPRE2_Msk
#define RCC_CFGR0_PPRE2_DIV1                    (0U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_PPRE2_DIV2                    (4U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_PPRE2_DIV4                    (5U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_PPRE2_DIV8                    (6U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_PPRE2_DIV16                   (7U << RCC_CFGR0_PPRE2_Pos)
#define RCC_CFGR0_ADCPRE_Pos                    14U
#define RCC_CFGR0_ADCPRE_Msk                    (0x3U << RCC_CFGR0_ADCPRE_Pos)
#define RCC_CFGR0_ADCPRE                        RCC_CFGR0_ADCPRE_Msk
#define RCC_CFGR0_ADCPRE_DIV2                   (0U << RCC_CFGR0_ADCPRE_Pos)
#define RCC_CFGR0_ADCPRE_DIV4                   (1U << RCC_CFGR0_ADCPRE_Pos)
#define RCC_CFGR0_ADCPRE_DIV6                   (2U << RCC_CFGR0_ADCPRE_Pos)
#define RCC_CFGR0_ADCPRE_DIV8                   (3U << RCC_CFGR0_ADCPRE_Pos)
#define RCC_CFGR0_PLLSRC_Pos                    16U
#define RCC_CFGR0_PLLSRC_Msk                    (0x1U << RCC_CFGR0_PLLSRC_Pos)
#define RCC_CFGR0_PLLSRC                        RCC_CFGR0_PLLSRC_Msk
#define RCC_CFGR0_PLLXTPRE_Pos                  17U
#define RCC_CFGR0_PLLXTPRE_Msk                  (0x1U << RCC_CFGR0_PLLXTPRE_Pos)
#define RCC_CFGR0_PLLXTPRE                      RCC_CFGR0_PLLXTPRE_Msk
#define RCC_CFGR0_PLLMUL_Pos                    18U
#define RCC_CFGR0_PLLMUL_Msk                    (0xFU << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL                        RCC_CFGR0_PLLMUL_Msk
#define RCC_CFGR0_PLLMUL_MUL2                   (0U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL3                   (1U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL4                   (2U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL5                   (3U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL6                   (4U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL7                   (5U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL8                   (6U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL9                   (7U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL10                  (8U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL11                  (9U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL12                  (10U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL13                  (11U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL14                  (12U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL15                  (13U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL16                  (14U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_PLLMUL_MUL18                  (15U << RCC_CFGR0_PLLMUL_Pos)
#define RCC_CFGR0_USBPRE_Pos                    22U
#define RCC_CFGR0_USBPRE_Msk                    (0x3U << RCC_CFGR0_USBPRE_Pos)
#define RCC_CFGR0_USBPRE                        RCC_CFGR0_USBPRE_Msk
#define RCC_CFGR0_USBPRE_DIV1                   (0U << RCC_CFGR0_USBPRE_Pos)
#define RCC_CFGR0_USBPRE_DIV2                   (1U << RCC_CFGR0_USBPRE_Pos)
#define RCC_CFGR0_USBPRE_DIV3                   (2U << RCC_CFGR0_USBPRE_Pos)
#define RCC_CFGR0_USBPRE_DIV5                   (3U << RCC_CFGR0_USBPRE_Pos)
#define RCC_CFGR0_MCO_Pos                       24U
#define RCC_CFGR0_MCO_Msk                       (0xFU << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO                           RCC_CFGR0_MCO_Msk
#define RCC_CFGR0_MCO_NO_CLK                    (0U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_SYSCLK                    (4U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_HSI                       (5U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_HSE                       (6U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_PLL_DIV2                  (7U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_PLL2                      (8U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_PLL3_DIV2                 (9U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_XT1                       (10U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_MCO_PLL3                      (11U << RCC_CFGR0_MCO_Pos)
#define RCC_CFGR0_ETHPRE_Pos                    28U
#define RCC_CFGR0_ETHPRE_Msk                    (0x1U << RCC_CFGR0_ETHPRE_Pos)
#define RCC_CFGR0_ETHPRE                        RCC_CFGR0_ETHPRE_Msk
#define RCC_CFGR0_ETHPRE_DIV1                   (0U << RCC_CFGR0_ETHPRE_Pos)
#define RCC_CFGR0_ETHPRE_DIV2                   (1U << RCC_CFGR0_ETHPRE_Pos)
#define RCC_CFGR0_ADC_CLK_ADJ_Pos               31U
#define RCC_CFGR0_ADC_CLK_ADJ_Msk               (0x1U << RCC_CFGR0_ADC_CLK_ADJ_Pos)
#define RCC_CFGR0_ADC_CLK_ADJ                   RCC_CFGR0_ADC_CLK_ADJ_Msk

/* RCC_INTR */
#define RCC_INTR_LSIRDYF_Pos                    0U
#define RCC_INTR_LSIRDYF_Msk                    (0x1U << RCC_INTR_LSIRDYF_Pos)
#define RCC_INTR_LSIRDYF                        RCC_INTR_LSIRDYF_Msk
#define RCC_INTR_LSERDYF_Pos                    1U
#define RCC_INTR_LSERDYF_Msk                    (0x1U << RCC_INTR_LSERDYF_Pos)
#define RCC_INTR_LSERDYF                        RCC_INTR_LSERDYF_Msk
#define RCC_INTR_HSIRDYF_Pos                    2U
#define RCC_INTR_HSIRDYF_Msk                    (0x1U << RCC_INTR_HSIRDYF_Pos)
#define RCC_INTR_HSIRDYF                        RCC_INTR_HSIRDYF_Msk
#define RCC_INTR_HSERDYF_Pos                    3U
#define RCC_INTR_HSERDYF_Msk                    (0x1U << RCC_INTR_HSERDYF_Pos)
#define RCC_INTR_HSERDYF                        RCC_INTR_HSERDYF_Msk
#define RCC_INTR_PLLRDYF_Pos                    4U
#define RCC_INTR_PLLRDYF_Msk                    (0x1U << RCC_INTR_PLLRDYF_Pos)
#define RCC_INTR_PLLRDYF                        RCC_INTR_PLLRDYF_Msk
#define RCC_INTR_PLL2RDYF_Pos                   5U
#define RCC_INTR_PLL2RDYF_Msk                   (0x1U << RCC_INTR_PLL2RDYF_Pos)
#define RCC_INTR_PLL2RDYF                       RCC_INTR_PLL2RDYF_Msk
#define RCC_INTR_PLL3RDYF_Pos                   6U
#define RCC_INTR_PLL3RDYF_Msk                   (0x1U << RCC_INTR_PLL3RDYF_Pos)
#define RCC_INTR_PLL3RDYF                       RCC_INTR_PLL3RDYF_Msk
#define RCC_INTR_CSSF_Pos                       7U
#define RCC_INTR_CSSF_Msk                       (0x1U << RCC_INTR_CSSF_Pos)
#define RCC_INTR_CSSF                           RCC_INTR_CSSF_Msk
#define RCC_INTR_LSIRDYIE_Pos                   8U
#define RCC_INTR_LSIRDYIE_Msk                   (0x1U << RCC_INTR_LSIRDYIE_Pos)
#define RCC_INTR_LSIRDYIE                       RCC_INTR_LSIRDYIE_Msk
#define RCC_INTR_LSERDYIE_Pos                   9U
#define RCC_INTR_LSERDYIE_Msk                   (0x1U << RCC_INTR_LSERDYIE_Pos)
#define RCC_INTR_LSERDYIE                       RCC_INTR_LSERDYIE_Msk
#define RCC_INTR_HSIRDYIE_Pos                   10U
#define RCC_INTR_HSIRDYIE_Msk                   (0x1U << RCC_INTR_HSIRDYIE_Pos)
#define RCC_INTR_HSIRDYIE                       RCC_INTR_HSIRDYIE_Msk
#define RCC_INTR_HSERDYIE_Pos                   11U
#define RCC_INTR_HSERDYIE_Msk                   (0x1U << RCC_INTR_HSERDYIE_Pos)
#define RCC_INTR_HSERDYIE                       RCC_INTR_HSERDYIE_Msk
#define RCC_INTR_PLLRDYIE_Pos                   12U
#define RCC_INTR_PLLRDYIE_Msk                   (0x1U << RCC_INTR_PLLRDYIE_Pos)
#define RCC_INTR_PLLRDYIE                       RCC_INTR_PLLRDYIE_Msk
#define RCC_INTR_PLL2RDYIE_Pos                  13U
#define RCC_INTR_PLL2RDYIE_Msk                  (0x1U << RCC_INTR_PLL2RDYIE_Pos)
#define RCC_INTR_PLL2RDYIE                      RCC_INTR_PLL2RDYIE_Msk
#define RCC_INTR_PLL3RDYIE_Pos                  14U
#define RCC_INTR_PLL3RDYIE_Msk                  (0x1U << RCC_INTR_PLL3RDYIE_Pos)
#define RCC_INTR_PLL3RDYIE                      RCC_INTR_PLL3RDYIE_Msk
#define RCC_INTR_LSIRDYC_Pos                    16U
#define RCC_INTR_LSIRDYC_Msk                    (0x1U << RCC_INTR_LSIRDYC_Pos)
#define RCC_INTR_LSIRDYC                        RCC_INTR_LSIRDYC_Msk
#define RCC_INTR_LSERDYC_Pos                    17U
#define RCC_INTR_LSERDYC_Msk                    (0x1U << RCC_INTR_LSERDYC_Pos)
#define RCC_INTR_LSERDYC                        RCC_INTR_LSERDYC_Msk
#define RCC_INTR_HSIRDYC_Pos                    18U
#define RCC_INTR_HSIRDYC_Msk                    (0x1U << RCC_INTR_HSIRDYC_Pos)
#define RCC_INTR_HSIRDYC                        RCC_INTR_HSIRDYC_Msk
#define RCC_INTR_HSERDYC_Pos                    19U
#define RCC_INTR_HSERDYC_Msk                    (0x1U << RCC_INTR_HSERDYC_Pos)
#define RCC_INTR_HSERDYC                        RCC_INTR_HSERDYC_Msk
#define RCC_INTR_PLLRDYC_Pos                    20U
#define RCC_INTR_PLLRDYC_Msk                    (0x1U << RCC_INTR_PLLRDYC_Pos)
#define RCC_INTR_PLLRDYC                        RCC_INTR_PLLRDYC_Msk
#define RCC_INTR_PLL2RDYC_Pos                   21U
#define RCC_INTR_PLL2RDYC_Msk                   (0x1U << RCC_INTR_PLL2RDYC_Pos)
#define RCC_INTR_PLL2RDYC                       RCC_INTR_PLL2RDYC_Msk
#define RCC_INTR_PLL3RDYC_Pos                   22U
#define RCC_INTR_PLL3RDYC_Msk                   (0x1U << RCC_INTR_PLL3RDYC_Pos)
#define RCC_INTR_PLL3RDYC                       RCC_INTR_PLL3RDYC_Msk
#define RCC_INTR_CSSC_Pos                       23U
#define RCC_INTR_CSSC_Msk                       (0x1U << RCC_INTR_CSSC_Pos)
#define RCC_INTR_CSSC                           RCC_INTR_CSSC_Msk

/* RCC_APB2PRSTR */
#define RCC_APB2PRSTR_AFIORST_Pos               0U
#define RCC_APB2PRSTR_AFIORST_Msk               (0x1U << RCC_APB2PRSTR_AFIORST_Pos)
#define RCC_APB2PRSTR_AFIORST                   RCC_APB2PRSTR_AFIORST_Msk
#define RCC_APB2PRSTR_IOPARST_Pos               2U
#define RCC_APB2PRSTR_IOPARST_Msk               (0x1U << RCC_APB2PRSTR_IOPARST_Pos)
#define RCC_APB2PRSTR_IOPARST                   RCC_APB2PRSTR_IOPARST_Msk
#define RCC_APB2PRSTR_IOPBRST_Pos               3U
#define RCC_APB2PRSTR_IOPBRST_Msk               (0x1U << RCC_APB2PRSTR_IOPBRST_Pos)
#define RCC_APB2PRSTR_IOPBRST                   RCC_APB2PRSTR_IOPBRST_Msk
#define RCC_APB2PRSTR_IOPCRST_Pos               4U
#define RCC_APB2PRSTR_IOPCRST_Msk               (0x1U << RCC_APB2PRSTR_IOPCRST_Pos)
#define RCC_APB2PRSTR_IOPCRST                   RCC_APB2PRSTR_IOPCRST_Msk
#define RCC_APB2PRSTR_IOPDRST_Pos               5U
#define RCC_APB2PRSTR_IOPDRST_Msk               (0x1U << RCC_APB2PRSTR_IOPDRST_Pos)
#define RCC_APB2PRSTR_IOPDRST                   RCC_APB2PRSTR_IOPDRST_Msk
#define RCC_APB2PRSTR_IOPERST_Pos               6U
#define RCC_APB2PRSTR_IOPERST_Msk               (0x1U << RCC_APB2PRSTR_IOPERST_Pos)
#define RCC_APB2PRSTR_IOPERST                   RCC_APB2PRSTR_IOPERST_Msk
#define RCC_APB2PRSTR_ADC1RST_Pos               9U
#define RCC_APB2PRSTR_ADC1RST_Msk               (0x1U << RCC_APB2PRSTR_ADC1RST_Pos)
#define RCC_APB2PRSTR_ADC1RST                   RCC_APB2PRSTR_ADC1RST_Msk
#define RCC_APB2PRSTR_ADC2RST_Pos               10U
#define RCC_APB2PRSTR_ADC2RST_Msk               (0x1U << RCC_APB2PRSTR_ADC2RST_Pos)
#define RCC_APB2PRSTR_ADC2RST                   RCC_APB2PRSTR_ADC2RST_Msk
#define RCC_APB2PRSTR_TIM1RST_Pos               11U
#define RCC_APB2PRSTR_TIM1RST_Msk               (0x1U << RCC_APB2PRSTR_TIM1RST_Pos)
#define RCC_APB2PRSTR_TIM1RST                   RCC_APB2PRSTR_TIM1RST_Msk
#define RCC_APB2PRSTR_SPI1RST_Pos               12U
#define RCC_APB2PRSTR_SPI1RST_Msk               (0x1U << RCC_APB2PRSTR_SPI1RST_Pos)
#define RCC_APB2PRSTR_SPI1RST                   RCC_APB2PRSTR_SPI1RST_Msk
#define RCC_APB2PRSTR_TIM8RST_Pos               13U
#define RCC_APB2PRSTR_TIM8RST_Msk               (0x1U << RCC_APB2PRSTR_TIM8RST_Pos)
#define RCC_APB2PRSTR_TIM8RST                   RCC_APB2PRSTR_TIM8RST_Msk
#define RCC_APB2PRSTR_USART1RST_Pos             14U
#define RCC_APB2PRSTR_USART1RST_Msk             (0x1U << RCC_APB2PRSTR_USART1RST_Pos)
#define RCC_APB2PRSTR_USART1RST                 RCC_APB2PRSTR_USART1RST_Msk
#define RCC_APB2PRSTR_TIM9RST_Pos               19U
#define RCC_APB2PRSTR_TIM9RST_Msk               (0x1U << RCC_APB2PRSTR_TIM9RST_Pos)
#define RCC_APB2PRSTR_TIM9RST                   RCC_APB2PRSTR_TIM9RST_Msk
#define RCC_APB2PRSTR_TIM10RST_Pos              20U
#define RCC_APB2PRSTR_TIM10RST_Msk              (0x1U << RCC_APB2PRSTR_TIM10RST_Pos)
#define RCC_APB2PRSTR_TIM10RST                  RCC_APB2PRSTR_TIM10RST_Msk

/* RCC_APB1PRSTR */
#define RCC_APB1PRSTR_TIM2RST_Pos               0U
#define RCC_APB1PRSTR_TIM2RST_Msk               (0x1U << RCC_APB1PRSTR_TIM2RST_Pos)
#define RCC_APB1PRSTR_TIM2RST                   RCC_APB1PRSTR_TIM2RST_Msk
#define RCC_APB1PRSTR_TIM3RST_Pos               1U
#define RCC_APB1PRSTR_TIM3RST_Msk               (0x1U << RCC_APB1PRSTR_TIM3RST_Pos)
#define RCC_APB1PRSTR_TIM3RST                   RCC_APB1PRSTR_TIM3RST_Msk
#define RCC_APB1PRSTR_TIM4RST_Pos               2U
#define RCC_APB1PRSTR_TIM4RST_Msk               (0x1U << RCC_APB1PRSTR_TIM4RST_Pos)
#define RCC_APB1PRSTR_TIM4RST                   RCC_APB1PRSTR_TIM4RST_Msk
#define RCC_APB1PRSTR_TIM5RST_Pos               3U
#define RCC_APB1PRSTR_TIM5RST_Msk               (0x1U << RCC_APB1PRSTR_TIM5RST_Pos)
#define RCC_APB1PRSTR_TIM5RST                   RCC_APB1PRSTR_TIM5RST_Msk
#define RCC_APB1PRSTR_TIM6RST_Pos               4U
#define RCC_APB1PRSTR_TIM6RST_Msk               (0x1U << RCC_APB1PRSTR_TIM6RST_Pos)
#define RCC_APB1PRSTR_TIM6RST                   RCC_APB1PRSTR_TIM6RST_Msk
#define RCC_APB1PRSTR_TIM7RST_Pos               5U
#define RCC_APB1PRSTR_TIM7RST_Msk               (0x1U << RCC_APB1PRSTR_TIM7RST_Pos)
#define RCC_APB1PRSTR_TIM7RST                   RCC_APB1PRSTR_TIM7RST_Msk
#define RCC_APB1PRSTR_USART6RST_Pos             6U
#define RCC_APB1PRSTR_USART6RST_Msk             (0x1U << RCC_APB1PRSTR_USART6RST_Pos)
#define RCC_APB1PRSTR_USART6RST                 RCC_APB1PRSTR_USART6RST_Msk
#define RCC_APB1PRSTR_USART7RST_Pos             7U
#define RCC_APB1PRSTR_USART7RST_Msk             (0x1U << RCC_APB1PRSTR_USART7RST_Pos)
#define RCC_APB1PRSTR_USART7RST                 RCC_APB1PRSTR_USART7RST_Msk
#define RCC_APB1PRSTR_USART8RST_Pos             8U
#define RCC_APB1PRSTR_USART8RST_Msk             (0x1U << RCC_APB1PRSTR_USART8RST_Pos)
#define RCC_APB1PRSTR_USART8RST                 RCC_APB1PRSTR_USART8RST_Msk
#define RCC_APB1PRSTR_WWDGRST_Pos               11U
#define RCC_APB1PRSTR_WWDGRST_Msk               (0x1U << RCC_APB1PRSTR_WWDGRST_Pos)
#define RCC_APB1PRSTR_WWDGRST                   RCC_APB1PRSTR_WWDGRST_Msk
#define RCC_APB1PRSTR_SPI2RST_Pos               14U
#define RCC_APB1PRSTR_SPI2RST_Msk               (0x1U << RCC_APB1PRSTR_SPI2RST_Pos)
#define RCC_APB1PRSTR_SPI2RST                   RCC_APB1PRSTR_SPI2RST_Msk
#define RCC_APB1PRSTR_SPI3RST_Pos               15U
#define RCC_APB1PRSTR_SPI3RST_Msk               (0x1U << RCC_APB1PRSTR_SPI3RST_Pos)
#define RCC_APB1PRSTR_SPI3RST                   RCC_APB1PRSTR_SPI3RST_Msk
#define RCC_APB1PRSTR_USART2RST_Pos             17U
#define RCC_APB1PRSTR_USART2RST_Msk             (0x1U << RCC_APB1PRSTR_USART2RST_Pos)
#define RCC_APB1PRSTR_USART2RST                 RCC_APB1PRSTR_USART2RST_Msk
#define RCC_APB1PRSTR_USART3RST_Pos             18U
#define RCC_APB1PRSTR_USART3RST_Msk             (0x1U << RCC_APB1PRSTR_USART3RST_Pos)
#define RCC_APB1PRSTR_USART3RST                 RCC_APB1PRSTR_USART3RST_Msk
#define RCC_APB1PRSTR_USART4RST_Pos             19U
#define RCC_APB1PRSTR_USART4RST_Msk             (0x1U << RCC_APB1PRSTR_USART4RST_Pos)
#define RCC_APB1PRSTR_USART4RST                 RCC_APB1PRSTR_USART4RST_Msk
#define RCC_APB1PRSTR_USART5RST_Pos             20U
#define RCC_APB1PRSTR_USART5RST_Msk             (0x1U << RCC_APB1PRSTR_USART5RST_Pos)
#define RCC_APB1PRSTR_USART5RST                 RCC_APB1PRSTR_USART5RST_Msk
#define RCC_APB1PRSTR_I2C1RST_Pos               21U
#define RCC_APB1PRSTR_I2C1RST_Msk               (0x1U << RCC_APB1PRSTR_I2C1RST_Pos)
#define RCC_APB1PRSTR_I2C1RST                   RCC_APB1PRSTR_I2C1RST_Msk
#define RCC_APB1PRSTR_I2C2RST_Pos               22U
#define RCC_APB1PRSTR_I2C2RST_Msk               (0x1U << RCC_APB1PRSTR_I2C2RST_Pos)
#define RCC_APB1PRSTR_I2C2RST                   RCC_APB1PRSTR_I2C2RST_Msk
#define RCC_APB1PRSTR_USBDRST_Pos               23U
#define RCC_APB1PRSTR_USBDRST_Msk               (0x1U << RCC_APB1PRSTR_USBDRST_Pos)
#define RCC_APB1PRSTR_USBDRST                   RCC_APB1PRSTR_USBDRST_Msk
#define RCC_APB1PRSTR_CAN1RST_Pos               25U
#define RCC_APB1PRSTR_CAN1RST_Msk               (0x1U << RCC_APB1PRSTR_CAN1RST_Pos)
#define RCC_APB1PRSTR_CAN1RST                   RCC_APB1PRSTR_CAN1RST_Msk
#define RCC_APB1PRSTR_CAN2RST_Pos               26U
#define RCC_APB1PRSTR_CAN2RST_Msk               (0x1U << RCC_APB1PRSTR_CAN2RST_Pos)
#define RCC_APB1PRSTR_CAN2RST                   RCC_APB1PRSTR_CAN2RST_Msk
#define RCC_APB1PRSTR_BKPRST_Pos                27U
#define RCC_APB1PRSTR_BKPRST_Msk                (0x1U << RCC_APB1PRSTR_BKPRST_Pos)
#define RCC_APB1PRSTR_BKPRST                    RCC_APB1PRSTR_BKPRST_Msk
#define RCC_APB1PRSTR_PWRRST_Pos                28U
#define RCC_APB1PRSTR_PWRRST_Msk                (0x1U << RCC_APB1PRSTR_PWRRST_Pos)
#define RCC_APB1PRSTR_PWRRST                    RCC_APB1PRSTR_PWRRST_Msk
#define RCC_APB1PRSTR_DACRST_Pos                29U
#define RCC_APB1PRSTR_DACRST_Msk                (0x1U << RCC_APB1PRSTR_DACRST_Pos)
#define RCC_APB1PRSTR_DACRST                    RCC_APB1PRSTR_DACRST_Msk

/* RCC_AHBPCENR */
#define RCC_AHBPCENR_DMA1EN_Pos                 0U
#define RCC_AHBPCENR_DMA1EN_Msk                 (0x1U << RCC_AHBPCENR_DMA1EN_Pos)
#define RCC_AHBPCENR_DMA1EN                     RCC_AHBPCENR_DMA1EN_Msk
#define RCC_AHBPCENR_DMA2EN_Pos                 1U
#define RCC_AHBPCENR_DMA2EN_Msk                 (0x1U << RCC_AHBPCENR_DMA2EN_Pos)
#define RCC_AHBPCENR_DMA2EN                     RCC_AHBPCENR_DMA2EN_Msk
#define RCC_AHBPCENR_SRAMEN_Pos                 2U
#define RCC_AHBPCENR_SRAMEN_Msk                 (0x1U << RCC_AHBPCENR_SRAMEN_Pos)
#define RCC_AHBPCENR_SRAMEN                     RCC_AHBPCENR_SRAMEN_Msk
#define RCC_AHBPCENR_FLITFEN_Pos                4U
#define RCC_AHBPCENR_FLITFEN_Msk                (0x1U << RCC_AHBPCENR_FLITFEN_Pos)
#define RCC_AHBPCENR_FLITFEN                    RCC_AHBPCENR_FLITFEN_Msk
#define RCC_AHBPCENR_CRCEN_Pos                  6U
#define RCC_AHBPCENR_CRCEN_Msk                  (0x1U << RCC_AHBPCENR_CRCEN_Pos)
#define RCC_AHBPCENR_CRCEN                      RCC_AHBPCENR_CRCEN_Msk
#define RCC_AHBPCENR_FSMCEN_Pos                 8U
#define RCC_AHBPCENR_FSMCEN_Msk                 (0x1U << RCC_AHBPCENR_FSMCEN_Pos)
#define RCC_AHBPCENR_FSMCEN                     RCC_AHBPCENR_FSMCEN_Msk
#define RCC_AHBPCENR_TRNG_EN_Pos                9U
#define RCC_AHBPCENR_TRNG_EN_Msk                (0x1U << RCC_AHBPCENR_TRNG_EN_Pos)
#define RCC_AHBPCENR_TRNG_EN                    RCC_AHBPCENR_TRNG_EN_Msk
#define RCC_AHBPCENR_SDIOEN_Pos                 10U
#define RCC_AHBPCENR_SDIOEN_Msk                 (0x1U << RCC_AHBPCENR_SDIOEN_Pos)
#define RCC_AHBPCENR_SDIOEN                     RCC_AHBPCENR_SDIOEN_Msk
#define RCC_AHBPCENR_USBHSEN_Pos                11U
#define RCC_AHBPCENR_USBHSEN_Msk                (0x1U << RCC_AHBPCENR_USBHSEN_Pos)
#define RCC_AHBPCENR_USBHSEN                    RCC_AHBPCENR_USBHSEN_Msk
#define RCC_AHBPCENR_OTG_EN_Pos                 12U
#define RCC_AHBPCENR_OTG_EN_Msk                 (0x1U << RCC_AHBPCENR_OTG_EN_Pos)
#define RCC_AHBPCENR_OTG_EN                     RCC_AHBPCENR_OTG_EN_Msk
#define RCC_AHBPCENR_DVP_EN_Pos                 13U
#define RCC_AHBPCENR_DVP_EN_Msk                 (0x1U << RCC_AHBPCENR_DVP_EN_Pos)
#define RCC_AHBPCENR_DVP_EN                     RCC_AHBPCENR_DVP_EN_Msk
#define RCC_AHBPCENR_ETHMACEN_Pos               14U
#define RCC_AHBPCENR_ETHMACEN_Msk               (0x1U << RCC_AHBPCENR_ETHMACEN_Pos)
#define RCC_AHBPCENR_ETHMACEN                   RCC_AHBPCENR_ETHMACEN_Msk
#define RCC_AHBPCENR_ETHMACTXEN_Pos             15U
#define RCC_AHBPCENR_ETHMACTXEN_Msk             (0x1U << RCC_AHBPCENR_ETHMACTXEN_Pos)
#define RCC_AHBPCENR_ETHMACTXEN                 RCC_AHBPCENR_ETHMACTXEN_Msk
#define RCC_AHBPCENR_ETHMACRXEN_Pos             16U
#define RCC_AHBPCENR_ETHMACRXEN_Msk             (0x1U << RCC_AHBPCENR_ETHMACRXEN_Pos)
#define RCC_AHBPCENR_ETHMACRXEN                 RCC_AHBPCENR_ETHMACRXEN_Msk

/* RCC_APB2PCENR */
#define RCC_APB2PCENR_AFIOEN_Pos                0U
#define RCC_APB2PCENR_AFIOEN_Msk                (0x1U << RCC_APB2PCENR_AFIOEN_Pos)
#define RCC_APB2PCENR_AFIOEN                    RCC_APB2PCENR_AFIOEN_Msk
#define RCC_APB2PCENR_IOPAEN_Pos                2U
#define RCC_APB2PCENR_IOPAEN_Msk                (0x1U << RCC_APB2PCENR_IOPAEN_Pos)
#define RCC_APB2PCENR_IOPAEN                    RCC_APB2PCENR_IOPAEN_Msk
#define RCC_APB2PCENR_IOPBEN_Pos                3U
#define RCC_APB2PCENR_IOPBEN_Msk                (0x1U << RCC_APB2PCENR_IOPBEN_Pos)
#define RCC_APB2PCENR_IOPBEN                    RCC_APB2PCENR_IOPBEN_Msk
#define RCC_APB2PCENR_IOPCEN_Pos                4U
#define RCC_APB2PCENR_IOPCEN_Msk                (0x1U << RCC_APB2PCENR_IOPCEN_Pos)
#define RCC_APB2PCENR_IOPCEN                    RCC_APB2PCENR_IOPCEN_Msk
#define RCC_APB2PCENR_IOPDEN_Pos                5U
#define RCC_APB2PCENR_IOPDEN_Msk                (0x1U << RCC_APB2PCENR_IOPDEN_Pos)
#define RCC_APB2PCENR_IOPDEN                    RCC_APB2PCENR_IOPDEN_Msk
#define RCC_APB2PCENR_IOPEEN_Pos                6U
#define RCC_APB2PCENR_IOPEEN_Msk                (0x1U << RCC_APB2PCENR_IOPEEN_Pos)
#define RCC_APB2PCENR_IOPEEN                    RCC_APB2PCENR_IOPEEN_Msk
#define RCC_APB2PCENR_ADC1EN_Pos                9U
#define RCC_APB2PCENR_ADC1EN_Msk                (0x1U << RCC_APB2PCENR_ADC1EN_Pos)
#define RCC_APB2PCENR_ADC1EN                    RCC_APB2PCENR_ADC1EN_Msk
#define RCC_APB2PCENR_ADC2EN_Pos                10U
#define RCC_APB2PCENR_ADC2EN_Msk                (0x1U << RCC_APB2PCENR_ADC2EN_Pos)
#define RCC_APB2PCENR_ADC2EN                    RCC_APB2PCENR_ADC2EN_Msk
#define RCC_APB2PCENR_TIM1EN_Pos                11U
#define RCC_APB2PCENR_TIM1EN_Msk                (0x1U << RCC_APB2PCENR_TIM1EN_Pos)
#define RCC_APB2PCENR_TIM1EN                    RCC_APB2PCENR_TIM1EN_Msk
#define RCC_APB2PCENR_SPI1EN_Pos                12U
#define RCC_APB2PCENR_SPI1EN_Msk                (0x1U << RCC_APB2PCENR_SPI1EN_Pos)
#define RCC_APB2PCENR_SPI1EN                    RCC_APB2PCENR_SPI1EN_Msk
#define RCC_APB2PCENR_TIM8EN_Pos                13U
#define RCC_APB2PCENR_TIM8EN_Msk                (0x1U << RCC_APB2PCENR_TIM8EN_Pos)
#define RCC_APB2PCENR_TIM8EN                    RCC_APB2PCENR_TIM8EN_Msk
#define RCC_APB2PCENR_USART1EN_Pos              14U
#define RCC_APB2PCENR_USART1EN_Msk              (0x1U << RCC_APB2PCENR_USART1EN_Pos)
#define RCC_APB2PCENR_USART1EN                  RCC_APB2PCENR_USART1EN_Msk
#define RCC_APB2PCENR_TIM9EN_Pos                19U
#define RCC_APB2PCENR_TIM9EN_Msk                (0x1U << RCC_APB2PCENR_TIM9EN_Pos)
#define RCC_APB2PCENR_TIM9EN                    RCC_APB2PCENR_TIM9EN_Msk
#define RCC_APB2PCENR_TIM10EN_Pos               20U
#define RCC_APB2PCENR_TIM10EN_Msk               (0x1U << RCC_APB2PCENR_TIM10EN_Pos)
#define RCC_APB2PCENR_TIM10EN                   RCC_APB2PCENR_TIM10EN_Msk

/* RCC_APB1PCENR */
#define RCC_APB1PCENR_TIM2EN_Pos                0U
#define RCC_APB1PCENR_TIM2EN_Msk                (0x1U << RCC_APB1PCENR_TIM2EN_Pos)
#define RCC_APB1PCENR_TIM2EN                    RCC_APB1PCENR_TIM2EN_Msk
#define RCC_APB1PCENR_TIM3EN_Pos                1U
#define RCC_APB1PCENR_TIM3EN_Msk                (0x1U << RCC_APB1PCENR_TIM3EN_Pos)
#define RCC_APB1PCENR_TIM3EN                    RCC_APB1PCENR_TIM3EN_Msk
#define RCC_APB1PCENR_TIM4EN_Pos                2U
#define RCC_APB1PCENR_TIM4EN_Msk                (0x1U << RCC_APB1PCENR_TIM4EN_Pos)
#define RCC_APB1PCENR_TIM4EN                    RCC_APB1PCENR_TIM4EN_Msk
#define RCC_APB1PCENR_TIM5EN_Pos                3U
#define RCC_APB1PCENR_TIM5EN_Msk                (0x1U << RCC_APB1PCENR_TIM5EN_Pos)
#define RCC_APB1PCENR_TIM5EN                    RCC_APB1PCENR_TIM5EN_Msk
#define RCC_APB1PCENR_TIM6EN_Pos                4U
#define RCC_APB1PCENR_TIM6EN_Msk                (0x1U << RCC_APB1PCENR_TIM6EN_Pos)
#define RCC_APB1PCENR_TIM6EN                    RCC_APB1PCENR_TIM6EN_Msk
#define RCC_APB1PCENR_TIM7EN_Pos                5U
#define RCC_APB1PCENR_TIM7EN_Msk                (0x1U << RCC_APB1PCENR_TIM7EN_Pos)
#define RCC_APB1PCENR_TIM7EN                    RCC_APB1PCENR_TIM7EN_Msk
#define RCC_APB1PCENR_USART6EN_Pos              6U
#define RCC_APB1PCENR_USART6EN_Msk              (0x1U << RCC_APB1PCENR_USART6EN_Pos)
#define RCC_APB1PCENR_USART6EN                  RCC_APB1PCENR_USART6EN_Msk
#define RCC_APB1PCENR_USART7EN_Pos              7U
#define RCC_APB1PCENR_USART7EN_Msk              (0x1U << RCC_APB1PCENR_USART7EN_Pos)
#define RCC_APB1PCENR_USART7EN                  RCC_APB1PCENR_USART7EN_Msk
#define RCC_APB1PCENR_USART8EN_Pos              8U
#define RCC_APB1PCENR_USART8EN_Msk              (0x1U << RCC_APB1PCENR_USART8EN_Pos)
#define RCC_APB1PCENR_USART8EN                  RCC_APB1PCENR_USART8EN_Msk
#define RCC_APB1PCENR_WWDGEN_Pos                11U
#define RCC_APB1PCENR_WWDGEN_Msk                (0x1U << RCC_APB1PCENR_WWDGEN_Pos)
#define RCC_APB1PCENR_WWDGEN                    RCC_APB1PCENR_WWDGEN_Msk
#define RCC_APB1PCENR_SPI2EN_Pos                14U
#define RCC_APB1PCENR_SPI2EN_Msk                (0x1U << RCC_APB1PCENR_SPI2EN_Pos)
#define RCC_APB1PCENR_SPI2EN                    RCC_APB1PCENR_SPI2EN_Msk
#define RCC_APB1PCENR_SPI3EN_Pos                15U
#define RCC_APB1PCENR_SPI3EN_Msk                (0x1U << RCC_APB1PCENR_SPI3EN_Pos)
#define RCC_APB1PCENR_SPI3EN                    RCC_APB1PCENR_SPI3EN_Msk
#define RCC_APB1PCENR_USART2EN_Pos              17U
#define RCC_APB1PCENR_USART2EN_Msk              (0x1U << RCC_APB1PCENR_USART2EN_Pos)
#define RCC_APB1PCENR_USART2EN                  RCC_APB1PCENR_USART2EN_Msk
#define RCC_APB1PCENR_USART3EN_Pos              18U
#define RCC_APB1PCENR_USART3EN_Msk              (0x1U << RCC_APB1PCENR_USART3EN_Pos)
#define RCC_APB1PCENR_USART3EN                  RCC_APB1PCENR_USART3EN_Msk
#define RCC_APB1PCENR_USART4EN_Pos              19U
#define RCC_APB1PCENR_USART4EN_Msk              (0x1U << RCC_APB1PCENR_USART4EN_Pos)
#define RCC_APB1PCENR_USART4EN                  RCC_APB1PCENR_USART4EN_Msk
#define RCC_APB1PCENR_USART5EN_Pos              20U
#define RCC_APB1PCENR_USART5EN_Msk              (0x1U << RCC_APB1PCENR_USART5EN_Pos)
#define RCC_APB1PCENR_USART5EN                  RCC_APB1PCENR_USART5EN_Msk
#define RCC_APB1PCENR_I2C1EN_Pos                21U
#define RCC_APB1PCENR_I2C1EN_Msk                (0x1U << RCC_APB1PCENR_I2C1EN_Pos)
#define RCC_APB1PCENR_I2C1EN                    RCC_APB1PCENR_I2C1EN_Msk
#define RCC_APB1PCENR_I2C2EN_Pos                22U
#define RCC_APB1PCENR_I2C2EN_Msk                (0x1U << RCC_APB1PCENR_I2C2EN_Pos)
#define RCC_APB1PCENR_I2C2EN                    RCC_APB1PCENR_I2C2EN_Msk
#define RCC_APB1PCENR_USBDEN_Pos                23U
#define RCC_APB1PCENR_USBDEN_Msk                (0x1U << RCC_APB1PCENR_USBDEN_Pos)
#define RCC_APB1PCENR_USBDEN                    RCC_APB1PCENR_USBDEN_Msk
#define RCC_APB1PCENR_CAN1EN_Pos                25U
#define RCC_APB1PCENR_CAN1EN_Msk                (0x1U << RCC_APB1PCENR_CAN1EN_Pos)
#define RCC_APB1PCENR_CAN1EN                    RCC_APB1PCENR_CAN1EN_Msk
#define RCC_APB1PCENR_CAN2EN_Pos                26U
#define RCC_APB1PCENR_CAN2EN_Msk                (0x1U << RCC_APB1PCENR_CAN2EN_Pos)
#define RCC_APB1PCENR_CAN2EN                    RCC_APB1PCENR_CAN2EN_Msk
#define RCC_APB1PCENR_BKPEN_Pos                 27U
#define RCC_APB1PCENR_BKPEN_Msk                 (0x1U << RCC_APB1PCENR_BKPEN_Pos)
#define RCC_APB1PCENR_BKPEN                     RCC_APB1PCENR_BKPEN_Msk
#define RCC_APB1PCENR_PWREN_Pos                 28U
#define RCC_APB1PCENR_PWREN_Msk                 (0x1U << RCC_APB1PCENR_PWREN_Pos)
#define RCC_APB1PCENR_PWREN                     RCC_APB1PCENR_PWREN_Msk
#define RCC_APB1PCENR_DACEN_Pos                 29U
#define RCC_APB1PCENR_DACEN_Msk                 (0x1U << RCC_APB1PCENR_DACEN_Pos)
#define RCC_APB1PCENR_DACEN                     RCC_APB1PCENR_DACEN_Msk

/* RCC_BDCTLR */
#define RCC_BDCTLR_LSEON_Pos                    0U
#define RCC_BDCTLR_LSEON_Msk                    (0x1U << RCC_BDCTLR_LSEON_Pos)
#define RCC_BDCTLR_LSEON                        RCC_BDCTLR_LSEON_Msk
#define RCC_BDCTLR_LSERDY_Pos                   1U
#define RCC_BDCTLR_LSERDY_Msk                   (0x1U << RCC_BDCTLR_LSERDY_Pos)
#define RCC_BDCTLR_LSERDY                       RCC_BDCTLR_LSERDY_Msk
#define RCC_BDCTLR_LSEBYP_Pos                   2U
#define RCC_BDCTLR_LSEBYP_Msk                   (0x1U << RCC_BDCTLR_LSEBYP_Pos)
#define RCC_BDCTLR_LSEBYP                       RCC_BDCTLR_LSEBYP_Msk
#define RCC_BDCTLR_RTCSEL_Pos                   8U
#define RCC_BDCTLR_RTCSEL_Msk                   (0x3U << RCC_BDCTLR_RTCSEL_Pos)
#define RCC_BDCTLR_RTCSEL                       RCC_BDCTLR_RTCSEL_Msk
#define RCC_BDCTLR_RTCSEL_NO_CLK                (0U << RCC_BDCTLR_RTCSEL_Pos)
#define RCC_BDCTLR_RTCSEL_LSE                   (1U << RCC_BDCTLR_RTCSEL_Pos)
#define RCC_BDCTLR_RTCSEL_LSI                   (2U << RCC_BDCTLR_RTCSEL_Pos)
#define RCC_BDCTLR_RTCSEL_HSE                   (3U << RCC_BDCTLR_RTCSEL_Pos)
#define RCC_BDCTLR_RTCEN_Pos                    15U
#define RCC_BDCTLR_RTCEN_Msk                    (0x1U << RCC_BDCTLR_RTCEN_Pos)
#define RCC_BDCTLR_RTCEN                        RCC_BDCTLR_RTCEN_Msk
#define RCC_BDCTLR_BDRST_Pos                    16U
#define RCC_BDCTLR_BDRST_Msk                    (0x1U << RCC_BDCTLR_BDRST_Pos)
#define RCC_BDCTLR_BDRST                        RCC_BDCTLR_BDRST_Msk

/* RCC_RSTSCKR */
#define RCC_RSTSCKR_LSION_Pos                   0U
#define RCC_RSTSCKR_LSION_Msk                   (0x1U << RCC_RSTSCKR_LSION_Pos)
#define RCC_RSTSCKR_LSION                       RCC_RSTSCKR_LSION_Msk
#define RCC_RSTSCKR_LSIRDY_Pos                  1U
#define RCC_RSTSCKR_LSIRDY_Msk                  (0x1U << RCC_RSTSCKR_LSIRDY_Pos)
#define RCC_RSTSCKR_LSIRDY                      RCC_RSTSCKR_LSIRDY_Msk
#define RCC_RSTSCKR_RMVF_Pos                    24U
#define RCC_RSTSCKR_RMVF_Msk                    (0x1U << RCC_RSTSCKR_RMVF_Pos)
#define RCC_RSTSCKR_RMVF                        RCC_RSTSCKR_RMVF_Msk
#define RCC_RSTSCKR_PINRSTF_Pos                 26U
#define RCC_RSTSCKR_PINRSTF_Msk                 (0x1U << RCC_RSTSCKR_PINRSTF_Pos)
#define RCC_RSTSCKR_PINRSTF                     RCC_RSTSCKR_PINRSTF_Msk
#define RCC_RSTSCKR_PORRSTF_Pos                 27U
#define RCC_RSTSCKR_PORRSTF_Msk                 (0x1U << RCC_RSTSCKR_PORRSTF_Pos)
#define RCC_RSTSCKR_PORRSTF                     RCC_RSTSCKR_PORRSTF_Msk
#define RCC_RSTSCKR_SFTRSTF_Pos                 28U
#define RCC_RSTSCKR_SFTRSTF_Msk                 (0x1U << RCC_RSTSCKR_SFTRSTF_Pos)
#define RCC_RSTSCKR_SFTRSTF                     RCC_RSTSCKR_SFTRSTF_Msk
#define RCC_RSTSCKR_IWDGRSTF_Pos                29U
#define RCC_RSTSCKR_IWDGRSTF_Msk                (0x1U << RCC_RSTSCKR_IWDGRSTF_Pos)
#define RCC_RSTSCKR_IWDGRSTF                    RCC_RSTSCKR_IWDGRSTF_Msk
#define RCC_RSTSCKR_WWDGRSTF_Pos                30U
#define RCC_RSTSCKR_WWDGRSTF_Msk                (0x1U << RCC_RSTSCKR_WWDGRSTF_Pos)
#define RCC_RSTSCKR_WWDGRSTF                    RCC_RSTSCKR_WWDGRSTF_Msk
#define RCC_RSTSCKR_LPWRRSTF_Pos                31U
#define RCC_RSTSCKR_LPWRRSTF_Msk                (0x1U << RCC_RSTSCKR_LPWRRSTF_Pos)
#define RCC_RSTSCKR_LPWRRSTF                    RCC_RSTSCKR_LPWRRSTF_Msk

/* RCC_AHBRSTR */
#define RCC_AHBRSTR_USBHSRST_Pos                12U
#define RCC_AHBRSTR_USBHSRST_Msk                (0x1U << RCC_AHBRSTR_USBHSRST_Pos)
#define RCC_AHBRSTR_USBHSRST                    RCC_AHBRSTR_USBHSRST_Msk
#define RCC_AHBRSTR_DVPRST_Pos                  13U
#define RCC_AHBRSTR_DVPRST_Msk                  (0x1U << RCC_AHBRSTR_DVPRST_Pos)
#define RCC_AHBRSTR_DVPRST                      RCC_AHBRSTR_DVPRST_Msk
#define RCC_AHBRSTR_ETHMACRST_Pos               14U
#define RCC_AHBRSTR_ETHMACRST_Msk               (0x1U << RCC_AHBRSTR_ETHMACRST_Pos)
#define RCC_AHBRSTR_ETHMACRST                   RCC_AHBRSTR_ETHMACRST_Msk

/* RCC_CFGR2 */
#define RCC_CFGR2_PREDIV1_Pos                   0U
#define RCC_CFGR2_PREDIV1_Msk                   (0xFU << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1                       RCC_CFGR2_PREDIV1_Msk
#define RCC_CFGR2_PREDIV1_DIV1                  (0U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV2                  (1U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV3                  (2U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV4                  (3U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV5                  (4U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV6                  (5U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV7                  (6U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV8                  (7U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV9                  (8U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV10                 (9U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV11                 (10U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV12                 (11U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV13                 (12U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV14                 (13U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV15                 (14U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV1_DIV16                 (15U << RCC_CFGR2_PREDIV1_Pos)
#define RCC_CFGR2_PREDIV2_Pos                   4U
#define RCC_CFGR2_PREDIV2_Msk                   (0xFU << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2                       RCC_CFGR2_PREDIV2_Msk
#define RCC_CFGR2_PREDIV2_DIV1                  (0U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV2                  (1U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV3                  (2U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV4                  (3U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV5                  (4U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV6                  (5U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV7                  (6U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV8                  (7U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV9                  (8U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV10                 (9U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV11                 (10U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV12                 (11U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV13                 (12U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV14                 (13U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV15                 (14U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PREDIV2_DIV16                 (15U << RCC_CFGR2_PREDIV2_Pos)
#define RCC_CFGR2_PLL2MUL_Pos                   8U
#define RCC_CFGR2_PLL2MUL_Msk                   (0xFU << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL                       RCC_CFGR2_PLL2MUL_Msk
#define RCC_CFGR2_PLL2MUL_MUL2_5                (0U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL12_5               (1U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL4                  (2U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL5                  (3U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL6                  (4U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL7                  (5U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL8                  (6U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL9                  (7U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL10                 (8U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL11                 (9U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL12                 (10U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL13                 (11U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL14                 (12U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL15                 (13U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL16                 (14U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL2MUL_MUL20                 (15U << RCC_CFGR2_PLL2MUL_Pos)
#define RCC_CFGR2_PLL3MUL_Pos                   12U
#define RCC_CFGR2_PLL3MUL_Msk                   (0xFU << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL                       RCC_CFGR2_PLL3MUL_Msk
#define RCC_CFGR2_PLL3MUL_MUL2_5                (0U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL12_5               (1U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL4                  (2U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL5                  (3U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL6                  (4U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL7                  (5U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL8                  (6U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL9                  (7U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL10                 (8U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL11                 (9U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL12                 (10U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL13                 (11U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL14                 (12U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL15                 (13U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL16                 (14U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PLL3MUL_MUL20                 (15U << RCC_CFGR2_PLL3MUL_Pos)
#define RCC_CFGR2_PREDIV1SRC_Pos                16U
#define RCC_CFGR2_PREDIV1SRC_Msk                (0x1U << RCC_CFGR2_PREDIV1SRC_Pos)
#define RCC_CFGR2_PREDIV1SRC                    RCC_CFGR2_PREDIV1SRC_Msk
#define RCC_CFGR2_I2S2SRC_Pos                   17U
#define RCC_CFGR2_I2S2SRC_Msk                   (0x1U << RCC_CFGR2_I2S2SRC_Pos)
#define RCC_CFGR2_I2S2SRC                       RCC_CFGR2_I2S2SRC_Msk
#define RCC_CFGR2_I2S3SRC_Pos                   18U
#define RCC_CFGR2_I2S3SRC_Msk                   (0x1U << RCC_CFGR2_I2S3SRC_Pos)
#define RCC_CFGR2_I2S3SRC                       RCC_CFGR2_I2S3SRC_Msk
#define RCC_CFGR2_TRNG_SRC_Pos                  19U
#define RCC_CFGR2_TRNG_SRC_Msk                  (0x1U << RCC_CFGR2_TRNG_SRC_Pos)
#define RCC_CFGR2_TRNG_SRC                      RCC_CFGR2_TRNG_SRC_Msk
#define RCC_CFGR2_ETH1G_SRC_Pos                 20U
#define RCC_CFGR2_ETH1G_SRC_Msk                 (0x3U << RCC_CFGR2_ETH1G_SRC_Pos)
#define RCC_CFGR2_ETH1G_SRC                     RCC_CFGR2_ETH1G_SRC_Msk
#define RCC_CFGR2_ETH1G_125M_EN_Pos             22U
#define RCC_CFGR2_ETH1G_125M_EN_Msk             (0x1U << RCC_CFGR2_ETH1G_125M_EN_Pos)
#define RCC_CFGR2_ETH1G_125M_EN                 RCC_CFGR2_ETH1G_125M_EN_Msk
#define RCC_CFGR2_USBHS_PREDIY_Pos              24U
#define RCC_CFGR2_USBHS_PREDIY_Msk              (0x7U << RCC_CFGR2_USBHS_PREDIY_Pos)
#define RCC_CFGR2_USBHS_PREDIY                  RCC_CFGR2_USBHS_PREDIY_Msk
#define RCC_CFGR2_USBHS_PLL_SRC_Pos             27U
#define RCC_CFGR2_USBHS_PLL_SRC_Msk             (0x1U << RCC_CFGR2_USBHS_PLL_SRC_Pos)
#define RCC_CFGR2_USBHS_PLL_SRC                 RCC_CFGR2_USBHS_PLL_SRC_Msk
#define RCC_CFGR2_USBHS_CKPEF_SEL_Pos           28U
#define RCC_CFGR2_USBHS_CKPEF_SEL_Msk           (0x3U << RCC_CFGR2_USBHS_CKPEF_SEL_Pos)
#define RCC_CFGR2_USBHS_CKPEF_SEL               RCC_CFGR2_USBHS_CKPEF_SEL_Msk
#define RCC_CFGR2_USBHS_PLLALIVE_Pos            30U
#define RCC_CFGR2_USBHS_PLLALIVE_Msk            (0x1U << RCC_CFGR2_USBHS_PLLALIVE_Pos)
#define RCC_CFGR2_USBHS_PLLALIVE                RCC_CFGR2_USBHS_PLLALIVE_Msk
#define RCC_CFGR2_USBHS_CLK_SRC_Pos             31U
#define RCC_CFGR2_USBHS_CLK_SRC_Msk             (0x1U << RCC_CFGR2_USBHS_CLK_SRC_Pos)
#define RCC_CFGR2_USBHS_CLK_SRC                 RCC_CFGR2_USBHS_CLK_SRC_Msk

/*===========================================================================*/
/* RTC (common) fields.                                                      */
/*===========================================================================*/

/* RTC_CTLRH */
#define RTC_CTLRH_SECIE_Pos                     0U
#define RTC_CTLRH_SECIE_Msk                     (0x1U << RTC_CTLRH_SECIE_Pos)
#define RTC_CTLRH_SECIE                         RTC_CTLRH_SECIE_Msk
#define RTC_CTLRH_ALRIE_Pos                     1U
#define RTC_CTLRH_ALRIE_Msk                     (0x1U << RTC_CTLRH_ALRIE_Pos)
#define RTC_CTLRH_ALRIE                         RTC_CTLRH_ALRIE_Msk
#define RTC_CTLRH_OWIE_Pos                      2U
#define RTC_CTLRH_OWIE_Msk                      (0x1U << RTC_CTLRH_OWIE_Pos)
#define RTC_CTLRH_OWIE                          RTC_CTLRH_OWIE_Msk

/* RTC_CTLRL */
#define RTC_CTLRL_SECF_Pos                      0U
#define RTC_CTLRL_SECF_Msk                      (0x1U << RTC_CTLRL_SECF_Pos)
#define RTC_CTLRL_SECF                          RTC_CTLRL_SECF_Msk
#define RTC_CTLRL_ALRF_Pos                      1U
#define RTC_CTLRL_ALRF_Msk                      (0x1U << RTC_CTLRL_ALRF_Pos)
#define RTC_CTLRL_ALRF                          RTC_CTLRL_ALRF_Msk
#define RTC_CTLRL_OWF_Pos                       2U
#define RTC_CTLRL_OWF_Msk                       (0x1U << RTC_CTLRL_OWF_Pos)
#define RTC_CTLRL_OWF                           RTC_CTLRL_OWF_Msk
#define RTC_CTLRL_RSF_Pos                       3U
#define RTC_CTLRL_RSF_Msk                       (0x1U << RTC_CTLRL_RSF_Pos)
#define RTC_CTLRL_RSF                           RTC_CTLRL_RSF_Msk
#define RTC_CTLRL_CNF_Pos                       4U
#define RTC_CTLRL_CNF_Msk                       (0x1U << RTC_CTLRL_CNF_Pos)
#define RTC_CTLRL_CNF                           RTC_CTLRL_CNF_Msk
#define RTC_CTLRL_RTOFF_Pos                     5U
#define RTC_CTLRL_RTOFF_Msk                     (0x1U << RTC_CTLRL_RTOFF_Pos)
#define RTC_CTLRL_RTOFF                         RTC_CTLRL_RTOFF_Msk

/* RTC_PSCRH */
#define RTC_PSCRH_PRLH_Pos                      0U
#define RTC_PSCRH_PRLH_Msk                      (0xFU << RTC_PSCRH_PRLH_Pos)
#define RTC_PSCRH_PRLH                          RTC_PSCRH_PRLH_Msk

/* RTC_PSCRL */
#define RTC_PSCRL_PRLL_Pos                      0U
#define RTC_PSCRL_PRLL_Msk                      (0xFFFFU << RTC_PSCRL_PRLL_Pos)
#define RTC_PSCRL_PRLL                          RTC_PSCRL_PRLL_Msk

/* RTC_DIVH */
#define RTC_DIVH_DIVH_Pos                       0U
#define RTC_DIVH_DIVH_Msk                       (0xFU << RTC_DIVH_DIVH_Pos)
#define RTC_DIVH_DIVH                           RTC_DIVH_DIVH_Msk

/* RTC_DIVL */
#define RTC_DIVL_DIVL_Pos                       0U
#define RTC_DIVL_DIVL_Msk                       (0xFFFFU << RTC_DIVL_DIVL_Pos)
#define RTC_DIVL_DIVL                           RTC_DIVL_DIVL_Msk

/* RTC_CNTH */
#define RTC_CNTH_CNTH_Pos                       0U
#define RTC_CNTH_CNTH_Msk                       (0xFFFFU << RTC_CNTH_CNTH_Pos)
#define RTC_CNTH_CNTH                           RTC_CNTH_CNTH_Msk

/* RTC_CNTL */
#define RTC_CNTL_CNTL_Pos                       0U
#define RTC_CNTL_CNTL_Msk                       (0xFFFFU << RTC_CNTL_CNTL_Pos)
#define RTC_CNTL_CNTL                           RTC_CNTL_CNTL_Msk

/* RTC_ALRMH */
#define RTC_ALRMH_ALRH_Pos                      0U
#define RTC_ALRMH_ALRH_Msk                      (0xFFFFU << RTC_ALRMH_ALRH_Pos)
#define RTC_ALRMH_ALRH                          RTC_ALRMH_ALRH_Msk

/* RTC_ALRML */
#define RTC_ALRML_ALRL_Pos                      0U
#define RTC_ALRML_ALRL_Msk                      (0xFFFFU << RTC_ALRML_ALRL_Pos)
#define RTC_ALRML_ALRL                          RTC_ALRML_ALRL_Msk

/*===========================================================================*/
/* SPI (v3) fields.                                                          */
/*===========================================================================*/

/* SPI_CTLR1 */
#define SPI_CTLR1_CPHA_Pos                      0U
#define SPI_CTLR1_CPHA_Msk                      (0x1U << SPI_CTLR1_CPHA_Pos)
#define SPI_CTLR1_CPHA                          SPI_CTLR1_CPHA_Msk
#define SPI_CTLR1_CPOL_Pos                      1U
#define SPI_CTLR1_CPOL_Msk                      (0x1U << SPI_CTLR1_CPOL_Pos)
#define SPI_CTLR1_CPOL                          SPI_CTLR1_CPOL_Msk
#define SPI_CTLR1_MSTR_Pos                      2U
#define SPI_CTLR1_MSTR_Msk                      (0x1U << SPI_CTLR1_MSTR_Pos)
#define SPI_CTLR1_MSTR                          SPI_CTLR1_MSTR_Msk
#define SPI_CTLR1_BR_Pos                        3U
#define SPI_CTLR1_BR_Msk                        (0x7U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR                            SPI_CTLR1_BR_Msk
#define SPI_CTLR1_BR_DIV_2                      (0U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_4                      (1U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_8                      (2U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_16                     (3U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_32                     (4U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_64                     (5U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_128                    (6U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_BR_DIV_256                    (7U << SPI_CTLR1_BR_Pos)
#define SPI_CTLR1_SPE_Pos                       6U
#define SPI_CTLR1_SPE_Msk                       (0x1U << SPI_CTLR1_SPE_Pos)
#define SPI_CTLR1_SPE                           SPI_CTLR1_SPE_Msk
#define SPI_CTLR1_LSBFIRST_Pos                  7U
#define SPI_CTLR1_LSBFIRST_Msk                  (0x1U << SPI_CTLR1_LSBFIRST_Pos)
#define SPI_CTLR1_LSBFIRST                      SPI_CTLR1_LSBFIRST_Msk
#define SPI_CTLR1_SSI_Pos                       8U
#define SPI_CTLR1_SSI_Msk                       (0x1U << SPI_CTLR1_SSI_Pos)
#define SPI_CTLR1_SSI                           SPI_CTLR1_SSI_Msk
#define SPI_CTLR1_SSM_Pos                       9U
#define SPI_CTLR1_SSM_Msk                       (0x1U << SPI_CTLR1_SSM_Pos)
#define SPI_CTLR1_SSM                           SPI_CTLR1_SSM_Msk
#define SPI_CTLR1_RXONLY_Pos                    10U
#define SPI_CTLR1_RXONLY_Msk                    (0x1U << SPI_CTLR1_RXONLY_Pos)
#define SPI_CTLR1_RXONLY                        SPI_CTLR1_RXONLY_Msk
#define SPI_CTLR1_DFF_Pos                       11U
#define SPI_CTLR1_DFF_Msk                       (0x1U << SPI_CTLR1_DFF_Pos)
#define SPI_CTLR1_DFF                           SPI_CTLR1_DFF_Msk
#define SPI_CTLR1_CRCNEXT_Pos                   12U
#define SPI_CTLR1_CRCNEXT_Msk                   (0x1U << SPI_CTLR1_CRCNEXT_Pos)
#define SPI_CTLR1_CRCNEXT                       SPI_CTLR1_CRCNEXT_Msk
#define SPI_CTLR1_CRCEN_Pos                     13U
#define SPI_CTLR1_CRCEN_Msk                     (0x1U << SPI_CTLR1_CRCEN_Pos)
#define SPI_CTLR1_CRCEN                         SPI_CTLR1_CRCEN_Msk
#define SPI_CTLR1_BIDIOE_Pos                    14U
#define SPI_CTLR1_BIDIOE_Msk                    (0x1U << SPI_CTLR1_BIDIOE_Pos)
#define SPI_CTLR1_BIDIOE                        SPI_CTLR1_BIDIOE_Msk
#define SPI_CTLR1_BIDIMODE_Pos                  15U
#define SPI_CTLR1_BIDIMODE_Msk                  (0x1U << SPI_CTLR1_BIDIMODE_Pos)
#define SPI_CTLR1_BIDIMODE                      SPI_CTLR1_BIDIMODE_Msk

/* SPI_CTLR2 */
#define SPI_CTLR2_RXDMAEN_Pos                   0U
#define SPI_CTLR2_RXDMAEN_Msk                   (0x1U << SPI_CTLR2_RXDMAEN_Pos)
#define SPI_CTLR2_RXDMAEN                       SPI_CTLR2_RXDMAEN_Msk
#define SPI_CTLR2_TXDMAEN_Pos                   1U
#define SPI_CTLR2_TXDMAEN_Msk                   (0x1U << SPI_CTLR2_TXDMAEN_Pos)
#define SPI_CTLR2_TXDMAEN                       SPI_CTLR2_TXDMAEN_Msk
#define SPI_CTLR2_SSOE_Pos                      2U
#define SPI_CTLR2_SSOE_Msk                      (0x1U << SPI_CTLR2_SSOE_Pos)
#define SPI_CTLR2_SSOE                          SPI_CTLR2_SSOE_Msk
#define SPI_CTLR2_ERRIE_Pos                     5U
#define SPI_CTLR2_ERRIE_Msk                     (0x1U << SPI_CTLR2_ERRIE_Pos)
#define SPI_CTLR2_ERRIE                         SPI_CTLR2_ERRIE_Msk
#define SPI_CTLR2_RXNEIE_Pos                    6U
#define SPI_CTLR2_RXNEIE_Msk                    (0x1U << SPI_CTLR2_RXNEIE_Pos)
#define SPI_CTLR2_RXNEIE                        SPI_CTLR2_RXNEIE_Msk
#define SPI_CTLR2_TXEIE_Pos                     7U
#define SPI_CTLR2_TXEIE_Msk                     (0x1U << SPI_CTLR2_TXEIE_Pos)
#define SPI_CTLR2_TXEIE                         SPI_CTLR2_TXEIE_Msk

/* SPI_STATR */
#define SPI_STATR_RXNE_Pos                      0U
#define SPI_STATR_RXNE_Msk                      (0x1U << SPI_STATR_RXNE_Pos)
#define SPI_STATR_RXNE                          SPI_STATR_RXNE_Msk
#define SPI_STATR_TXE_Pos                       1U
#define SPI_STATR_TXE_Msk                       (0x1U << SPI_STATR_TXE_Pos)
#define SPI_STATR_TXE                           SPI_STATR_TXE_Msk
#define SPI_STATR_CHSID_Pos                     2U
#define SPI_STATR_CHSID_Msk                     (0x1U << SPI_STATR_CHSID_Pos)
#define SPI_STATR_CHSID                         SPI_STATR_CHSID_Msk
#define SPI_STATR_UDR_Pos                       3U
#define SPI_STATR_UDR_Msk                       (0x1U << SPI_STATR_UDR_Pos)
#define SPI_STATR_UDR                           SPI_STATR_UDR_Msk
#define SPI_STATR_CRCERR_Pos                    4U
#define SPI_STATR_CRCERR_Msk                    (0x1U << SPI_STATR_CRCERR_Pos)
#define SPI_STATR_CRCERR                        SPI_STATR_CRCERR_Msk
#define SPI_STATR_MODF_Pos                      5U
#define SPI_STATR_MODF_Msk                      (0x1U << SPI_STATR_MODF_Pos)
#define SPI_STATR_MODF                          SPI_STATR_MODF_Msk
#define SPI_STATR_OVR_Pos                       6U
#define SPI_STATR_OVR_Msk                       (0x1U << SPI_STATR_OVR_Pos)
#define SPI_STATR_OVR                           SPI_STATR_OVR_Msk
#define SPI_STATR_BSY_Pos                       7U
#define SPI_STATR_BSY_Msk                       (0x1U << SPI_STATR_BSY_Pos)
#define SPI_STATR_BSY                           SPI_STATR_BSY_Msk

/* SPI_DATAR */
#define SPI_DATAR_DATAR_Pos                     0U
#define SPI_DATAR_DATAR_Msk                     (0xFFFFU << SPI_DATAR_DATAR_Pos)
#define SPI_DATAR_DATAR                         SPI_DATAR_DATAR_Msk

/* SPI_CRCR */
#define SPI_CRCR_CRCPOLY_Pos                    0U
#define SPI_CRCR_CRCPOLY_Msk                    (0xFFFFU << SPI_CRCR_CRCPOLY_Pos)
#define SPI_CRCR_CRCPOLY                        SPI_CRCR_CRCPOLY_Msk

/* SPI_RCRCR */
#define SPI_RCRCR_RXCRC_Pos                     0U
#define SPI_RCRCR_RXCRC_Msk                     (0xFFFFU << SPI_RCRCR_RXCRC_Pos)
#define SPI_RCRCR_RXCRC                         SPI_RCRCR_RXCRC_Msk

/* SPI_TCRCR */
#define SPI_TCRCR_TXCRC_Pos                     0U
#define SPI_TCRCR_TXCRC_Msk                     (0xFFFFU << SPI_TCRCR_TXCRC_Pos)
#define SPI_TCRCR_TXCRC                         SPI_TCRCR_TXCRC_Msk

/* SPI_I2S_CFGR */
#define SPI_I2S_CFGR_CHLEN_Pos                  0U
#define SPI_I2S_CFGR_CHLEN_Msk                  (0x1U << SPI_I2S_CFGR_CHLEN_Pos)
#define SPI_I2S_CFGR_CHLEN                      SPI_I2S_CFGR_CHLEN_Msk
#define SPI_I2S_CFGR_CHLEN_BIT16                (0U << SPI_I2S_CFGR_CHLEN_Pos)
#define SPI_I2S_CFGR_CHLEN_BIT32                (1U << SPI_I2S_CFGR_CHLEN_Pos)
#define SPI_I2S_CFGR_DATLEN_Pos                 1U
#define SPI_I2S_CFGR_DATLEN_Msk                 (0x3U << SPI_I2S_CFGR_DATLEN_Pos)
#define SPI_I2S_CFGR_DATLEN                     SPI_I2S_CFGR_DATLEN_Msk
#define SPI_I2S_CFGR_DATLEN_BIT16               (0U << SPI_I2S_CFGR_DATLEN_Pos)
#define SPI_I2S_CFGR_DATLEN_BIT24               (1U << SPI_I2S_CFGR_DATLEN_Pos)
#define SPI_I2S_CFGR_DATLEN_BIT32               (2U << SPI_I2S_CFGR_DATLEN_Pos)
#define SPI_I2S_CFGR_CKPOL_Pos                  3U
#define SPI_I2S_CFGR_CKPOL_Msk                  (0x1U << SPI_I2S_CFGR_CKPOL_Pos)
#define SPI_I2S_CFGR_CKPOL                      SPI_I2S_CFGR_CKPOL_Msk
#define SPI_I2S_CFGR_I2SSTD_Pos                 4U
#define SPI_I2S_CFGR_I2SSTD_Msk                 (0x3U << SPI_I2S_CFGR_I2SSTD_Pos)
#define SPI_I2S_CFGR_I2SSTD                     SPI_I2S_CFGR_I2SSTD_Msk
#define SPI_I2S_CFGR_I2SSTD_PHILIPS             (0U << SPI_I2S_CFGR_I2SSTD_Pos)
#define SPI_I2S_CFGR_I2SSTD_MSB                 (1U << SPI_I2S_CFGR_I2SSTD_Pos)
#define SPI_I2S_CFGR_I2SSTD_LSB                 (2U << SPI_I2S_CFGR_I2SSTD_Pos)
#define SPI_I2S_CFGR_I2SSTD_PCM                 (3U << SPI_I2S_CFGR_I2SSTD_Pos)
#define SPI_I2S_CFGR_PCMSYNC_Pos                7U
#define SPI_I2S_CFGR_PCMSYNC_Msk                (0x1U << SPI_I2S_CFGR_PCMSYNC_Pos)
#define SPI_I2S_CFGR_PCMSYNC                    SPI_I2S_CFGR_PCMSYNC_Msk
#define SPI_I2S_CFGR_I2SCFG_Pos                 8U
#define SPI_I2S_CFGR_I2SCFG_Msk                 (0x3U << SPI_I2S_CFGR_I2SCFG_Pos)
#define SPI_I2S_CFGR_I2SCFG                     SPI_I2S_CFGR_I2SCFG_Msk
#define SPI_I2S_CFGR_I2SCFG_SLAVETX             (0U << SPI_I2S_CFGR_I2SCFG_Pos)
#define SPI_I2S_CFGR_I2SCFG_SLAVERX             (1U << SPI_I2S_CFGR_I2SCFG_Pos)
#define SPI_I2S_CFGR_I2SCFG_MASTERTX            (2U << SPI_I2S_CFGR_I2SCFG_Pos)
#define SPI_I2S_CFGR_I2SCFG_MASTERRX            (3U << SPI_I2S_CFGR_I2SCFG_Pos)
#define SPI_I2S_CFGR_I2SE_Pos                   10U
#define SPI_I2S_CFGR_I2SE_Msk                   (0x1U << SPI_I2S_CFGR_I2SE_Pos)
#define SPI_I2S_CFGR_I2SE                       SPI_I2S_CFGR_I2SE_Msk
#define SPI_I2S_CFGR_I2SMOD_Pos                 11U
#define SPI_I2S_CFGR_I2SMOD_Msk                 (0x1U << SPI_I2S_CFGR_I2SMOD_Pos)
#define SPI_I2S_CFGR_I2SMOD                     SPI_I2S_CFGR_I2SMOD_Msk

/* SPI_I2SPR */
#define SPI_I2SPR_I2SDIV_Pos                    0U
#define SPI_I2SPR_I2SDIV_Msk                    (0xFFU << SPI_I2SPR_I2SDIV_Pos)
#define SPI_I2SPR_I2SDIV                        SPI_I2SPR_I2SDIV_Msk
#define SPI_I2SPR_ODD_Pos                       8U
#define SPI_I2SPR_ODD_Msk                       (0x1U << SPI_I2SPR_ODD_Pos)
#define SPI_I2SPR_ODD                           SPI_I2SPR_ODD_Msk
#define SPI_I2SPR_MCKOE_Pos                     9U
#define SPI_I2SPR_MCKOE_Msk                     (0x1U << SPI_I2SPR_MCKOE_Pos)
#define SPI_I2SPR_MCKOE                         SPI_I2SPR_MCKOE_Msk

/* SPI_HSCR */
#define SPI_HSCR_HSRXEN_Pos                     0U
#define SPI_HSCR_HSRXEN_Msk                     (0x1U << SPI_HSCR_HSRXEN_Pos)
#define SPI_HSCR_HSRXEN                         SPI_HSCR_HSRXEN_Msk

/*===========================================================================*/
/* TIMER (v3) fields.                                                        */
/*===========================================================================*/

/* ADTM_CTLR1 */
#define ADTM_CTLR1_CEN_Pos                      0U
#define ADTM_CTLR1_CEN_Msk                      (0x1U << ADTM_CTLR1_CEN_Pos)
#define ADTM_CTLR1_CEN                          ADTM_CTLR1_CEN_Msk
#define ADTM_CTLR1_UDIS_Pos                     1U
#define ADTM_CTLR1_UDIS_Msk                     (0x1U << ADTM_CTLR1_UDIS_Pos)
#define ADTM_CTLR1_UDIS                         ADTM_CTLR1_UDIS_Msk
#define ADTM_CTLR1_URS_Pos                      2U
#define ADTM_CTLR1_URS_Msk                      (0x1U << ADTM_CTLR1_URS_Pos)
#define ADTM_CTLR1_URS                          ADTM_CTLR1_URS_Msk
#define ADTM_CTLR1_URS_ANYEVENT                 (0U << ADTM_CTLR1_URS_Pos)
#define ADTM_CTLR1_URS_COUNTERONLY              (1U << ADTM_CTLR1_URS_Pos)
#define ADTM_CTLR1_OPM_Pos                      3U
#define ADTM_CTLR1_OPM_Msk                      (0x1U << ADTM_CTLR1_OPM_Pos)
#define ADTM_CTLR1_OPM                          ADTM_CTLR1_OPM_Msk
#define ADTM_CTLR1_DIR_Pos                      4U
#define ADTM_CTLR1_DIR_Msk                      (0x1U << ADTM_CTLR1_DIR_Pos)
#define ADTM_CTLR1_DIR                          ADTM_CTLR1_DIR_Msk
#define ADTM_CTLR1_DIR_Up                       (0U << ADTM_CTLR1_DIR_Pos)
#define ADTM_CTLR1_DIR_Down                     (1U << ADTM_CTLR1_DIR_Pos)
#define ADTM_CTLR1_CMS_Pos                      5U
#define ADTM_CTLR1_CMS_Msk                      (0x3U << ADTM_CTLR1_CMS_Pos)
#define ADTM_CTLR1_CMS                          ADTM_CTLR1_CMS_Msk
#define ADTM_CTLR1_CMS_EDGEALIGNED              (0U << ADTM_CTLR1_CMS_Pos)
#define ADTM_CTLR1_CMS_CENTERALIGNED1           (1U << ADTM_CTLR1_CMS_Pos)
#define ADTM_CTLR1_CMS_CENTERALIGNED2           (2U << ADTM_CTLR1_CMS_Pos)
#define ADTM_CTLR1_CMS_CENTERALIGNED3           (3U << ADTM_CTLR1_CMS_Pos)
#define ADTM_CTLR1_ARPE_Pos                     7U
#define ADTM_CTLR1_ARPE_Msk                     (0x1U << ADTM_CTLR1_ARPE_Pos)
#define ADTM_CTLR1_ARPE                         ADTM_CTLR1_ARPE_Msk
#define ADTM_CTLR1_CKD_Pos                      8U
#define ADTM_CTLR1_CKD_Msk                      (0x3U << ADTM_CTLR1_CKD_Pos)
#define ADTM_CTLR1_CKD                          ADTM_CTLR1_CKD_Msk
#define ADTM_CTLR1_CKD_Div_1                    (0U << ADTM_CTLR1_CKD_Pos)
#define ADTM_CTLR1_CKD_Div_2                    (1U << ADTM_CTLR1_CKD_Pos)
#define ADTM_CTLR1_CKD_Div_4                    (2U << ADTM_CTLR1_CKD_Pos)
#define ADTM_CTLR1_CAPOV_Pos                    14U
#define ADTM_CTLR1_CAPOV_Msk                    (0x1U << ADTM_CTLR1_CAPOV_Pos)
#define ADTM_CTLR1_CAPOV                        ADTM_CTLR1_CAPOV_Msk
#define ADTM_CTLR1_CAPLVL_Pos                   15U
#define ADTM_CTLR1_CAPLVL_Msk                   (0x1U << ADTM_CTLR1_CAPLVL_Pos)
#define ADTM_CTLR1_CAPLVL                       ADTM_CTLR1_CAPLVL_Msk

/* ADTM_CTLR2 */
#define ADTM_CTLR2_CCPC_Pos                     0U
#define ADTM_CTLR2_CCPC_Msk                     (0x1U << ADTM_CTLR2_CCPC_Pos)
#define ADTM_CTLR2_CCPC                         ADTM_CTLR2_CCPC_Msk
#define ADTM_CTLR2_CCUS_Pos                     2U
#define ADTM_CTLR2_CCUS_Msk                     (0x1U << ADTM_CTLR2_CCUS_Pos)
#define ADTM_CTLR2_CCUS                         ADTM_CTLR2_CCUS_Msk
#define ADTM_CTLR2_CCDS_Pos                     3U
#define ADTM_CTLR2_CCDS_Msk                     (0x1U << ADTM_CTLR2_CCDS_Pos)
#define ADTM_CTLR2_CCDS                         ADTM_CTLR2_CCDS_Msk
#define ADTM_CTLR2_CCDS_ONCOMPARE               (0U << ADTM_CTLR2_CCDS_Pos)
#define ADTM_CTLR2_CCDS_ONUPDATE                (1U << ADTM_CTLR2_CCDS_Pos)
#define ADTM_CTLR2_MMS_Pos                      4U
#define ADTM_CTLR2_MMS_Msk                      (0x7U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS                          ADTM_CTLR2_MMS_Msk
#define ADTM_CTLR2_MMS_Reset                    (0U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Enable                   (1U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Update                   (2U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Compare_Pulse            (3U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Compare_OC1REF           (4U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Compare_OC2REF           (5U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Compare_OC3REF           (6U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_MMS_Compare_OC4REF           (7U << ADTM_CTLR2_MMS_Pos)
#define ADTM_CTLR2_TI1S_Pos                     7U
#define ADTM_CTLR2_TI1S_Msk                     (0x1U << ADTM_CTLR2_TI1S_Pos)
#define ADTM_CTLR2_TI1S                         ADTM_CTLR2_TI1S_Msk
#define ADTM_CTLR2_OIS_Pos(n)                   (8U + ((n) * 2U))
#define ADTM_CTLR2_OIS_Msk(n)                   (0x1U << ADTM_CTLR2_OIS_Pos(n))
#define ADTM_CTLR2_OISN_Pos(n)                  (9U + ((n) * 2U))
#define ADTM_CTLR2_OISN_Msk(n)                  (0x1U << ADTM_CTLR2_OISN_Pos(n))

/* ADTM_SMCFGR */
#define ADTM_SMCFGR_SMS_Pos                     0U
#define ADTM_SMCFGR_SMS_Msk                     (0x7U << ADTM_SMCFGR_SMS_Pos)
#define ADTM_SMCFGR_SMS                         ADTM_SMCFGR_SMS_Msk
#define ADTM_SMCFGR_TS_Pos                      4U
#define ADTM_SMCFGR_TS_Msk                      (0x7U << ADTM_SMCFGR_TS_Pos)
#define ADTM_SMCFGR_TS                          ADTM_SMCFGR_TS_Msk
#define ADTM_SMCFGR_MSM_Pos                     7U
#define ADTM_SMCFGR_MSM_Msk                     (0x1U << ADTM_SMCFGR_MSM_Pos)
#define ADTM_SMCFGR_MSM                         ADTM_SMCFGR_MSM_Msk
#define ADTM_SMCFGR_ETF_Pos                     8U
#define ADTM_SMCFGR_ETF_Msk                     (0xFU << ADTM_SMCFGR_ETF_Pos)
#define ADTM_SMCFGR_ETF                         ADTM_SMCFGR_ETF_Msk
#define ADTM_SMCFGR_ETPS_Pos                    12U
#define ADTM_SMCFGR_ETPS_Msk                    (0x3U << ADTM_SMCFGR_ETPS_Pos)
#define ADTM_SMCFGR_ETPS                        ADTM_SMCFGR_ETPS_Msk
#define ADTM_SMCFGR_ETPS_Div_1                  (0U << ADTM_SMCFGR_ETPS_Pos)
#define ADTM_SMCFGR_ETPS_Div_2                  (1U << ADTM_SMCFGR_ETPS_Pos)
#define ADTM_SMCFGR_ETPS_Div_4                  (2U << ADTM_SMCFGR_ETPS_Pos)
#define ADTM_SMCFGR_ETPS_Div_8                  (3U << ADTM_SMCFGR_ETPS_Pos)
#define ADTM_SMCFGR_ECE_Pos                     14U
#define ADTM_SMCFGR_ECE_Msk                     (0x1U << ADTM_SMCFGR_ECE_Pos)
#define ADTM_SMCFGR_ECE                         ADTM_SMCFGR_ECE_Msk
#define ADTM_SMCFGR_ETP_Pos                     15U
#define ADTM_SMCFGR_ETP_Msk                     (0x1U << ADTM_SMCFGR_ETP_Pos)
#define ADTM_SMCFGR_ETP                         ADTM_SMCFGR_ETP_Msk

/* ADTM_DMAINTENR */
#define ADTM_DMAINTENR_UIE_Pos                  0U
#define ADTM_DMAINTENR_UIE_Msk                  (0x1U << ADTM_DMAINTENR_UIE_Pos)
#define ADTM_DMAINTENR_UIE                      ADTM_DMAINTENR_UIE_Msk
#define ADTM_DMAINTENR_CCIE_Pos(n)              (1U + ((n) * 1U))
#define ADTM_DMAINTENR_CCIE_Msk(n)              (0x1U << ADTM_DMAINTENR_CCIE_Pos(n))
#define ADTM_DMAINTENR_COMIE_Pos                5U
#define ADTM_DMAINTENR_COMIE_Msk                (0x1U << ADTM_DMAINTENR_COMIE_Pos)
#define ADTM_DMAINTENR_COMIE                    ADTM_DMAINTENR_COMIE_Msk
#define ADTM_DMAINTENR_TIE_Pos                  6U
#define ADTM_DMAINTENR_TIE_Msk                  (0x1U << ADTM_DMAINTENR_TIE_Pos)
#define ADTM_DMAINTENR_TIE                      ADTM_DMAINTENR_TIE_Msk
#define ADTM_DMAINTENR_BIE_Pos                  7U
#define ADTM_DMAINTENR_BIE_Msk                  (0x1U << ADTM_DMAINTENR_BIE_Pos)
#define ADTM_DMAINTENR_BIE                      ADTM_DMAINTENR_BIE_Msk
#define ADTM_DMAINTENR_UDE_Pos                  8U
#define ADTM_DMAINTENR_UDE_Msk                  (0x1U << ADTM_DMAINTENR_UDE_Pos)
#define ADTM_DMAINTENR_UDE                      ADTM_DMAINTENR_UDE_Msk
#define ADTM_DMAINTENR_CCDE_Pos(n)              (9U + ((n) * 1U))
#define ADTM_DMAINTENR_CCDE_Msk(n)              (0x1U << ADTM_DMAINTENR_CCDE_Pos(n))
#define ADTM_DMAINTENR_COMDE_Pos                13U
#define ADTM_DMAINTENR_COMDE_Msk                (0x1U << ADTM_DMAINTENR_COMDE_Pos)
#define ADTM_DMAINTENR_COMDE                    ADTM_DMAINTENR_COMDE_Msk
#define ADTM_DMAINTENR_TDE_Pos                  14U
#define ADTM_DMAINTENR_TDE_Msk                  (0x1U << ADTM_DMAINTENR_TDE_Pos)
#define ADTM_DMAINTENR_TDE                      ADTM_DMAINTENR_TDE_Msk

/* ADTM_INTFR */
#define ADTM_INTFR_UIF_Pos                      0U
#define ADTM_INTFR_UIF_Msk                      (0x1U << ADTM_INTFR_UIF_Pos)
#define ADTM_INTFR_UIF                          ADTM_INTFR_UIF_Msk
#define ADTM_INTFR_CCIF_Pos(n)                  (1U + ((n) * 1U))
#define ADTM_INTFR_CCIF_Msk(n)                  (0x1U << ADTM_INTFR_CCIF_Pos(n))
#define ADTM_INTFR_COMIF_Pos                    5U
#define ADTM_INTFR_COMIF_Msk                    (0x1U << ADTM_INTFR_COMIF_Pos)
#define ADTM_INTFR_COMIF                        ADTM_INTFR_COMIF_Msk
#define ADTM_INTFR_TIF_Pos                      6U
#define ADTM_INTFR_TIF_Msk                      (0x1U << ADTM_INTFR_TIF_Pos)
#define ADTM_INTFR_TIF                          ADTM_INTFR_TIF_Msk
#define ADTM_INTFR_BIF_Pos                      7U
#define ADTM_INTFR_BIF_Msk                      (0x1U << ADTM_INTFR_BIF_Pos)
#define ADTM_INTFR_BIF                          ADTM_INTFR_BIF_Msk
#define ADTM_INTFR_CCOF_Pos(n)                  (9U + ((n) * 1U))
#define ADTM_INTFR_CCOF_Msk(n)                  (0x1U << ADTM_INTFR_CCOF_Pos(n))

/* ADTM_SWEVGR */
#define ADTM_SWEVGR_UG_Pos                      0U
#define ADTM_SWEVGR_UG_Msk                      (0x1U << ADTM_SWEVGR_UG_Pos)
#define ADTM_SWEVGR_UG                          ADTM_SWEVGR_UG_Msk
#define ADTM_SWEVGR_CCG_Pos(n)                  (1U + ((n) * 1U))
#define ADTM_SWEVGR_CCG_Msk(n)                  (0x1U << ADTM_SWEVGR_CCG_Pos(n))
#define ADTM_SWEVGR_COMG_Pos                    5U
#define ADTM_SWEVGR_COMG_Msk                    (0x1U << ADTM_SWEVGR_COMG_Pos)
#define ADTM_SWEVGR_COMG                        ADTM_SWEVGR_COMG_Msk
#define ADTM_SWEVGR_TG_Pos                      6U
#define ADTM_SWEVGR_TG_Msk                      (0x1U << ADTM_SWEVGR_TG_Pos)
#define ADTM_SWEVGR_TG                          ADTM_SWEVGR_TG_Msk
#define ADTM_SWEVGR_BG_Pos                      7U
#define ADTM_SWEVGR_BG_Msk                      (0x1U << ADTM_SWEVGR_BG_Pos)
#define ADTM_SWEVGR_BG                          ADTM_SWEVGR_BG_Msk

/* ADTM_CHCTLR_Input */
#define ADTM_CHCTLR_Input_CCS_Pos(n)            (0U + ((n) * 8U))
#define ADTM_CHCTLR_Input_CCS_Msk(n)            (0x3U << ADTM_CHCTLR_Input_CCS_Pos(n))
#define ADTM_CHCTLR_Input_ICPSC_Pos(n)          (2U + ((n) * 8U))
#define ADTM_CHCTLR_Input_ICPSC_Msk(n)          (0x3U << ADTM_CHCTLR_Input_ICPSC_Pos(n))
#define ADTM_CHCTLR_Input_ICF_Pos(n)            (4U + ((n) * 8U))
#define ADTM_CHCTLR_Input_ICF_Msk(n)            (0xFU << ADTM_CHCTLR_Input_ICF_Pos(n))

/* ADTM_CHCTLR_Output */
#define ADTM_CHCTLR_Output_CCS_Pos(n)           (0U + ((n) * 8U))
#define ADTM_CHCTLR_Output_CCS_Msk(n)           (0x3U << ADTM_CHCTLR_Output_CCS_Pos(n))
#define ADTM_CHCTLR_Output_IOCFE_Pos(n)         (2U + ((n) * 8U))
#define ADTM_CHCTLR_Output_IOCFE_Msk(n)         (0x1U << ADTM_CHCTLR_Output_IOCFE_Pos(n))
#define ADTM_CHCTLR_Output_OCPE_Pos(n)          (3U + ((n) * 8U))
#define ADTM_CHCTLR_Output_OCPE_Msk(n)          (0x1U << ADTM_CHCTLR_Output_OCPE_Pos(n))
#define ADTM_CHCTLR_Output_OCM_Pos(n)           (4U + ((n) * 8U))
#define ADTM_CHCTLR_Output_OCM_Msk(n)           (0x7U << ADTM_CHCTLR_Output_OCM_Pos(n))
#define ADTM_CHCTLR_Output_OCCE_Pos(n)          (7U + ((n) * 8U))
#define ADTM_CHCTLR_Output_OCCE_Msk(n)          (0x1U << ADTM_CHCTLR_Output_OCCE_Pos(n))

/* ADTM_CCER */
#define ADTM_CCER_CCE_Pos(n)                    (0U + ((n) * 4U))
#define ADTM_CCER_CCE_Msk(n)                    (0x1U << ADTM_CCER_CCE_Pos(n))
#define ADTM_CCER_CCP_Pos(n)                    (1U + ((n) * 4U))
#define ADTM_CCER_CCP_Msk(n)                    (0x1U << ADTM_CCER_CCP_Pos(n))
#define ADTM_CCER_CCNE_Pos(n)                   (2U + ((n) * 4U))
#define ADTM_CCER_CCNE_Msk(n)                   (0x1U << ADTM_CCER_CCNE_Pos(n))
#define ADTM_CCER_CCNP_Pos(n)                   (3U + ((n) * 4U))
#define ADTM_CCER_CCNP_Msk(n)                   (0x1U << ADTM_CCER_CCNP_Pos(n))

/* ADTM_RPTCR */
#define ADTM_RPTCR_RPTCR_Pos                    0U
#define ADTM_RPTCR_RPTCR_Msk                    (0xFFU << ADTM_RPTCR_RPTCR_Pos)
#define ADTM_RPTCR_RPTCR                        ADTM_RPTCR_RPTCR_Msk

/* ADTM_BDTR */
#define ADTM_BDTR_DTG_Pos                       0U
#define ADTM_BDTR_DTG_Msk                       (0xFFU << ADTM_BDTR_DTG_Pos)
#define ADTM_BDTR_DTG                           ADTM_BDTR_DTG_Msk
#define ADTM_BDTR_LOCK_Pos                      8U
#define ADTM_BDTR_LOCK_Msk                      (0x3U << ADTM_BDTR_LOCK_Pos)
#define ADTM_BDTR_LOCK                          ADTM_BDTR_LOCK_Msk
#define ADTM_BDTR_OSSI_Pos                      10U
#define ADTM_BDTR_OSSI_Msk                      (0x1U << ADTM_BDTR_OSSI_Pos)
#define ADTM_BDTR_OSSI                          ADTM_BDTR_OSSI_Msk
#define ADTM_BDTR_OSSR_Pos                      11U
#define ADTM_BDTR_OSSR_Msk                      (0x1U << ADTM_BDTR_OSSR_Pos)
#define ADTM_BDTR_OSSR                          ADTM_BDTR_OSSR_Msk
#define ADTM_BDTR_BKE_Pos                       12U
#define ADTM_BDTR_BKE_Msk                       (0x1U << ADTM_BDTR_BKE_Pos)
#define ADTM_BDTR_BKE                           ADTM_BDTR_BKE_Msk
#define ADTM_BDTR_BKP_Pos                       13U
#define ADTM_BDTR_BKP_Msk                       (0x1U << ADTM_BDTR_BKP_Pos)
#define ADTM_BDTR_BKP                           ADTM_BDTR_BKP_Msk
#define ADTM_BDTR_AOE_Pos                       14U
#define ADTM_BDTR_AOE_Msk                       (0x1U << ADTM_BDTR_AOE_Pos)
#define ADTM_BDTR_AOE                           ADTM_BDTR_AOE_Msk
#define ADTM_BDTR_MOE_Pos                       15U
#define ADTM_BDTR_MOE_Msk                       (0x1U << ADTM_BDTR_MOE_Pos)
#define ADTM_BDTR_MOE                           ADTM_BDTR_MOE_Msk

/* ADTM_DMACFGR */
#define ADTM_DMACFGR_DBA_Pos                    0U
#define ADTM_DMACFGR_DBA_Msk                    (0x1FU << ADTM_DMACFGR_DBA_Pos)
#define ADTM_DMACFGR_DBA                        ADTM_DMACFGR_DBA_Msk
#define ADTM_DMACFGR_DBL_Pos                    8U
#define ADTM_DMACFGR_DBL_Msk                    (0x1FU << ADTM_DMACFGR_DBL_Pos)
#define ADTM_DMACFGR_DBL                        ADTM_DMACFGR_DBL_Msk

/* ADTM_DMAADR */
#define ADTM_DMAADR_DMAADR_Pos                  0U
#define ADTM_DMAADR_DMAADR_Msk                  (0xFFFFU << ADTM_DMAADR_DMAADR_Pos)
#define ADTM_DMAADR_DMAADR                      ADTM_DMAADR_DMAADR_Msk

/* ADTM_SPEC */
#define ADTM_SPEC_PWM_EN_Pos(n)                 (0U + ((n) * 1U))
#define ADTM_SPEC_PWM_EN_Msk(n)                 (0x1U << ADTM_SPEC_PWM_EN_Pos(n))
#define ADTM_SPEC_PWM_OC_Pos(n)                 (4U + ((n) * 1U))
#define ADTM_SPEC_PWM_OC_Msk(n)                 (0x1U << ADTM_SPEC_PWM_OC_Pos(n))
#define ADTM_SPEC_TOGGLE_Pos                    15U
#define ADTM_SPEC_TOGGLE_Msk                    (0x1U << ADTM_SPEC_TOGGLE_Pos)
#define ADTM_SPEC_TOGGLE                        ADTM_SPEC_TOGGLE_Msk

/* GPTM_CTLR1 */
#define GPTM_CTLR1_CEN_Pos                      0U
#define GPTM_CTLR1_CEN_Msk                      (0x1U << GPTM_CTLR1_CEN_Pos)
#define GPTM_CTLR1_CEN                          GPTM_CTLR1_CEN_Msk
#define GPTM_CTLR1_UDIS_Pos                     1U
#define GPTM_CTLR1_UDIS_Msk                     (0x1U << GPTM_CTLR1_UDIS_Pos)
#define GPTM_CTLR1_UDIS                         GPTM_CTLR1_UDIS_Msk
#define GPTM_CTLR1_URS_Pos                      2U
#define GPTM_CTLR1_URS_Msk                      (0x1U << GPTM_CTLR1_URS_Pos)
#define GPTM_CTLR1_URS                          GPTM_CTLR1_URS_Msk
#define GPTM_CTLR1_URS_ANYEVENT                 (0U << GPTM_CTLR1_URS_Pos)
#define GPTM_CTLR1_URS_COUNTERONLY              (1U << GPTM_CTLR1_URS_Pos)
#define GPTM_CTLR1_OPM_Pos                      3U
#define GPTM_CTLR1_OPM_Msk                      (0x1U << GPTM_CTLR1_OPM_Pos)
#define GPTM_CTLR1_OPM                          GPTM_CTLR1_OPM_Msk
#define GPTM_CTLR1_DIR_Pos                      4U
#define GPTM_CTLR1_DIR_Msk                      (0x1U << GPTM_CTLR1_DIR_Pos)
#define GPTM_CTLR1_DIR                          GPTM_CTLR1_DIR_Msk
#define GPTM_CTLR1_DIR_Up                       (0U << GPTM_CTLR1_DIR_Pos)
#define GPTM_CTLR1_DIR_Down                     (1U << GPTM_CTLR1_DIR_Pos)
#define GPTM_CTLR1_CMS_Pos                      5U
#define GPTM_CTLR1_CMS_Msk                      (0x3U << GPTM_CTLR1_CMS_Pos)
#define GPTM_CTLR1_CMS                          GPTM_CTLR1_CMS_Msk
#define GPTM_CTLR1_CMS_EDGEALIGNED              (0U << GPTM_CTLR1_CMS_Pos)
#define GPTM_CTLR1_CMS_CENTERALIGNED1           (1U << GPTM_CTLR1_CMS_Pos)
#define GPTM_CTLR1_CMS_CENTERALIGNED2           (2U << GPTM_CTLR1_CMS_Pos)
#define GPTM_CTLR1_CMS_CENTERALIGNED3           (3U << GPTM_CTLR1_CMS_Pos)
#define GPTM_CTLR1_ARPE_Pos                     7U
#define GPTM_CTLR1_ARPE_Msk                     (0x1U << GPTM_CTLR1_ARPE_Pos)
#define GPTM_CTLR1_ARPE                         GPTM_CTLR1_ARPE_Msk
#define GPTM_CTLR1_CKD_Pos                      8U
#define GPTM_CTLR1_CKD_Msk                      (0x3U << GPTM_CTLR1_CKD_Pos)
#define GPTM_CTLR1_CKD                          GPTM_CTLR1_CKD_Msk
#define GPTM_CTLR1_CKD_Div_1                    (0U << GPTM_CTLR1_CKD_Pos)
#define GPTM_CTLR1_CKD_Div_2                    (1U << GPTM_CTLR1_CKD_Pos)
#define GPTM_CTLR1_CKD_Div_4                    (2U << GPTM_CTLR1_CKD_Pos)
#define GPTM_CTLR1_CAPOV_Pos                    14U
#define GPTM_CTLR1_CAPOV_Msk                    (0x1U << GPTM_CTLR1_CAPOV_Pos)
#define GPTM_CTLR1_CAPOV                        GPTM_CTLR1_CAPOV_Msk
#define GPTM_CTLR1_CAPLVL_Pos                   15U
#define GPTM_CTLR1_CAPLVL_Msk                   (0x1U << GPTM_CTLR1_CAPLVL_Pos)
#define GPTM_CTLR1_CAPLVL                       GPTM_CTLR1_CAPLVL_Msk

/* GPTM_CTLR2 */
#define GPTM_CTLR2_CCPC_Pos                     0U
#define GPTM_CTLR2_CCPC_Msk                     (0x1U << GPTM_CTLR2_CCPC_Pos)
#define GPTM_CTLR2_CCPC                         GPTM_CTLR2_CCPC_Msk
#define GPTM_CTLR2_CCUS_Pos                     2U
#define GPTM_CTLR2_CCUS_Msk                     (0x1U << GPTM_CTLR2_CCUS_Pos)
#define GPTM_CTLR2_CCUS                         GPTM_CTLR2_CCUS_Msk
#define GPTM_CTLR2_CCDS_Pos                     3U
#define GPTM_CTLR2_CCDS_Msk                     (0x1U << GPTM_CTLR2_CCDS_Pos)
#define GPTM_CTLR2_CCDS                         GPTM_CTLR2_CCDS_Msk
#define GPTM_CTLR2_CCDS_ONCOMPARE               (0U << GPTM_CTLR2_CCDS_Pos)
#define GPTM_CTLR2_CCDS_ONUPDATE                (1U << GPTM_CTLR2_CCDS_Pos)
#define GPTM_CTLR2_MMS_Pos                      4U
#define GPTM_CTLR2_MMS_Msk                      (0x7U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS                          GPTM_CTLR2_MMS_Msk
#define GPTM_CTLR2_MMS_Reset                    (0U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Enable                   (1U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Update                   (2U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Compare_Pulse            (3U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Compare_OC1REF           (4U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Compare_OC2REF           (5U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Compare_OC3REF           (6U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_MMS_Compare_OC4REF           (7U << GPTM_CTLR2_MMS_Pos)
#define GPTM_CTLR2_TI1S_Pos                     7U
#define GPTM_CTLR2_TI1S_Msk                     (0x1U << GPTM_CTLR2_TI1S_Pos)
#define GPTM_CTLR2_TI1S                         GPTM_CTLR2_TI1S_Msk
#define GPTM_CTLR2_OIS_Pos(n)                   (8U + ((n) * 2U))
#define GPTM_CTLR2_OIS_Msk(n)                   (0x1U << GPTM_CTLR2_OIS_Pos(n))
#define GPTM_CTLR2_OISN_Pos(n)                  (9U + ((n) * 2U))
#define GPTM_CTLR2_OISN_Msk(n)                  (0x1U << GPTM_CTLR2_OISN_Pos(n))

/* GPTM_SMCFGR */
#define GPTM_SMCFGR_SMS_Pos                     0U
#define GPTM_SMCFGR_SMS_Msk                     (0x7U << GPTM_SMCFGR_SMS_Pos)
#define GPTM_SMCFGR_SMS                         GPTM_SMCFGR_SMS_Msk
#define GPTM_SMCFGR_TS_Pos                      4U
#define GPTM_SMCFGR_TS_Msk                      (0x7U << GPTM_SMCFGR_TS_Pos)
#define GPTM_SMCFGR_TS                          GPTM_SMCFGR_TS_Msk
#define GPTM_SMCFGR_MSM_Pos                     7U
#define GPTM_SMCFGR_MSM_Msk                     (0x1U << GPTM_SMCFGR_MSM_Pos)
#define GPTM_SMCFGR_MSM                         GPTM_SMCFGR_MSM_Msk
#define GPTM_SMCFGR_ETF_Pos                     8U
#define GPTM_SMCFGR_ETF_Msk                     (0xFU << GPTM_SMCFGR_ETF_Pos)
#define GPTM_SMCFGR_ETF                         GPTM_SMCFGR_ETF_Msk
#define GPTM_SMCFGR_ETPS_Pos                    12U
#define GPTM_SMCFGR_ETPS_Msk                    (0x3U << GPTM_SMCFGR_ETPS_Pos)
#define GPTM_SMCFGR_ETPS                        GPTM_SMCFGR_ETPS_Msk
#define GPTM_SMCFGR_ETPS_Div_1                  (0U << GPTM_SMCFGR_ETPS_Pos)
#define GPTM_SMCFGR_ETPS_Div_2                  (1U << GPTM_SMCFGR_ETPS_Pos)
#define GPTM_SMCFGR_ETPS_Div_4                  (2U << GPTM_SMCFGR_ETPS_Pos)
#define GPTM_SMCFGR_ETPS_Div_8                  (3U << GPTM_SMCFGR_ETPS_Pos)
#define GPTM_SMCFGR_ECE_Pos                     14U
#define GPTM_SMCFGR_ECE_Msk                     (0x1U << GPTM_SMCFGR_ECE_Pos)
#define GPTM_SMCFGR_ECE                         GPTM_SMCFGR_ECE_Msk
#define GPTM_SMCFGR_ETP_Pos                     15U
#define GPTM_SMCFGR_ETP_Msk                     (0x1U << GPTM_SMCFGR_ETP_Pos)
#define GPTM_SMCFGR_ETP                         GPTM_SMCFGR_ETP_Msk

/* GPTM_DMAINTENR */
#define GPTM_DMAINTENR_UIE_Pos                  0U
#define GPTM_DMAINTENR_UIE_Msk                  (0x1U << GPTM_DMAINTENR_UIE_Pos)
#define GPTM_DMAINTENR_UIE                      GPTM_DMAINTENR_UIE_Msk
#define GPTM_DMAINTENR_CCIE_Pos(n)              (1U + ((n) * 1U))
#define GPTM_DMAINTENR_CCIE_Msk(n)              (0x1U << GPTM_DMAINTENR_CCIE_Pos(n))
#define GPTM_DMAINTENR_COMIE_Pos                5U
#define GPTM_DMAINTENR_COMIE_Msk                (0x1U << GPTM_DMAINTENR_COMIE_Pos)
#define GPTM_DMAINTENR_COMIE                    GPTM_DMAINTENR_COMIE_Msk
#define GPTM_DMAINTENR_TIE_Pos                  6U
#define GPTM_DMAINTENR_TIE_Msk                  (0x1U << GPTM_DMAINTENR_TIE_Pos)
#define GPTM_DMAINTENR_TIE                      GPTM_DMAINTENR_TIE_Msk
#define GPTM_DMAINTENR_BIE_Pos                  7U
#define GPTM_DMAINTENR_BIE_Msk                  (0x1U << GPTM_DMAINTENR_BIE_Pos)
#define GPTM_DMAINTENR_BIE                      GPTM_DMAINTENR_BIE_Msk
#define GPTM_DMAINTENR_UDE_Pos                  8U
#define GPTM_DMAINTENR_UDE_Msk                  (0x1U << GPTM_DMAINTENR_UDE_Pos)
#define GPTM_DMAINTENR_UDE                      GPTM_DMAINTENR_UDE_Msk
#define GPTM_DMAINTENR_CCDE_Pos(n)              (9U + ((n) * 1U))
#define GPTM_DMAINTENR_CCDE_Msk(n)              (0x1U << GPTM_DMAINTENR_CCDE_Pos(n))
#define GPTM_DMAINTENR_COMDE_Pos                13U
#define GPTM_DMAINTENR_COMDE_Msk                (0x1U << GPTM_DMAINTENR_COMDE_Pos)
#define GPTM_DMAINTENR_COMDE                    GPTM_DMAINTENR_COMDE_Msk
#define GPTM_DMAINTENR_TDE_Pos                  14U
#define GPTM_DMAINTENR_TDE_Msk                  (0x1U << GPTM_DMAINTENR_TDE_Pos)
#define GPTM_DMAINTENR_TDE                      GPTM_DMAINTENR_TDE_Msk

/* GPTM_INTFR */
#define GPTM_INTFR_UIF_Pos                      0U
#define GPTM_INTFR_UIF_Msk                      (0x1U << GPTM_INTFR_UIF_Pos)
#define GPTM_INTFR_UIF                          GPTM_INTFR_UIF_Msk
#define GPTM_INTFR_CCIF_Pos(n)                  (1U + ((n) * 1U))
#define GPTM_INTFR_CCIF_Msk(n)                  (0x1U << GPTM_INTFR_CCIF_Pos(n))
#define GPTM_INTFR_COMIF_Pos                    5U
#define GPTM_INTFR_COMIF_Msk                    (0x1U << GPTM_INTFR_COMIF_Pos)
#define GPTM_INTFR_COMIF                        GPTM_INTFR_COMIF_Msk
#define GPTM_INTFR_TIF_Pos                      6U
#define GPTM_INTFR_TIF_Msk                      (0x1U << GPTM_INTFR_TIF_Pos)
#define GPTM_INTFR_TIF                          GPTM_INTFR_TIF_Msk
#define GPTM_INTFR_BIF_Pos                      7U
#define GPTM_INTFR_BIF_Msk                      (0x1U << GPTM_INTFR_BIF_Pos)
#define GPTM_INTFR_BIF                          GPTM_INTFR_BIF_Msk
#define GPTM_INTFR_CCOF_Pos(n)                  (9U + ((n) * 1U))
#define GPTM_INTFR_CCOF_Msk(n)                  (0x1U << GPTM_INTFR_CCOF_Pos(n))

/* GPTM_SWEVGR */
#define GPTM_SWEVGR_UG_Pos                      0U
#define GPTM_SWEVGR_UG_Msk                      (0x1U << GPTM_SWEVGR_UG_Pos)
#define GPTM_SWEVGR_UG                          GPTM_SWEVGR_UG_Msk
#define GPTM_SWEVGR_CCG_Pos(n)                  (1U + ((n) * 1U))
#define GPTM_SWEVGR_CCG_Msk(n)                  (0x1U << GPTM_SWEVGR_CCG_Pos(n))
#define GPTM_SWEVGR_COMG_Pos                    5U
#define GPTM_SWEVGR_COMG_Msk                    (0x1U << GPTM_SWEVGR_COMG_Pos)
#define GPTM_SWEVGR_COMG                        GPTM_SWEVGR_COMG_Msk
#define GPTM_SWEVGR_TG_Pos                      6U
#define GPTM_SWEVGR_TG_Msk                      (0x1U << GPTM_SWEVGR_TG_Pos)
#define GPTM_SWEVGR_TG                          GPTM_SWEVGR_TG_Msk
#define GPTM_SWEVGR_BG_Pos                      7U
#define GPTM_SWEVGR_BG_Msk                      (0x1U << GPTM_SWEVGR_BG_Pos)
#define GPTM_SWEVGR_BG                          GPTM_SWEVGR_BG_Msk

/* GPTM_CHCTLR_Input */
#define GPTM_CHCTLR_Input_CCS_Pos(n)            (0U + ((n) * 8U))
#define GPTM_CHCTLR_Input_CCS_Msk(n)            (0x3U << GPTM_CHCTLR_Input_CCS_Pos(n))
#define GPTM_CHCTLR_Input_ICPSC_Pos(n)          (2U + ((n) * 8U))
#define GPTM_CHCTLR_Input_ICPSC_Msk(n)          (0x3U << GPTM_CHCTLR_Input_ICPSC_Pos(n))
#define GPTM_CHCTLR_Input_ICF_Pos(n)            (4U + ((n) * 8U))
#define GPTM_CHCTLR_Input_ICF_Msk(n)            (0xFU << GPTM_CHCTLR_Input_ICF_Pos(n))

/* GPTM_CHCTLR_Output */
#define GPTM_CHCTLR_Output_CCS_Pos(n)           (0U + ((n) * 8U))
#define GPTM_CHCTLR_Output_CCS_Msk(n)           (0x3U << GPTM_CHCTLR_Output_CCS_Pos(n))
#define GPTM_CHCTLR_Output_IOCFE_Pos(n)         (2U + ((n) * 8U))
#define GPTM_CHCTLR_Output_IOCFE_Msk(n)         (0x1U << GPTM_CHCTLR_Output_IOCFE_Pos(n))
#define GPTM_CHCTLR_Output_OCPE_Pos(n)          (3U + ((n) * 8U))
#define GPTM_CHCTLR_Output_OCPE_Msk(n)          (0x1U << GPTM_CHCTLR_Output_OCPE_Pos(n))
#define GPTM_CHCTLR_Output_OCM_Pos(n)           (4U + ((n) * 8U))
#define GPTM_CHCTLR_Output_OCM_Msk(n)           (0x7U << GPTM_CHCTLR_Output_OCM_Pos(n))
#define GPTM_CHCTLR_Output_OCCE_Pos(n)          (7U + ((n) * 8U))
#define GPTM_CHCTLR_Output_OCCE_Msk(n)          (0x1U << GPTM_CHCTLR_Output_OCCE_Pos(n))

/* GPTM_CCER */
#define GPTM_CCER_CCE_Pos(n)                    (0U + ((n) * 4U))
#define GPTM_CCER_CCE_Msk(n)                    (0x1U << GPTM_CCER_CCE_Pos(n))
#define GPTM_CCER_CCP_Pos(n)                    (1U + ((n) * 4U))
#define GPTM_CCER_CCP_Msk(n)                    (0x1U << GPTM_CCER_CCP_Pos(n))
#define GPTM_CCER_CCNE_Pos(n)                   (2U + ((n) * 4U))
#define GPTM_CCER_CCNE_Msk(n)                   (0x1U << GPTM_CCER_CCNE_Pos(n))
#define GPTM_CCER_CCNP_Pos(n)                   (3U + ((n) * 4U))
#define GPTM_CCER_CCNP_Msk(n)                   (0x1U << GPTM_CCER_CCNP_Pos(n))

/* GPTM_DMACFGR */
#define GPTM_DMACFGR_DBA_Pos                    0U
#define GPTM_DMACFGR_DBA_Msk                    (0x1FU << GPTM_DMACFGR_DBA_Pos)
#define GPTM_DMACFGR_DBA                        GPTM_DMACFGR_DBA_Msk
#define GPTM_DMACFGR_DBL_Pos                    8U
#define GPTM_DMACFGR_DBL_Msk                    (0x1FU << GPTM_DMACFGR_DBL_Pos)
#define GPTM_DMACFGR_DBL                        GPTM_DMACFGR_DBL_Msk

/* GPTM_DMAADR */
#define GPTM_DMAADR_DMAADR_Pos                  0U
#define GPTM_DMAADR_DMAADR_Msk                  (0xFFFFU << GPTM_DMAADR_DMAADR_Pos)
#define GPTM_DMAADR_DMAADR                      GPTM_DMAADR_DMAADR_Msk

/* GPTM32_CTLR1 */
#define GPTM32_CTLR1_CEN_Pos                    0U
#define GPTM32_CTLR1_CEN_Msk                    (0x1U << GPTM32_CTLR1_CEN_Pos)
#define GPTM32_CTLR1_CEN                        GPTM32_CTLR1_CEN_Msk
#define GPTM32_CTLR1_UDIS_Pos                   1U
#define GPTM32_CTLR1_UDIS_Msk                   (0x1U << GPTM32_CTLR1_UDIS_Pos)
#define GPTM32_CTLR1_UDIS                       GPTM32_CTLR1_UDIS_Msk
#define GPTM32_CTLR1_URS_Pos                    2U
#define GPTM32_CTLR1_URS_Msk                    (0x1U << GPTM32_CTLR1_URS_Pos)
#define GPTM32_CTLR1_URS                        GPTM32_CTLR1_URS_Msk
#define GPTM32_CTLR1_URS_ANYEVENT               (0U << GPTM32_CTLR1_URS_Pos)
#define GPTM32_CTLR1_URS_COUNTERONLY            (1U << GPTM32_CTLR1_URS_Pos)
#define GPTM32_CTLR1_OPM_Pos                    3U
#define GPTM32_CTLR1_OPM_Msk                    (0x1U << GPTM32_CTLR1_OPM_Pos)
#define GPTM32_CTLR1_OPM                        GPTM32_CTLR1_OPM_Msk
#define GPTM32_CTLR1_DIR_Pos                    4U
#define GPTM32_CTLR1_DIR_Msk                    (0x1U << GPTM32_CTLR1_DIR_Pos)
#define GPTM32_CTLR1_DIR                        GPTM32_CTLR1_DIR_Msk
#define GPTM32_CTLR1_DIR_Up                     (0U << GPTM32_CTLR1_DIR_Pos)
#define GPTM32_CTLR1_DIR_Down                   (1U << GPTM32_CTLR1_DIR_Pos)
#define GPTM32_CTLR1_CMS_Pos                    5U
#define GPTM32_CTLR1_CMS_Msk                    (0x3U << GPTM32_CTLR1_CMS_Pos)
#define GPTM32_CTLR1_CMS                        GPTM32_CTLR1_CMS_Msk
#define GPTM32_CTLR1_CMS_EDGEALIGNED            (0U << GPTM32_CTLR1_CMS_Pos)
#define GPTM32_CTLR1_CMS_CENTERALIGNED1         (1U << GPTM32_CTLR1_CMS_Pos)
#define GPTM32_CTLR1_CMS_CENTERALIGNED2         (2U << GPTM32_CTLR1_CMS_Pos)
#define GPTM32_CTLR1_CMS_CENTERALIGNED3         (3U << GPTM32_CTLR1_CMS_Pos)
#define GPTM32_CTLR1_ARPE_Pos                   7U
#define GPTM32_CTLR1_ARPE_Msk                   (0x1U << GPTM32_CTLR1_ARPE_Pos)
#define GPTM32_CTLR1_ARPE                       GPTM32_CTLR1_ARPE_Msk
#define GPTM32_CTLR1_CKD_Pos                    8U
#define GPTM32_CTLR1_CKD_Msk                    (0x3U << GPTM32_CTLR1_CKD_Pos)
#define GPTM32_CTLR1_CKD                        GPTM32_CTLR1_CKD_Msk
#define GPTM32_CTLR1_CKD_Div_1                  (0U << GPTM32_CTLR1_CKD_Pos)
#define GPTM32_CTLR1_CKD_Div_2                  (1U << GPTM32_CTLR1_CKD_Pos)
#define GPTM32_CTLR1_CKD_Div_4                  (2U << GPTM32_CTLR1_CKD_Pos)
#define GPTM32_CTLR1_CAPOV_Pos                  14U
#define GPTM32_CTLR1_CAPOV_Msk                  (0x1U << GPTM32_CTLR1_CAPOV_Pos)
#define GPTM32_CTLR1_CAPOV                      GPTM32_CTLR1_CAPOV_Msk
#define GPTM32_CTLR1_CAPLVL_Pos                 15U
#define GPTM32_CTLR1_CAPLVL_Msk                 (0x1U << GPTM32_CTLR1_CAPLVL_Pos)
#define GPTM32_CTLR1_CAPLVL                     GPTM32_CTLR1_CAPLVL_Msk

/* GPTM32_CTLR2 */
#define GPTM32_CTLR2_CCPC_Pos                   0U
#define GPTM32_CTLR2_CCPC_Msk                   (0x1U << GPTM32_CTLR2_CCPC_Pos)
#define GPTM32_CTLR2_CCPC                       GPTM32_CTLR2_CCPC_Msk
#define GPTM32_CTLR2_CCUS_Pos                   2U
#define GPTM32_CTLR2_CCUS_Msk                   (0x1U << GPTM32_CTLR2_CCUS_Pos)
#define GPTM32_CTLR2_CCUS                       GPTM32_CTLR2_CCUS_Msk
#define GPTM32_CTLR2_CCDS_Pos                   3U
#define GPTM32_CTLR2_CCDS_Msk                   (0x1U << GPTM32_CTLR2_CCDS_Pos)
#define GPTM32_CTLR2_CCDS                       GPTM32_CTLR2_CCDS_Msk
#define GPTM32_CTLR2_CCDS_ONCOMPARE             (0U << GPTM32_CTLR2_CCDS_Pos)
#define GPTM32_CTLR2_CCDS_ONUPDATE              (1U << GPTM32_CTLR2_CCDS_Pos)
#define GPTM32_CTLR2_MMS_Pos                    4U
#define GPTM32_CTLR2_MMS_Msk                    (0x7U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS                        GPTM32_CTLR2_MMS_Msk
#define GPTM32_CTLR2_MMS_Reset                  (0U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Enable                 (1U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Update                 (2U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Compare_Pulse          (3U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Compare_OC1REF         (4U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Compare_OC2REF         (5U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Compare_OC3REF         (6U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_MMS_Compare_OC4REF         (7U << GPTM32_CTLR2_MMS_Pos)
#define GPTM32_CTLR2_TI1S_Pos                   7U
#define GPTM32_CTLR2_TI1S_Msk                   (0x1U << GPTM32_CTLR2_TI1S_Pos)
#define GPTM32_CTLR2_TI1S                       GPTM32_CTLR2_TI1S_Msk
#define GPTM32_CTLR2_OIS_Pos(n)                 (8U + ((n) * 2U))
#define GPTM32_CTLR2_OIS_Msk(n)                 (0x1U << GPTM32_CTLR2_OIS_Pos(n))
#define GPTM32_CTLR2_OISN_Pos(n)                (9U + ((n) * 2U))
#define GPTM32_CTLR2_OISN_Msk(n)                (0x1U << GPTM32_CTLR2_OISN_Pos(n))

/* GPTM32_SMCFGR */
#define GPTM32_SMCFGR_SMS_Pos                   0U
#define GPTM32_SMCFGR_SMS_Msk                   (0x7U << GPTM32_SMCFGR_SMS_Pos)
#define GPTM32_SMCFGR_SMS                       GPTM32_SMCFGR_SMS_Msk
#define GPTM32_SMCFGR_TS_Pos                    4U
#define GPTM32_SMCFGR_TS_Msk                    (0x7U << GPTM32_SMCFGR_TS_Pos)
#define GPTM32_SMCFGR_TS                        GPTM32_SMCFGR_TS_Msk
#define GPTM32_SMCFGR_MSM_Pos                   7U
#define GPTM32_SMCFGR_MSM_Msk                   (0x1U << GPTM32_SMCFGR_MSM_Pos)
#define GPTM32_SMCFGR_MSM                       GPTM32_SMCFGR_MSM_Msk
#define GPTM32_SMCFGR_ETF_Pos                   8U
#define GPTM32_SMCFGR_ETF_Msk                   (0xFU << GPTM32_SMCFGR_ETF_Pos)
#define GPTM32_SMCFGR_ETF                       GPTM32_SMCFGR_ETF_Msk
#define GPTM32_SMCFGR_ETPS_Pos                  12U
#define GPTM32_SMCFGR_ETPS_Msk                  (0x3U << GPTM32_SMCFGR_ETPS_Pos)
#define GPTM32_SMCFGR_ETPS                      GPTM32_SMCFGR_ETPS_Msk
#define GPTM32_SMCFGR_ETPS_Div_1                (0U << GPTM32_SMCFGR_ETPS_Pos)
#define GPTM32_SMCFGR_ETPS_Div_2                (1U << GPTM32_SMCFGR_ETPS_Pos)
#define GPTM32_SMCFGR_ETPS_Div_4                (2U << GPTM32_SMCFGR_ETPS_Pos)
#define GPTM32_SMCFGR_ETPS_Div_8                (3U << GPTM32_SMCFGR_ETPS_Pos)
#define GPTM32_SMCFGR_ECE_Pos                   14U
#define GPTM32_SMCFGR_ECE_Msk                   (0x1U << GPTM32_SMCFGR_ECE_Pos)
#define GPTM32_SMCFGR_ECE                       GPTM32_SMCFGR_ECE_Msk
#define GPTM32_SMCFGR_ETP_Pos                   15U
#define GPTM32_SMCFGR_ETP_Msk                   (0x1U << GPTM32_SMCFGR_ETP_Pos)
#define GPTM32_SMCFGR_ETP                       GPTM32_SMCFGR_ETP_Msk

/* GPTM32_DMAINTENR */
#define GPTM32_DMAINTENR_UIE_Pos                0U
#define GPTM32_DMAINTENR_UIE_Msk                (0x1U << GPTM32_DMAINTENR_UIE_Pos)
#define GPTM32_DMAINTENR_UIE                    GPTM32_DMAINTENR_UIE_Msk
#define GPTM32_DMAINTENR_CCIE_Pos(n)            (1U + ((n) * 1U))
#define GPTM32_DMAINTENR_CCIE_Msk(n)            (0x1U << GPTM32_DMAINTENR_CCIE_Pos(n))
#define GPTM32_DMAINTENR_COMIE_Pos              5U
#define GPTM32_DMAINTENR_COMIE_Msk              (0x1U << GPTM32_DMAINTENR_COMIE_Pos)
#define GPTM32_DMAINTENR_COMIE                  GPTM32_DMAINTENR_COMIE_Msk
#define GPTM32_DMAINTENR_TIE_Pos                6U
#define GPTM32_DMAINTENR_TIE_Msk                (0x1U << GPTM32_DMAINTENR_TIE_Pos)
#define GPTM32_DMAINTENR_TIE                    GPTM32_DMAINTENR_TIE_Msk
#define GPTM32_DMAINTENR_BIE_Pos                7U
#define GPTM32_DMAINTENR_BIE_Msk                (0x1U << GPTM32_DMAINTENR_BIE_Pos)
#define GPTM32_DMAINTENR_BIE                    GPTM32_DMAINTENR_BIE_Msk
#define GPTM32_DMAINTENR_UDE_Pos                8U
#define GPTM32_DMAINTENR_UDE_Msk                (0x1U << GPTM32_DMAINTENR_UDE_Pos)
#define GPTM32_DMAINTENR_UDE                    GPTM32_DMAINTENR_UDE_Msk
#define GPTM32_DMAINTENR_CCDE_Pos(n)            (9U + ((n) * 1U))
#define GPTM32_DMAINTENR_CCDE_Msk(n)            (0x1U << GPTM32_DMAINTENR_CCDE_Pos(n))
#define GPTM32_DMAINTENR_COMDE_Pos              13U
#define GPTM32_DMAINTENR_COMDE_Msk              (0x1U << GPTM32_DMAINTENR_COMDE_Pos)
#define GPTM32_DMAINTENR_COMDE                  GPTM32_DMAINTENR_COMDE_Msk
#define GPTM32_DMAINTENR_TDE_Pos                14U
#define GPTM32_DMAINTENR_TDE_Msk                (0x1U << GPTM32_DMAINTENR_TDE_Pos)
#define GPTM32_DMAINTENR_TDE                    GPTM32_DMAINTENR_TDE_Msk

/* GPTM32_INTFR */
#define GPTM32_INTFR_UIF_Pos                    0U
#define GPTM32_INTFR_UIF_Msk                    (0x1U << GPTM32_INTFR_UIF_Pos)
#define GPTM32_INTFR_UIF                        GPTM32_INTFR_UIF_Msk
#define GPTM32_INTFR_CCIF_Pos(n)                (1U + ((n) * 1U))
#define GPTM32_INTFR_CCIF_Msk(n)                (0x1U << GPTM32_INTFR_CCIF_Pos(n))
#define GPTM32_INTFR_COMIF_Pos                  5U
#define GPTM32_INTFR_COMIF_Msk                  (0x1U << GPTM32_INTFR_COMIF_Pos)
#define GPTM32_INTFR_COMIF                      GPTM32_INTFR_COMIF_Msk
#define GPTM32_INTFR_TIF_Pos                    6U
#define GPTM32_INTFR_TIF_Msk                    (0x1U << GPTM32_INTFR_TIF_Pos)
#define GPTM32_INTFR_TIF                        GPTM32_INTFR_TIF_Msk
#define GPTM32_INTFR_BIF_Pos                    7U
#define GPTM32_INTFR_BIF_Msk                    (0x1U << GPTM32_INTFR_BIF_Pos)
#define GPTM32_INTFR_BIF                        GPTM32_INTFR_BIF_Msk
#define GPTM32_INTFR_CCOF_Pos(n)                (9U + ((n) * 1U))
#define GPTM32_INTFR_CCOF_Msk(n)                (0x1U << GPTM32_INTFR_CCOF_Pos(n))

/* GPTM32_SWEVGR */
#define GPTM32_SWEVGR_UG_Pos                    0U
#define GPTM32_SWEVGR_UG_Msk                    (0x1U << GPTM32_SWEVGR_UG_Pos)
#define GPTM32_SWEVGR_UG                        GPTM32_SWEVGR_UG_Msk
#define GPTM32_SWEVGR_CCG_Pos(n)                (1U + ((n) * 1U))
#define GPTM32_SWEVGR_CCG_Msk(n)                (0x1U << GPTM32_SWEVGR_CCG_Pos(n))
#define GPTM32_SWEVGR_COMG_Pos                  5U
#define GPTM32_SWEVGR_COMG_Msk                  (0x1U << GPTM32_SWEVGR_COMG_Pos)
#define GPTM32_SWEVGR_COMG                      GPTM32_SWEVGR_COMG_Msk
#define GPTM32_SWEVGR_TG_Pos                    6U
#define GPTM32_SWEVGR_TG_Msk                    (0x1U << GPTM32_SWEVGR_TG_Pos)
#define GPTM32_SWEVGR_TG                        GPTM32_SWEVGR_TG_Msk
#define GPTM32_SWEVGR_BG_Pos                    7U
#define GPTM32_SWEVGR_BG_Msk                    (0x1U << GPTM32_SWEVGR_BG_Pos)
#define GPTM32_SWEVGR_BG                        GPTM32_SWEVGR_BG_Msk

/* GPTM32_CHCTLR_Input */
#define GPTM32_CHCTLR_Input_CCS_Pos(n)          (0U + ((n) * 8U))
#define GPTM32_CHCTLR_Input_CCS_Msk(n)          (0x3U << GPTM32_CHCTLR_Input_CCS_Pos(n))
#define GPTM32_CHCTLR_Input_ICPSC_Pos(n)        (2U + ((n) * 8U))
#define GPTM32_CHCTLR_Input_ICPSC_Msk(n)        (0x3U << GPTM32_CHCTLR_Input_ICPSC_Pos(n))
#define GPTM32_CHCTLR_Input_ICF_Pos(n)          (4U + ((n) * 8U))
#define GPTM32_CHCTLR_Input_ICF_Msk(n)          (0xFU << GPTM32_CHCTLR_Input_ICF_Pos(n))

/* GPTM32_CHCTLR_Output */
#define GPTM32_CHCTLR_Output_CCS_Pos(n)         (0U + ((n) * 8U))
#define GPTM32_CHCTLR_Output_CCS_Msk(n)         (0x3U << GPTM32_CHCTLR_Output_CCS_Pos(n))
#define GPTM32_CHCTLR_Output_IOCFE_Pos(n)       (2U + ((n) * 8U))
#define GPTM32_CHCTLR_Output_IOCFE_Msk(n)       (0x1U << GPTM32_CHCTLR_Output_IOCFE_Pos(n))
#define GPTM32_CHCTLR_Output_OCPE_Pos(n)        (3U + ((n) * 8U))
#define GPTM32_CHCTLR_Output_OCPE_Msk(n)        (0x1U << GPTM32_CHCTLR_Output_OCPE_Pos(n))
#define GPTM32_CHCTLR_Output_OCM_Pos(n)         (4U + ((n) * 8U))
#define GPTM32_CHCTLR_Output_OCM_Msk(n)         (0x7U << GPTM32_CHCTLR_Output_OCM_Pos(n))
#define GPTM32_CHCTLR_Output_OCCE_Pos(n)        (7U + ((n) * 8U))
#define GPTM32_CHCTLR_Output_OCCE_Msk(n)        (0x1U << GPTM32_CHCTLR_Output_OCCE_Pos(n))

/* GPTM32_CCER */
#define GPTM32_CCER_CCE_Pos(n)                  (0U + ((n) * 4U))
#define GPTM32_CCER_CCE_Msk(n)                  (0x1U << GPTM32_CCER_CCE_Pos(n))
#define GPTM32_CCER_CCP_Pos(n)                  (1U + ((n) * 4U))
#define GPTM32_CCER_CCP_Msk(n)                  (0x1U << GPTM32_CCER_CCP_Pos(n))
#define GPTM32_CCER_CCNE_Pos(n)                 (2U + ((n) * 4U))
#define GPTM32_CCER_CCNE_Msk(n)                 (0x1U << GPTM32_CCER_CCNE_Pos(n))
#define GPTM32_CCER_CCNP_Pos(n)                 (3U + ((n) * 4U))
#define GPTM32_CCER_CCNP_Msk(n)                 (0x1U << GPTM32_CCER_CCNP_Pos(n))

/* GPTM32_DMACFGR */
#define GPTM32_DMACFGR_DBA_Pos                  0U
#define GPTM32_DMACFGR_DBA_Msk                  (0x1FU << GPTM32_DMACFGR_DBA_Pos)
#define GPTM32_DMACFGR_DBA                      GPTM32_DMACFGR_DBA_Msk
#define GPTM32_DMACFGR_DBL_Pos                  8U
#define GPTM32_DMACFGR_DBL_Msk                  (0x1FU << GPTM32_DMACFGR_DBL_Pos)
#define GPTM32_DMACFGR_DBL                      GPTM32_DMACFGR_DBL_Msk

/* GPTM32_DMAADR */
#define GPTM32_DMAADR_DMAADR_Pos                0U
#define GPTM32_DMAADR_DMAADR_Msk                (0xFFFFU << GPTM32_DMAADR_DMAADR_Pos)
#define GPTM32_DMAADR_DMAADR                    GPTM32_DMAADR_DMAADR_Msk

/* BCTM_CTLR1 */
#define BCTM_CTLR1_CEN_Pos                      0U
#define BCTM_CTLR1_CEN_Msk                      (0x1U << BCTM_CTLR1_CEN_Pos)
#define BCTM_CTLR1_CEN                          BCTM_CTLR1_CEN_Msk
#define BCTM_CTLR1_UDIS_Pos                     1U
#define BCTM_CTLR1_UDIS_Msk                     (0x1U << BCTM_CTLR1_UDIS_Pos)
#define BCTM_CTLR1_UDIS                         BCTM_CTLR1_UDIS_Msk
#define BCTM_CTLR1_URS_Pos                      2U
#define BCTM_CTLR1_URS_Msk                      (0x1U << BCTM_CTLR1_URS_Pos)
#define BCTM_CTLR1_URS                          BCTM_CTLR1_URS_Msk
#define BCTM_CTLR1_URS_ANYEVENT                 (0U << BCTM_CTLR1_URS_Pos)
#define BCTM_CTLR1_URS_COUNTERONLY              (1U << BCTM_CTLR1_URS_Pos)
#define BCTM_CTLR1_OPM_Pos                      3U
#define BCTM_CTLR1_OPM_Msk                      (0x1U << BCTM_CTLR1_OPM_Pos)
#define BCTM_CTLR1_OPM                          BCTM_CTLR1_OPM_Msk
#define BCTM_CTLR1_DIR_Pos                      4U
#define BCTM_CTLR1_DIR_Msk                      (0x1U << BCTM_CTLR1_DIR_Pos)
#define BCTM_CTLR1_DIR                          BCTM_CTLR1_DIR_Msk
#define BCTM_CTLR1_DIR_Up                       (0U << BCTM_CTLR1_DIR_Pos)
#define BCTM_CTLR1_DIR_Down                     (1U << BCTM_CTLR1_DIR_Pos)
#define BCTM_CTLR1_CMS_Pos                      5U
#define BCTM_CTLR1_CMS_Msk                      (0x3U << BCTM_CTLR1_CMS_Pos)
#define BCTM_CTLR1_CMS                          BCTM_CTLR1_CMS_Msk
#define BCTM_CTLR1_CMS_EDGEALIGNED              (0U << BCTM_CTLR1_CMS_Pos)
#define BCTM_CTLR1_CMS_CENTERALIGNED1           (1U << BCTM_CTLR1_CMS_Pos)
#define BCTM_CTLR1_CMS_CENTERALIGNED2           (2U << BCTM_CTLR1_CMS_Pos)
#define BCTM_CTLR1_CMS_CENTERALIGNED3           (3U << BCTM_CTLR1_CMS_Pos)
#define BCTM_CTLR1_ARPE_Pos                     7U
#define BCTM_CTLR1_ARPE_Msk                     (0x1U << BCTM_CTLR1_ARPE_Pos)
#define BCTM_CTLR1_ARPE                         BCTM_CTLR1_ARPE_Msk
#define BCTM_CTLR1_CKD_Pos                      8U
#define BCTM_CTLR1_CKD_Msk                      (0x3U << BCTM_CTLR1_CKD_Pos)
#define BCTM_CTLR1_CKD                          BCTM_CTLR1_CKD_Msk
#define BCTM_CTLR1_CKD_Div_1                    (0U << BCTM_CTLR1_CKD_Pos)
#define BCTM_CTLR1_CKD_Div_2                    (1U << BCTM_CTLR1_CKD_Pos)
#define BCTM_CTLR1_CKD_Div_4                    (2U << BCTM_CTLR1_CKD_Pos)
#define BCTM_CTLR1_CAPOV_Pos                    14U
#define BCTM_CTLR1_CAPOV_Msk                    (0x1U << BCTM_CTLR1_CAPOV_Pos)
#define BCTM_CTLR1_CAPOV                        BCTM_CTLR1_CAPOV_Msk
#define BCTM_CTLR1_CAPLVL_Pos                   15U
#define BCTM_CTLR1_CAPLVL_Msk                   (0x1U << BCTM_CTLR1_CAPLVL_Pos)
#define BCTM_CTLR1_CAPLVL                       BCTM_CTLR1_CAPLVL_Msk

/* BCTM_CTLR2 */
#define BCTM_CTLR2_CCPC_Pos                     0U
#define BCTM_CTLR2_CCPC_Msk                     (0x1U << BCTM_CTLR2_CCPC_Pos)
#define BCTM_CTLR2_CCPC                         BCTM_CTLR2_CCPC_Msk
#define BCTM_CTLR2_CCUS_Pos                     2U
#define BCTM_CTLR2_CCUS_Msk                     (0x1U << BCTM_CTLR2_CCUS_Pos)
#define BCTM_CTLR2_CCUS                         BCTM_CTLR2_CCUS_Msk
#define BCTM_CTLR2_CCDS_Pos                     3U
#define BCTM_CTLR2_CCDS_Msk                     (0x1U << BCTM_CTLR2_CCDS_Pos)
#define BCTM_CTLR2_CCDS                         BCTM_CTLR2_CCDS_Msk
#define BCTM_CTLR2_CCDS_ONCOMPARE               (0U << BCTM_CTLR2_CCDS_Pos)
#define BCTM_CTLR2_CCDS_ONUPDATE                (1U << BCTM_CTLR2_CCDS_Pos)
#define BCTM_CTLR2_MMS_Pos                      4U
#define BCTM_CTLR2_MMS_Msk                      (0x7U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS                          BCTM_CTLR2_MMS_Msk
#define BCTM_CTLR2_MMS_Reset                    (0U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Enable                   (1U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Update                   (2U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Compare_Pulse            (3U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Compare_OC1REF           (4U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Compare_OC2REF           (5U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Compare_OC3REF           (6U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_MMS_Compare_OC4REF           (7U << BCTM_CTLR2_MMS_Pos)
#define BCTM_CTLR2_TI1S_Pos                     7U
#define BCTM_CTLR2_TI1S_Msk                     (0x1U << BCTM_CTLR2_TI1S_Pos)
#define BCTM_CTLR2_TI1S                         BCTM_CTLR2_TI1S_Msk
#define BCTM_CTLR2_OIS_Pos(n)                   (8U + ((n) * 2U))
#define BCTM_CTLR2_OIS_Msk(n)                   (0x1U << BCTM_CTLR2_OIS_Pos(n))
#define BCTM_CTLR2_OISN_Pos(n)                  (9U + ((n) * 2U))
#define BCTM_CTLR2_OISN_Msk(n)                  (0x1U << BCTM_CTLR2_OISN_Pos(n))

/* BCTM_DMAINTENR */
#define BCTM_DMAINTENR_UIE_Pos                  0U
#define BCTM_DMAINTENR_UIE_Msk                  (0x1U << BCTM_DMAINTENR_UIE_Pos)
#define BCTM_DMAINTENR_UIE                      BCTM_DMAINTENR_UIE_Msk
#define BCTM_DMAINTENR_CCIE_Pos(n)              (1U + ((n) * 1U))
#define BCTM_DMAINTENR_CCIE_Msk(n)              (0x1U << BCTM_DMAINTENR_CCIE_Pos(n))
#define BCTM_DMAINTENR_COMIE_Pos                5U
#define BCTM_DMAINTENR_COMIE_Msk                (0x1U << BCTM_DMAINTENR_COMIE_Pos)
#define BCTM_DMAINTENR_COMIE                    BCTM_DMAINTENR_COMIE_Msk
#define BCTM_DMAINTENR_TIE_Pos                  6U
#define BCTM_DMAINTENR_TIE_Msk                  (0x1U << BCTM_DMAINTENR_TIE_Pos)
#define BCTM_DMAINTENR_TIE                      BCTM_DMAINTENR_TIE_Msk
#define BCTM_DMAINTENR_BIE_Pos                  7U
#define BCTM_DMAINTENR_BIE_Msk                  (0x1U << BCTM_DMAINTENR_BIE_Pos)
#define BCTM_DMAINTENR_BIE                      BCTM_DMAINTENR_BIE_Msk
#define BCTM_DMAINTENR_UDE_Pos                  8U
#define BCTM_DMAINTENR_UDE_Msk                  (0x1U << BCTM_DMAINTENR_UDE_Pos)
#define BCTM_DMAINTENR_UDE                      BCTM_DMAINTENR_UDE_Msk
#define BCTM_DMAINTENR_CCDE_Pos(n)              (9U + ((n) * 1U))
#define BCTM_DMAINTENR_CCDE_Msk(n)              (0x1U << BCTM_DMAINTENR_CCDE_Pos(n))
#define BCTM_DMAINTENR_COMDE_Pos                13U
#define BCTM_DMAINTENR_COMDE_Msk                (0x1U << BCTM_DMAINTENR_COMDE_Pos)
#define BCTM_DMAINTENR_COMDE                    BCTM_DMAINTENR_COMDE_Msk
#define BCTM_DMAINTENR_TDE_Pos                  14U
#define BCTM_DMAINTENR_TDE_Msk                  (0x1U << BCTM_DMAINTENR_TDE_Pos)
#define BCTM_DMAINTENR_TDE                      BCTM_DMAINTENR_TDE_Msk

/* BCTM_INTFR */
#define BCTM_INTFR_UIF_Pos                      0U
#define BCTM_INTFR_UIF_Msk                      (0x1U << BCTM_INTFR_UIF_Pos)
#define BCTM_INTFR_UIF                          BCTM_INTFR_UIF_Msk
#define BCTM_INTFR_CCIF_Pos(n)                  (1U + ((n) * 1U))
#define BCTM_INTFR_CCIF_Msk(n)                  (0x1U << BCTM_INTFR_CCIF_Pos(n))
#define BCTM_INTFR_COMIF_Pos                    5U
#define BCTM_INTFR_COMIF_Msk                    (0x1U << BCTM_INTFR_COMIF_Pos)
#define BCTM_INTFR_COMIF                        BCTM_INTFR_COMIF_Msk
#define BCTM_INTFR_TIF_Pos                      6U
#define BCTM_INTFR_TIF_Msk                      (0x1U << BCTM_INTFR_TIF_Pos)
#define BCTM_INTFR_TIF                          BCTM_INTFR_TIF_Msk
#define BCTM_INTFR_BIF_Pos                      7U
#define BCTM_INTFR_BIF_Msk                      (0x1U << BCTM_INTFR_BIF_Pos)
#define BCTM_INTFR_BIF                          BCTM_INTFR_BIF_Msk
#define BCTM_INTFR_CCOF_Pos(n)                  (9U + ((n) * 1U))
#define BCTM_INTFR_CCOF_Msk(n)                  (0x1U << BCTM_INTFR_CCOF_Pos(n))

/* BCTM_SWEVGR */
#define BCTM_SWEVGR_UG_Pos                      0U
#define BCTM_SWEVGR_UG_Msk                      (0x1U << BCTM_SWEVGR_UG_Pos)
#define BCTM_SWEVGR_UG                          BCTM_SWEVGR_UG_Msk
#define BCTM_SWEVGR_CCG_Pos(n)                  (1U + ((n) * 1U))
#define BCTM_SWEVGR_CCG_Msk(n)                  (0x1U << BCTM_SWEVGR_CCG_Pos(n))
#define BCTM_SWEVGR_COMG_Pos                    5U
#define BCTM_SWEVGR_COMG_Msk                    (0x1U << BCTM_SWEVGR_COMG_Pos)
#define BCTM_SWEVGR_COMG                        BCTM_SWEVGR_COMG_Msk
#define BCTM_SWEVGR_TG_Pos                      6U
#define BCTM_SWEVGR_TG_Msk                      (0x1U << BCTM_SWEVGR_TG_Pos)
#define BCTM_SWEVGR_TG                          BCTM_SWEVGR_TG_Msk
#define BCTM_SWEVGR_BG_Pos                      7U
#define BCTM_SWEVGR_BG_Msk                      (0x1U << BCTM_SWEVGR_BG_Pos)
#define BCTM_SWEVGR_BG                          BCTM_SWEVGR_BG_Msk

/*===========================================================================*/
/* USART (common) fields.                                                    */
/*===========================================================================*/

/* USART_STATR */
#define USART_STATR_PE_Pos                      0U
#define USART_STATR_PE_Msk                      (0x1U << USART_STATR_PE_Pos)
#define USART_STATR_PE                          USART_STATR_PE_Msk
#define USART_STATR_FE_Pos                      1U
#define USART_STATR_FE_Msk                      (0x1U << USART_STATR_FE_Pos)
#define USART_STATR_FE                          USART_STATR_FE_Msk
#define USART_STATR_NE_Pos                      2U
#define USART_STATR_NE_Msk                      (0x1U << USART_STATR_NE_Pos)
#define USART_STATR_NE                          USART_STATR_NE_Msk
#define USART_STATR_ORE_Pos                     3U
#define USART_STATR_ORE_Msk                     (0x1U << USART_STATR_ORE_Pos)
#define USART_STATR_ORE                         USART_STATR_ORE_Msk
#define USART_STATR_IDLE_Pos                    4U
#define USART_STATR_IDLE_Msk                    (0x1U << USART_STATR_IDLE_Pos)
#define USART_STATR_IDLE                        USART_STATR_IDLE_Msk
#define USART_STATR_RXNE_Pos                    5U
#define USART_STATR_RXNE_Msk                    (0x1U << USART_STATR_RXNE_Pos)
#define USART_STATR_RXNE                        USART_STATR_RXNE_Msk
#define USART_STATR_TC_Pos                      6U
#define USART_STATR_TC_Msk                      (0x1U << USART_STATR_TC_Pos)
#define USART_STATR_TC                          USART_STATR_TC_Msk
#define USART_STATR_TXE_Pos                     7U
#define USART_STATR_TXE_Msk                     (0x1U << USART_STATR_TXE_Pos)
#define USART_STATR_TXE                         USART_STATR_TXE_Msk
#define USART_STATR_LBD_Pos                     8U
#define USART_STATR_LBD_Msk                     (0x1U << USART_STATR_LBD_Pos)
#define USART_STATR_LBD                         USART_STATR_LBD_Msk
#define USART_STATR_CTS_Pos                     9U
#define USART_STATR_CTS_Msk                     (0x1U << USART_STATR_CTS_Pos)
#define USART_STATR_CTS                         USART_STATR_CTS_Msk

/* USART_DATAR */
#define USART_DATAR_DR_Pos                      0U
#define USART_DATAR_DR_Msk                      (0x1FFU << USART_DATAR_DR_Pos)
#define USART_DATAR_DR                          USART_DATAR_DR_Msk

/* USART_BRR */
#define USART_BRR_DIV_Fraction_Pos              0U
#define USART_BRR_DIV_Fraction_Msk              (0xFU << USART_BRR_DIV_Fraction_Pos)
#define USART_BRR_DIV_Fraction                  USART_BRR_DIV_Fraction_Msk
#define USART_BRR_DIV_Mantissa_Pos              4U
#define USART_BRR_DIV_Mantissa_Msk              (0xFFFU << USART_BRR_DIV_Mantissa_Pos)
#define USART_BRR_DIV_Mantissa                  USART_BRR_DIV_Mantissa_Msk

/* USART_CTLR1 */
#define USART_CTLR1_SBK_Pos                     0U
#define USART_CTLR1_SBK_Msk                     (0x1U << USART_CTLR1_SBK_Pos)
#define USART_CTLR1_SBK                         USART_CTLR1_SBK_Msk
#define USART_CTLR1_RWU_Pos                     1U
#define USART_CTLR1_RWU_Msk                     (0x1U << USART_CTLR1_RWU_Pos)
#define USART_CTLR1_RWU                         USART_CTLR1_RWU_Msk
#define USART_CTLR1_RE_Pos                      2U
#define USART_CTLR1_RE_Msk                      (0x1U << USART_CTLR1_RE_Pos)
#define USART_CTLR1_RE                          USART_CTLR1_RE_Msk
#define USART_CTLR1_TE_Pos                      3U
#define USART_CTLR1_TE_Msk                      (0x1U << USART_CTLR1_TE_Pos)
#define USART_CTLR1_TE                          USART_CTLR1_TE_Msk
#define USART_CTLR1_IDLEIE_Pos                  4U
#define USART_CTLR1_IDLEIE_Msk                  (0x1U << USART_CTLR1_IDLEIE_Pos)
#define USART_CTLR1_IDLEIE                      USART_CTLR1_IDLEIE_Msk
#define USART_CTLR1_RXNEIE_Pos                  5U
#define USART_CTLR1_RXNEIE_Msk                  (0x1U << USART_CTLR1_RXNEIE_Pos)
#define USART_CTLR1_RXNEIE                      USART_CTLR1_RXNEIE_Msk
#define USART_CTLR1_TCIE_Pos                    6U
#define USART_CTLR1_TCIE_Msk                    (0x1U << USART_CTLR1_TCIE_Pos)
#define USART_CTLR1_TCIE                        USART_CTLR1_TCIE_Msk
#define USART_CTLR1_TXEIE_Pos                   7U
#define USART_CTLR1_TXEIE_Msk                   (0x1U << USART_CTLR1_TXEIE_Pos)
#define USART_CTLR1_TXEIE                       USART_CTLR1_TXEIE_Msk
#define USART_CTLR1_PEIE_Pos                    8U
#define USART_CTLR1_PEIE_Msk                    (0x1U << USART_CTLR1_PEIE_Pos)
#define USART_CTLR1_PEIE                        USART_CTLR1_PEIE_Msk
#define USART_CTLR1_PS_Pos                      9U
#define USART_CTLR1_PS_Msk                      (0x1U << USART_CTLR1_PS_Pos)
#define USART_CTLR1_PS                          USART_CTLR1_PS_Msk
#define USART_CTLR1_PCE_Pos                     10U
#define USART_CTLR1_PCE_Msk                     (0x1U << USART_CTLR1_PCE_Pos)
#define USART_CTLR1_PCE                         USART_CTLR1_PCE_Msk
#define USART_CTLR1_WAKE_Pos                    11U
#define USART_CTLR1_WAKE_Msk                    (0x1U << USART_CTLR1_WAKE_Pos)
#define USART_CTLR1_WAKE                        USART_CTLR1_WAKE_Msk
#define USART_CTLR1_M_Pos                       12U
#define USART_CTLR1_M_Msk                       (0x1U << USART_CTLR1_M_Pos)
#define USART_CTLR1_M                           USART_CTLR1_M_Msk
#define USART_CTLR1_UE_Pos                      13U
#define USART_CTLR1_UE_Msk                      (0x1U << USART_CTLR1_UE_Pos)
#define USART_CTLR1_UE                          USART_CTLR1_UE_Msk

/* USART_CTLR2 */
#define USART_CTLR2_ADD_Pos                     0U
#define USART_CTLR2_ADD_Msk                     (0xFU << USART_CTLR2_ADD_Pos)
#define USART_CTLR2_ADD                         USART_CTLR2_ADD_Msk
#define USART_CTLR2_LBDL_Pos                    5U
#define USART_CTLR2_LBDL_Msk                    (0x1U << USART_CTLR2_LBDL_Pos)
#define USART_CTLR2_LBDL                        USART_CTLR2_LBDL_Msk
#define USART_CTLR2_LBDIE_Pos                   6U
#define USART_CTLR2_LBDIE_Msk                   (0x1U << USART_CTLR2_LBDIE_Pos)
#define USART_CTLR2_LBDIE                       USART_CTLR2_LBDIE_Msk
#define USART_CTLR2_LBCL_Pos                    8U
#define USART_CTLR2_LBCL_Msk                    (0x1U << USART_CTLR2_LBCL_Pos)
#define USART_CTLR2_LBCL                        USART_CTLR2_LBCL_Msk
#define USART_CTLR2_CPHA_Pos                    9U
#define USART_CTLR2_CPHA_Msk                    (0x1U << USART_CTLR2_CPHA_Pos)
#define USART_CTLR2_CPHA                        USART_CTLR2_CPHA_Msk
#define USART_CTLR2_CPOL_Pos                    10U
#define USART_CTLR2_CPOL_Msk                    (0x1U << USART_CTLR2_CPOL_Pos)
#define USART_CTLR2_CPOL                        USART_CTLR2_CPOL_Msk
#define USART_CTLR2_CLKEN_Pos                   11U
#define USART_CTLR2_CLKEN_Msk                   (0x1U << USART_CTLR2_CLKEN_Pos)
#define USART_CTLR2_CLKEN                       USART_CTLR2_CLKEN_Msk
#define USART_CTLR2_STOP_Pos                    12U
#define USART_CTLR2_STOP_Msk                    (0x3U << USART_CTLR2_STOP_Pos)
#define USART_CTLR2_STOP                        USART_CTLR2_STOP_Msk
#define USART_CTLR2_LINEN_Pos                   14U
#define USART_CTLR2_LINEN_Msk                   (0x1U << USART_CTLR2_LINEN_Pos)
#define USART_CTLR2_LINEN                       USART_CTLR2_LINEN_Msk

/* USART_CTLR3 */
#define USART_CTLR3_EIE_Pos                     0U
#define USART_CTLR3_EIE_Msk                     (0x1U << USART_CTLR3_EIE_Pos)
#define USART_CTLR3_EIE                         USART_CTLR3_EIE_Msk
#define USART_CTLR3_IREN_Pos                    1U
#define USART_CTLR3_IREN_Msk                    (0x1U << USART_CTLR3_IREN_Pos)
#define USART_CTLR3_IREN                        USART_CTLR3_IREN_Msk
#define USART_CTLR3_IRLP_Pos                    2U
#define USART_CTLR3_IRLP_Msk                    (0x1U << USART_CTLR3_IRLP_Pos)
#define USART_CTLR3_IRLP                        USART_CTLR3_IRLP_Msk
#define USART_CTLR3_HDSEL_Pos                   3U
#define USART_CTLR3_HDSEL_Msk                   (0x1U << USART_CTLR3_HDSEL_Pos)
#define USART_CTLR3_HDSEL                       USART_CTLR3_HDSEL_Msk
#define USART_CTLR3_NACK_Pos                    4U
#define USART_CTLR3_NACK_Msk                    (0x1U << USART_CTLR3_NACK_Pos)
#define USART_CTLR3_NACK                        USART_CTLR3_NACK_Msk
#define USART_CTLR3_SCEN_Pos                    5U
#define USART_CTLR3_SCEN_Msk                    (0x1U << USART_CTLR3_SCEN_Pos)
#define USART_CTLR3_SCEN                        USART_CTLR3_SCEN_Msk
#define USART_CTLR3_DMAR_Pos                    6U
#define USART_CTLR3_DMAR_Msk                    (0x1U << USART_CTLR3_DMAR_Pos)
#define USART_CTLR3_DMAR                        USART_CTLR3_DMAR_Msk
#define USART_CTLR3_DMAT_Pos                    7U
#define USART_CTLR3_DMAT_Msk                    (0x1U << USART_CTLR3_DMAT_Pos)
#define USART_CTLR3_DMAT                        USART_CTLR3_DMAT_Msk
#define USART_CTLR3_RTSE_Pos                    8U
#define USART_CTLR3_RTSE_Msk                    (0x1U << USART_CTLR3_RTSE_Pos)
#define USART_CTLR3_RTSE                        USART_CTLR3_RTSE_Msk
#define USART_CTLR3_CTSE_Pos                    9U
#define USART_CTLR3_CTSE_Msk                    (0x1U << USART_CTLR3_CTSE_Pos)
#define USART_CTLR3_CTSE                        USART_CTLR3_CTSE_Msk
#define USART_CTLR3_CTSIE_Pos                   10U
#define USART_CTLR3_CTSIE_Msk                   (0x1U << USART_CTLR3_CTSIE_Pos)
#define USART_CTLR3_CTSIE                       USART_CTLR3_CTSIE_Msk

/* USART_GPR */
#define USART_GPR_PSC_Pos                       0U
#define USART_GPR_PSC_Msk                       (0xFFU << USART_GPR_PSC_Pos)
#define USART_GPR_PSC                           USART_GPR_PSC_Msk
#define USART_GPR_GT_Pos                        8U
#define USART_GPR_GT_Msk                        (0xFFU << USART_GPR_GT_Pos)
#define USART_GPR_GT                            USART_GPR_GT_Msk

/*===========================================================================*/
/* USB (v2fs) fields.                                                        */
/*===========================================================================*/

/* USB_USB_CTRL */
#define USB_USB_CTRL_DMA_EN_Pos                 0U
#define USB_USB_CTRL_DMA_EN_Msk                 (0x1U << USB_USB_CTRL_DMA_EN_Pos)
#define USB_USB_CTRL_DMA_EN                     USB_USB_CTRL_DMA_EN_Msk
#define USB_USB_CTRL_CLR_ALL_Pos                1U
#define USB_USB_CTRL_CLR_ALL_Msk                (0x1U << USB_USB_CTRL_CLR_ALL_Pos)
#define USB_USB_CTRL_CLR_ALL                    USB_USB_CTRL_CLR_ALL_Msk
#define USB_USB_CTRL_RESET_SIE_Pos              2U
#define USB_USB_CTRL_RESET_SIE_Msk              (0x1U << USB_USB_CTRL_RESET_SIE_Pos)
#define USB_USB_CTRL_RESET_SIE                  USB_USB_CTRL_RESET_SIE_Msk
#define USB_USB_CTRL_INT_BUSY_Pos               3U
#define USB_USB_CTRL_INT_BUSY_Msk               (0x1U << USB_USB_CTRL_INT_BUSY_Pos)
#define USB_USB_CTRL_INT_BUSY                   USB_USB_CTRL_INT_BUSY_Msk
#define USB_USB_CTRL_SYS_CTRL_Pos               4U
#define USB_USB_CTRL_SYS_CTRL_Msk               (0x3U << USB_USB_CTRL_SYS_CTRL_Pos)
#define USB_USB_CTRL_SYS_CTRL                   USB_USB_CTRL_SYS_CTRL_Msk
#define USB_USB_CTRL_DEV_PU_EN_Pos              5U
#define USB_USB_CTRL_DEV_PU_EN_Msk              (0x1U << USB_USB_CTRL_DEV_PU_EN_Pos)
#define USB_USB_CTRL_DEV_PU_EN                  USB_USB_CTRL_DEV_PU_EN_Msk
#define USB_USB_CTRL_LOW_SPEED_Pos              6U
#define USB_USB_CTRL_LOW_SPEED_Msk              (0x1U << USB_USB_CTRL_LOW_SPEED_Pos)
#define USB_USB_CTRL_LOW_SPEED                  USB_USB_CTRL_LOW_SPEED_Msk
#define USB_USB_CTRL_HOST_MODE_Pos              7U
#define USB_USB_CTRL_HOST_MODE_Msk              (0x1U << USB_USB_CTRL_HOST_MODE_Pos)
#define USB_USB_CTRL_HOST_MODE                  USB_USB_CTRL_HOST_MODE_Msk

/* USB_USB_INT_EN */
#define USB_USB_INT_EN_BUS_RST_Pos              0U
#define USB_USB_INT_EN_BUS_RST_Msk              (0x1U << USB_USB_INT_EN_BUS_RST_Pos)
#define USB_USB_INT_EN_BUS_RST                  USB_USB_INT_EN_BUS_RST_Msk
#define USB_USB_INT_EN_TRANSFER_Pos             1U
#define USB_USB_INT_EN_TRANSFER_Msk             (0x1U << USB_USB_INT_EN_TRANSFER_Pos)
#define USB_USB_INT_EN_TRANSFER                 USB_USB_INT_EN_TRANSFER_Msk
#define USB_USB_INT_EN_SUSPEND_Pos              2U
#define USB_USB_INT_EN_SUSPEND_Msk              (0x1U << USB_USB_INT_EN_SUSPEND_Pos)
#define USB_USB_INT_EN_SUSPEND                  USB_USB_INT_EN_SUSPEND_Msk
#define USB_USB_INT_EN_HST_SOF_Pos              3U
#define USB_USB_INT_EN_HST_SOF_Msk              (0x1U << USB_USB_INT_EN_HST_SOF_Pos)
#define USB_USB_INT_EN_HST_SOF                  USB_USB_INT_EN_HST_SOF_Msk
#define USB_USB_INT_EN_FIFO_OV_Pos              4U
#define USB_USB_INT_EN_FIFO_OV_Msk              (0x1U << USB_USB_INT_EN_FIFO_OV_Pos)
#define USB_USB_INT_EN_FIFO_OV                  USB_USB_INT_EN_FIFO_OV_Msk
#define USB_USB_INT_EN_DEV_NAK_Pos              6U
#define USB_USB_INT_EN_DEV_NAK_Msk              (0x1U << USB_USB_INT_EN_DEV_NAK_Pos)
#define USB_USB_INT_EN_DEV_NAK                  USB_USB_INT_EN_DEV_NAK_Msk
#define USB_USB_INT_EN_DEV_SOF_Pos              7U
#define USB_USB_INT_EN_DEV_SOF_Msk              (0x1U << USB_USB_INT_EN_DEV_SOF_Pos)
#define USB_USB_INT_EN_DEV_SOF                  USB_USB_INT_EN_DEV_SOF_Msk

/* USB_USB_DEV_AD */
#define USB_USB_DEV_AD_MASK_USB_ADDR_Pos        0U
#define USB_USB_DEV_AD_MASK_USB_ADDR_Msk        (0x7FU << USB_USB_DEV_AD_MASK_USB_ADDR_Pos)
#define USB_USB_DEV_AD_MASK_USB_ADDR            USB_USB_DEV_AD_MASK_USB_ADDR_Msk
#define USB_USB_DEV_AD_UDA_GP_BIT_Pos           7U
#define USB_USB_DEV_AD_UDA_GP_BIT_Msk           (0x1U << USB_USB_DEV_AD_UDA_GP_BIT_Pos)
#define USB_USB_DEV_AD_UDA_GP_BIT               USB_USB_DEV_AD_UDA_GP_BIT_Msk

/* USB_USB_MIS_ST */
#define USB_USB_MIS_ST_DEV_ATTACH_Pos           0U
#define USB_USB_MIS_ST_DEV_ATTACH_Msk           (0x1U << USB_USB_MIS_ST_DEV_ATTACH_Pos)
#define USB_USB_MIS_ST_DEV_ATTACH               USB_USB_MIS_ST_DEV_ATTACH_Msk
#define USB_USB_MIS_ST_DM_LEVEL_Pos             1U
#define USB_USB_MIS_ST_DM_LEVEL_Msk             (0x1U << USB_USB_MIS_ST_DM_LEVEL_Pos)
#define USB_USB_MIS_ST_DM_LEVEL                 USB_USB_MIS_ST_DM_LEVEL_Msk
#define USB_USB_MIS_ST_SUSPEND_Pos              2U
#define USB_USB_MIS_ST_SUSPEND_Msk              (0x1U << USB_USB_MIS_ST_SUSPEND_Pos)
#define USB_USB_MIS_ST_SUSPEND                  USB_USB_MIS_ST_SUSPEND_Msk
#define USB_USB_MIS_ST_BUS_RESET_Pos            3U
#define USB_USB_MIS_ST_BUS_RESET_Msk            (0x1U << USB_USB_MIS_ST_BUS_RESET_Pos)
#define USB_USB_MIS_ST_BUS_RESET                USB_USB_MIS_ST_BUS_RESET_Msk
#define USB_USB_MIS_ST_R_FIFO_RDY_Pos           4U
#define USB_USB_MIS_ST_R_FIFO_RDY_Msk           (0x1U << USB_USB_MIS_ST_R_FIFO_RDY_Pos)
#define USB_USB_MIS_ST_R_FIFO_RDY               USB_USB_MIS_ST_R_FIFO_RDY_Msk
#define USB_USB_MIS_ST_SIE_FREE_Pos             5U
#define USB_USB_MIS_ST_SIE_FREE_Msk             (0x1U << USB_USB_MIS_ST_SIE_FREE_Pos)
#define USB_USB_MIS_ST_SIE_FREE                 USB_USB_MIS_ST_SIE_FREE_Msk
#define USB_USB_MIS_ST_SOF_ACT_Pos              6U
#define USB_USB_MIS_ST_SOF_ACT_Msk              (0x1U << USB_USB_MIS_ST_SOF_ACT_Pos)
#define USB_USB_MIS_ST_SOF_ACT                  USB_USB_MIS_ST_SOF_ACT_Msk
#define USB_USB_MIS_ST_SOF_PRES_Pos             7U
#define USB_USB_MIS_ST_SOF_PRES_Msk             (0x1U << USB_USB_MIS_ST_SOF_PRES_Pos)
#define USB_USB_MIS_ST_SOF_PRES                 USB_USB_MIS_ST_SOF_PRES_Msk

/* USB_USB_INT_FG */
#define USB_USB_INT_FG_BUS_RST_Pos              0U
#define USB_USB_INT_FG_BUS_RST_Msk              (0x1U << USB_USB_INT_FG_BUS_RST_Pos)
#define USB_USB_INT_FG_BUS_RST                  USB_USB_INT_FG_BUS_RST_Msk
#define USB_USB_INT_FG_DETECT_Pos               0U
#define USB_USB_INT_FG_DETECT_Msk               (0x1U << USB_USB_INT_FG_DETECT_Pos)
#define USB_USB_INT_FG_DETECT                   USB_USB_INT_FG_DETECT_Msk
#define USB_USB_INT_FG_TRANSFER_Pos             1U
#define USB_USB_INT_FG_TRANSFER_Msk             (0x1U << USB_USB_INT_FG_TRANSFER_Pos)
#define USB_USB_INT_FG_TRANSFER                 USB_USB_INT_FG_TRANSFER_Msk
#define USB_USB_INT_FG_SUSPEND_Pos              2U
#define USB_USB_INT_FG_SUSPEND_Msk              (0x1U << USB_USB_INT_FG_SUSPEND_Pos)
#define USB_USB_INT_FG_SUSPEND                  USB_USB_INT_FG_SUSPEND_Msk
#define USB_USB_INT_FG_HST_SOF_Pos              3U
#define USB_USB_INT_FG_HST_SOF_Msk              (0x1U << USB_USB_INT_FG_HST_SOF_Pos)
#define USB_USB_INT_FG_HST_SOF                  USB_USB_INT_FG_HST_SOF_Msk
#define USB_USB_INT_FG_FIFO_OV_Pos              4U
#define USB_USB_INT_FG_FIFO_OV_Msk              (0x1U << USB_USB_INT_FG_FIFO_OV_Pos)
#define USB_USB_INT_FG_FIFO_OV                  USB_USB_INT_FG_FIFO_OV_Msk
#define USB_USB_INT_FG_SIE_FREE_Pos             5U
#define USB_USB_INT_FG_SIE_FREE_Msk             (0x1U << USB_USB_INT_FG_SIE_FREE_Pos)
#define USB_USB_INT_FG_SIE_FREE                 USB_USB_INT_FG_SIE_FREE_Msk
#define USB_USB_INT_FG_TOG_OK_Pos               6U
#define USB_USB_INT_FG_TOG_OK_Msk               (0x1U << USB_USB_INT_FG_TOG_OK_Pos)
#define USB_USB_INT_FG_TOG_OK                   USB_USB_INT_FG_TOG_OK_Msk
#define USB_USB_INT_FG_IS_NAK_Pos               7U
#define USB_USB_INT_FG_IS_NAK_Msk               (0x1U << USB_USB_INT_FG_IS_NAK_Pos)
#define USB_USB_INT_FG_IS_NAK                   USB_USB_INT_FG_IS_NAK_Msk

/* USB_USB_INT_ST */
#define USB_USB_INT_ST_MASK_H_RES_Pos           0U
#define USB_USB_INT_ST_MASK_H_RES_Msk           (0xFU << USB_USB_INT_ST_MASK_H_RES_Pos)
#define USB_USB_INT_ST_MASK_H_RES               USB_USB_INT_ST_MASK_H_RES_Msk
#define USB_USB_INT_ST_MASK_UIS_ENDP_Pos        0U
#define USB_USB_INT_ST_MASK_UIS_ENDP_Msk        (0xFU << USB_USB_INT_ST_MASK_UIS_ENDP_Pos)
#define USB_USB_INT_ST_MASK_UIS_ENDP            USB_USB_INT_ST_MASK_UIS_ENDP_Msk
#define USB_USB_INT_ST_MASK_TOKEN_Pos           4U
#define USB_USB_INT_ST_MASK_TOKEN_Msk           (0x3U << USB_USB_INT_ST_MASK_TOKEN_Pos)
#define USB_USB_INT_ST_MASK_TOKEN               USB_USB_INT_ST_MASK_TOKEN_Msk
#define USB_USB_INT_ST_MASK_TOKEN_OUT           (0U << USB_USB_INT_ST_MASK_TOKEN_Pos)
#define USB_USB_INT_ST_MASK_TOKEN_Rsvd          (1U << USB_USB_INT_ST_MASK_TOKEN_Pos)
#define USB_USB_INT_ST_MASK_TOKEN_IN            (2U << USB_USB_INT_ST_MASK_TOKEN_Pos)
#define USB_USB_INT_ST_MASK_TOKEN_SETUP         (3U << USB_USB_INT_ST_MASK_TOKEN_Pos)
#define USB_USB_INT_ST_TOG_OK_Pos               6U
#define USB_USB_INT_ST_TOG_OK_Msk               (0x1U << USB_USB_INT_ST_TOG_OK_Pos)
#define USB_USB_INT_ST_TOG_OK                   USB_USB_INT_ST_TOG_OK_Msk
#define USB_USB_INT_ST_IS_NAK_Pos               7U
#define USB_USB_INT_ST_IS_NAK_Msk               (0x1U << USB_USB_INT_ST_IS_NAK_Pos)
#define USB_USB_INT_ST_IS_NAK                   USB_USB_INT_ST_IS_NAK_Msk

/* USB_USB_RX_LEN */
#define USB_USB_RX_LEN_RX_LEN_Pos               0U
#define USB_USB_RX_LEN_RX_LEN_Msk               (0x3FFU << USB_USB_RX_LEN_RX_LEN_Pos)
#define USB_USB_RX_LEN_RX_LEN                   USB_USB_RX_LEN_RX_LEN_Msk

/* USBD_UDEV_CTRL */
#define USBD_UDEV_CTRL_PORT_EN_Pos              0U
#define USBD_UDEV_CTRL_PORT_EN_Msk              (0x1U << USBD_UDEV_CTRL_PORT_EN_Pos)
#define USBD_UDEV_CTRL_PORT_EN                  USBD_UDEV_CTRL_PORT_EN_Msk
#define USBD_UDEV_CTRL_GP_BIT_Pos               1U
#define USBD_UDEV_CTRL_GP_BIT_Msk               (0x1U << USBD_UDEV_CTRL_GP_BIT_Pos)
#define USBD_UDEV_CTRL_GP_BIT                   USBD_UDEV_CTRL_GP_BIT_Msk
#define USBD_UDEV_CTRL_LOW_SPEED_Pos            2U
#define USBD_UDEV_CTRL_LOW_SPEED_Msk            (0x1U << USBD_UDEV_CTRL_LOW_SPEED_Pos)
#define USBD_UDEV_CTRL_LOW_SPEED                USBD_UDEV_CTRL_LOW_SPEED_Msk
#define USBD_UDEV_CTRL_DM_PIN_Pos               4U
#define USBD_UDEV_CTRL_DM_PIN_Msk               (0x1U << USBD_UDEV_CTRL_DM_PIN_Pos)
#define USBD_UDEV_CTRL_DM_PIN                   USBD_UDEV_CTRL_DM_PIN_Msk
#define USBD_UDEV_CTRL_DP_PIN_Pos               5U
#define USBD_UDEV_CTRL_DP_PIN_Msk               (0x1U << USBD_UDEV_CTRL_DP_PIN_Pos)
#define USBD_UDEV_CTRL_DP_PIN                   USBD_UDEV_CTRL_DP_PIN_Msk
#define USBD_UDEV_CTRL_PD_DIS_Pos               7U
#define USBD_UDEV_CTRL_PD_DIS_Msk               (0x1U << USBD_UDEV_CTRL_PD_DIS_Pos)
#define USBD_UDEV_CTRL_PD_DIS                   USBD_UDEV_CTRL_PD_DIS_Msk

/* USBD_UEP4_1_MOD */
#define USBD_UEP4_1_MOD_BUF_MOD_Pos(n)          (0U + ((n) * 4U))
#define USBD_UEP4_1_MOD_BUF_MOD_Msk(n)          (0x1U << USBD_UEP4_1_MOD_BUF_MOD_Pos(n))
#define USBD_UEP4_1_MOD_TX_EN_Pos(n)            (2U + ((n) * 4U))
#define USBD_UEP4_1_MOD_TX_EN_Msk(n)            (0x1U << USBD_UEP4_1_MOD_TX_EN_Pos(n))
#define USBD_UEP4_1_MOD_RX_EN_Pos(n)            (3U + ((n) * 4U))
#define USBD_UEP4_1_MOD_RX_EN_Msk(n)            (0x1U << USBD_UEP4_1_MOD_RX_EN_Pos(n))

/* USBD_UEP2_3_MOD */
#define USBD_UEP2_3_MOD_BUF_MOD_Pos(n)          (0U + ((n) * 4U))
#define USBD_UEP2_3_MOD_BUF_MOD_Msk(n)          (0x1U << USBD_UEP2_3_MOD_BUF_MOD_Pos(n))
#define USBD_UEP2_3_MOD_TX_EN_Pos(n)            (2U + ((n) * 4U))
#define USBD_UEP2_3_MOD_TX_EN_Msk(n)            (0x1U << USBD_UEP2_3_MOD_TX_EN_Pos(n))
#define USBD_UEP2_3_MOD_RX_EN_Pos(n)            (3U + ((n) * 4U))
#define USBD_UEP2_3_MOD_RX_EN_Msk(n)            (0x1U << USBD_UEP2_3_MOD_RX_EN_Pos(n))

/* USBD_UEP5_6_MOD */
#define USBD_UEP5_6_MOD_BUF_MOD_Pos(n)          (0U + ((n) * 4U))
#define USBD_UEP5_6_MOD_BUF_MOD_Msk(n)          (0x1U << USBD_UEP5_6_MOD_BUF_MOD_Pos(n))
#define USBD_UEP5_6_MOD_TX_EN_Pos(n)            (2U + ((n) * 4U))
#define USBD_UEP5_6_MOD_TX_EN_Msk(n)            (0x1U << USBD_UEP5_6_MOD_TX_EN_Pos(n))
#define USBD_UEP5_6_MOD_RX_EN_Pos(n)            (3U + ((n) * 4U))
#define USBD_UEP5_6_MOD_RX_EN_Msk(n)            (0x1U << USBD_UEP5_6_MOD_RX_EN_Pos(n))

/* USBD_UEP7_MOD */
#define USBD_UEP7_MOD_BUF_MOD_Pos               0U
#define USBD_UEP7_MOD_BUF_MOD_Msk               (0x1U << USBD_UEP7_MOD_BUF_MOD_Pos)
#define USBD_UEP7_MOD_BUF_MOD                   USBD_UEP7_MOD_BUF_MOD_Msk
#define USBD_UEP7_MOD_BUF_MOD_SINGLE            (0U << USBD_UEP7_MOD_BUF_MOD_Pos)
#define USBD_UEP7_MOD_BUF_MOD_DOUBLE            (1U << USBD_UEP7_MOD_BUF_MOD_Pos)
#define USBD_UEP7_MOD_TX_EN_Pos                 2U
#define USBD_UEP7_MOD_TX_EN_Msk                 (0x1U << USBD_UEP7_MOD_TX_EN_Pos)
#define USBD_UEP7_MOD_TX_EN                     USBD_UEP7_MOD_TX_EN_Msk
#define USBD_UEP7_MOD_RX_EN_Pos                 3U
#define USBD_UEP7_MOD_RX_EN_Msk                 (0x1U << USBD_UEP7_MOD_RX_EN_Pos)
#define USBD_UEP7_MOD_RX_EN                     USBD_UEP7_MOD_RX_EN_Msk

/* USBD_UEP_T_LEN */
#define USBD_UEP_T_LEN_T_LEN_Pos                0U
#define USBD_UEP_T_LEN_T_LEN_Msk                (0x3FFU << USBD_UEP_T_LEN_T_LEN_Pos)
#define USBD_UEP_T_LEN_T_LEN                    USBD_UEP_T_LEN_T_LEN_Msk

/* USBD_UEP_TX_CTRL */
#define USBD_UEP_TX_CTRL_MASK_T_RES_Pos         0U
#define USBD_UEP_TX_CTRL_MASK_T_RES_Msk         (0x3U << USBD_UEP_TX_CTRL_MASK_T_RES_Pos)
#define USBD_UEP_TX_CTRL_MASK_T_RES             USBD_UEP_TX_CTRL_MASK_T_RES_Msk
#define USBD_UEP_TX_CTRL_MASK_T_RES_ACK         (0U << USBD_UEP_TX_CTRL_MASK_T_RES_Pos)
#define USBD_UEP_TX_CTRL_MASK_T_RES_None        (1U << USBD_UEP_TX_CTRL_MASK_T_RES_Pos)
#define USBD_UEP_TX_CTRL_MASK_T_RES_NAK         (2U << USBD_UEP_TX_CTRL_MASK_T_RES_Pos)
#define USBD_UEP_TX_CTRL_MASK_T_RES_STALL       (3U << USBD_UEP_TX_CTRL_MASK_T_RES_Pos)
#define USBD_UEP_TX_CTRL_T_TOG_Pos              2U
#define USBD_UEP_TX_CTRL_T_TOG_Msk              (0x1U << USBD_UEP_TX_CTRL_T_TOG_Pos)
#define USBD_UEP_TX_CTRL_T_TOG                  USBD_UEP_TX_CTRL_T_TOG_Msk
#define USBD_UEP_TX_CTRL_T_AUTO_TOG_Pos         3U
#define USBD_UEP_TX_CTRL_T_AUTO_TOG_Msk         (0x1U << USBD_UEP_TX_CTRL_T_AUTO_TOG_Pos)
#define USBD_UEP_TX_CTRL_T_AUTO_TOG             USBD_UEP_TX_CTRL_T_AUTO_TOG_Msk

/* USBD_UEP_RX_CTRL */
#define USBD_UEP_RX_CTRL_MASK_R_RES_Pos         0U
#define USBD_UEP_RX_CTRL_MASK_R_RES_Msk         (0x3U << USBD_UEP_RX_CTRL_MASK_R_RES_Pos)
#define USBD_UEP_RX_CTRL_MASK_R_RES             USBD_UEP_RX_CTRL_MASK_R_RES_Msk
#define USBD_UEP_RX_CTRL_MASK_R_RES_ACK         (0U << USBD_UEP_RX_CTRL_MASK_R_RES_Pos)
#define USBD_UEP_RX_CTRL_MASK_R_RES_None        (1U << USBD_UEP_RX_CTRL_MASK_R_RES_Pos)
#define USBD_UEP_RX_CTRL_MASK_R_RES_NAK         (2U << USBD_UEP_RX_CTRL_MASK_R_RES_Pos)
#define USBD_UEP_RX_CTRL_MASK_R_RES_STALL       (3U << USBD_UEP_RX_CTRL_MASK_R_RES_Pos)
#define USBD_UEP_RX_CTRL_R_TOG_Pos              2U
#define USBD_UEP_RX_CTRL_R_TOG_Msk              (0x1U << USBD_UEP_RX_CTRL_R_TOG_Pos)
#define USBD_UEP_RX_CTRL_R_TOG                  USBD_UEP_RX_CTRL_R_TOG_Msk
#define USBD_UEP_RX_CTRL_AUTO_TOG_Pos           3U
#define USBD_UEP_RX_CTRL_AUTO_TOG_Msk           (0x1U << USBD_UEP_RX_CTRL_AUTO_TOG_Pos)
#define USBD_UEP_RX_CTRL_AUTO_TOG               USBD_UEP_RX_CTRL_AUTO_TOG_Msk

/* USBH_UHOST_CTRL */
#define USBH_UHOST_CTRL_PORT_EN_Pos             0U
#define USBH_UHOST_CTRL_PORT_EN_Msk             (0x1U << USBH_UHOST_CTRL_PORT_EN_Pos)
#define USBH_UHOST_CTRL_PORT_EN                 USBH_UHOST_CTRL_PORT_EN_Msk
#define USBH_UHOST_CTRL_BUS_RST_Pos             1U
#define USBH_UHOST_CTRL_BUS_RST_Msk             (0x1U << USBH_UHOST_CTRL_BUS_RST_Pos)
#define USBH_UHOST_CTRL_BUS_RST                 USBH_UHOST_CTRL_BUS_RST_Msk
#define USBH_UHOST_CTRL_LOW_SPEED_Pos           2U
#define USBH_UHOST_CTRL_LOW_SPEED_Msk           (0x1U << USBH_UHOST_CTRL_LOW_SPEED_Pos)
#define USBH_UHOST_CTRL_LOW_SPEED               USBH_UHOST_CTRL_LOW_SPEED_Msk
#define USBH_UHOST_CTRL_DM_PIN_Pos              4U
#define USBH_UHOST_CTRL_DM_PIN_Msk              (0x1U << USBH_UHOST_CTRL_DM_PIN_Pos)
#define USBH_UHOST_CTRL_DM_PIN                  USBH_UHOST_CTRL_DM_PIN_Msk
#define USBH_UHOST_CTRL_DP_PIN_Pos              5U
#define USBH_UHOST_CTRL_DP_PIN_Msk              (0x1U << USBH_UHOST_CTRL_DP_PIN_Pos)
#define USBH_UHOST_CTRL_DP_PIN                  USBH_UHOST_CTRL_DP_PIN_Msk
#define USBH_UHOST_CTRL_PD_DIS_Pos              7U
#define USBH_UHOST_CTRL_PD_DIS_Msk              (0x1U << USBH_UHOST_CTRL_PD_DIS_Pos)
#define USBH_UHOST_CTRL_PD_DIS                  USBH_UHOST_CTRL_PD_DIS_Msk

/* USBH_EP_MOD */
#define USBH_EP_MOD_RBUF_MOD_Pos                0U
#define USBH_EP_MOD_RBUF_MOD_Msk                (0x1U << USBH_EP_MOD_RBUF_MOD_Pos)
#define USBH_EP_MOD_RBUF_MOD                    USBH_EP_MOD_RBUF_MOD_Msk
#define USBH_EP_MOD_RX_EN_Pos                   3U
#define USBH_EP_MOD_RX_EN_Msk                   (0x1U << USBH_EP_MOD_RX_EN_Pos)
#define USBH_EP_MOD_RX_EN                       USBH_EP_MOD_RX_EN_Msk
#define USBH_EP_MOD_TBUF_MOD_Pos                4U
#define USBH_EP_MOD_TBUF_MOD_Msk                (0x1U << USBH_EP_MOD_TBUF_MOD_Pos)
#define USBH_EP_MOD_TBUF_MOD                    USBH_EP_MOD_TBUF_MOD_Msk
#define USBH_EP_MOD_TX_EN_Pos                   6U
#define USBH_EP_MOD_TX_EN_Msk                   (0x1U << USBH_EP_MOD_TX_EN_Pos)
#define USBH_EP_MOD_TX_EN                       USBH_EP_MOD_TX_EN_Msk

/* USBH_SETUP */
#define USBH_SETUP_SOF_EN_Pos                   2U
#define USBH_SETUP_SOF_EN_Msk                   (0x1U << USBH_SETUP_SOF_EN_Pos)
#define USBH_SETUP_SOF_EN                       USBH_SETUP_SOF_EN_Msk
#define USBH_SETUP_PRE_PID_EN_Pos               10U
#define USBH_SETUP_PRE_PID_EN_Msk               (0x1U << USBH_SETUP_PRE_PID_EN_Pos)
#define USBH_SETUP_PRE_PID_EN                   USBH_SETUP_PRE_PID_EN_Msk

/* USBH_EP_PID */
#define USBH_EP_PID_MASK_ENDP_Pos               0U
#define USBH_EP_PID_MASK_ENDP_Msk               (0xFU << USBH_EP_PID_MASK_ENDP_Pos)
#define USBH_EP_PID_MASK_ENDP                   USBH_EP_PID_MASK_ENDP_Msk
#define USBH_EP_PID_MASK_TOKEN_Pos              4U
#define USBH_EP_PID_MASK_TOKEN_Msk              (0xFU << USBH_EP_PID_MASK_TOKEN_Pos)
#define USBH_EP_PID_MASK_TOKEN                  USBH_EP_PID_MASK_TOKEN_Msk

/* USBH_RX_CTRL */
#define USBH_RX_CTRL_R_RES_Pos                  0U
#define USBH_RX_CTRL_R_RES_Msk                  (0x1U << USBH_RX_CTRL_R_RES_Pos)
#define USBH_RX_CTRL_R_RES                      USBH_RX_CTRL_R_RES_Msk
#define USBH_RX_CTRL_R_TOG_Pos                  2U
#define USBH_RX_CTRL_R_TOG_Msk                  (0x1U << USBH_RX_CTRL_R_TOG_Pos)
#define USBH_RX_CTRL_R_TOG                      USBH_RX_CTRL_R_TOG_Msk
#define USBH_RX_CTRL_R_AUTO_TOG_Pos             3U
#define USBH_RX_CTRL_R_AUTO_TOG_Msk             (0x1U << USBH_RX_CTRL_R_AUTO_TOG_Pos)
#define USBH_RX_CTRL_R_AUTO_TOG                 USBH_RX_CTRL_R_AUTO_TOG_Msk

/* USBH_TX_CTRL */
#define USBH_TX_CTRL_T_RES_Pos                  0U
#define USBH_TX_CTRL_T_RES_Msk                  (0x1U << USBH_TX_CTRL_T_RES_Pos)
#define USBH_TX_CTRL_T_RES                      USBH_TX_CTRL_T_RES_Msk
#define USBH_TX_CTRL_T_TOG_Pos                  2U
#define USBH_TX_CTRL_T_TOG_Msk                  (0x1U << USBH_TX_CTRL_T_TOG_Pos)
#define USBH_TX_CTRL_T_TOG                      USBH_TX_CTRL_T_TOG_Msk
#define USBH_TX_CTRL_T_AUTO_TOG_Pos             3U
#define USBH_TX_CTRL_T_AUTO_TOG_Msk             (0x1U << USBH_TX_CTRL_T_AUTO_TOG_Pos)
#define USBH_TX_CTRL_T_AUTO_TOG                 USBH_TX_CTRL_T_AUTO_TOG_Msk

/*===========================================================================*/
/* USBD (v2) fields.                                                         */
/*===========================================================================*/

/* USBD_USB_EPR */
#define USBD_USB_EPR_EA_Pos                     0U
#define USBD_USB_EPR_EA_Msk                     (0xFU << USBD_USB_EPR_EA_Pos)
#define USBD_USB_EPR_EA                         USBD_USB_EPR_EA_Msk
#define USBD_USB_EPR_STAT_TX_Pos                4U
#define USBD_USB_EPR_STAT_TX_Msk                (0x3U << USBD_USB_EPR_STAT_TX_Pos)
#define USBD_USB_EPR_STAT_TX                    USBD_USB_EPR_STAT_TX_Msk
#define USBD_USB_EPR_STAT_TX_Disabled           (0U << USBD_USB_EPR_STAT_TX_Pos)
#define USBD_USB_EPR_STAT_TX_Stall              (1U << USBD_USB_EPR_STAT_TX_Pos)
#define USBD_USB_EPR_STAT_TX_Nak                (2U << USBD_USB_EPR_STAT_TX_Pos)
#define USBD_USB_EPR_STAT_TX_Valid              (3U << USBD_USB_EPR_STAT_TX_Pos)
#define USBD_USB_EPR_DTOG_TX_Pos                6U
#define USBD_USB_EPR_DTOG_TX_Msk                (0x1U << USBD_USB_EPR_DTOG_TX_Pos)
#define USBD_USB_EPR_DTOG_TX                    USBD_USB_EPR_DTOG_TX_Msk
#define USBD_USB_EPR_CTR_TX_Pos                 7U
#define USBD_USB_EPR_CTR_TX_Msk                 (0x1U << USBD_USB_EPR_CTR_TX_Pos)
#define USBD_USB_EPR_CTR_TX                     USBD_USB_EPR_CTR_TX_Msk
#define USBD_USB_EPR_EP_KIND_Pos                8U
#define USBD_USB_EPR_EP_KIND_Msk                (0x1U << USBD_USB_EPR_EP_KIND_Pos)
#define USBD_USB_EPR_EP_KIND                    USBD_USB_EPR_EP_KIND_Msk
#define USBD_USB_EPR_EP_TYPE_Pos                9U
#define USBD_USB_EPR_EP_TYPE_Msk                (0x3U << USBD_USB_EPR_EP_TYPE_Pos)
#define USBD_USB_EPR_EP_TYPE                    USBD_USB_EPR_EP_TYPE_Msk
#define USBD_USB_EPR_EP_TYPE_Bulk               (0U << USBD_USB_EPR_EP_TYPE_Pos)
#define USBD_USB_EPR_EP_TYPE_Control            (1U << USBD_USB_EPR_EP_TYPE_Pos)
#define USBD_USB_EPR_EP_TYPE_Iso                (2U << USBD_USB_EPR_EP_TYPE_Pos)
#define USBD_USB_EPR_EP_TYPE_Interrupt          (3U << USBD_USB_EPR_EP_TYPE_Pos)
#define USBD_USB_EPR_SETUP_Pos                  11U
#define USBD_USB_EPR_SETUP_Msk                  (0x1U << USBD_USB_EPR_SETUP_Pos)
#define USBD_USB_EPR_SETUP                      USBD_USB_EPR_SETUP_Msk
#define USBD_USB_EPR_STAT_RX_Pos                12U
#define USBD_USB_EPR_STAT_RX_Msk                (0x3U << USBD_USB_EPR_STAT_RX_Pos)
#define USBD_USB_EPR_STAT_RX                    USBD_USB_EPR_STAT_RX_Msk
#define USBD_USB_EPR_STAT_RX_Disabled           (0U << USBD_USB_EPR_STAT_RX_Pos)
#define USBD_USB_EPR_STAT_RX_Stall              (1U << USBD_USB_EPR_STAT_RX_Pos)
#define USBD_USB_EPR_STAT_RX_Nak                (2U << USBD_USB_EPR_STAT_RX_Pos)
#define USBD_USB_EPR_STAT_RX_Valid              (3U << USBD_USB_EPR_STAT_RX_Pos)
#define USBD_USB_EPR_DTOG_RX_Pos                14U
#define USBD_USB_EPR_DTOG_RX_Msk                (0x1U << USBD_USB_EPR_DTOG_RX_Pos)
#define USBD_USB_EPR_DTOG_RX                    USBD_USB_EPR_DTOG_RX_Msk
#define USBD_USB_EPR_CTR_RX_Pos                 15U
#define USBD_USB_EPR_CTR_RX_Msk                 (0x1U << USBD_USB_EPR_CTR_RX_Pos)
#define USBD_USB_EPR_CTR_RX                     USBD_USB_EPR_CTR_RX_Msk

/* USBD_USB_CNTR */
#define USBD_USB_CNTR_FRES_Pos                  0U
#define USBD_USB_CNTR_FRES_Msk                  (0x1U << USBD_USB_CNTR_FRES_Pos)
#define USBD_USB_CNTR_FRES                      USBD_USB_CNTR_FRES_Msk
#define USBD_USB_CNTR_PDWN_Pos                  1U
#define USBD_USB_CNTR_PDWN_Msk                  (0x1U << USBD_USB_CNTR_PDWN_Pos)
#define USBD_USB_CNTR_PDWN                      USBD_USB_CNTR_PDWN_Msk
#define USBD_USB_CNTR_LPMODE_Pos                2U
#define USBD_USB_CNTR_LPMODE_Msk                (0x1U << USBD_USB_CNTR_LPMODE_Pos)
#define USBD_USB_CNTR_LPMODE                    USBD_USB_CNTR_LPMODE_Msk
#define USBD_USB_CNTR_FSUSP_Pos                 3U
#define USBD_USB_CNTR_FSUSP_Msk                 (0x1U << USBD_USB_CNTR_FSUSP_Pos)
#define USBD_USB_CNTR_FSUSP                     USBD_USB_CNTR_FSUSP_Msk
#define USBD_USB_CNTR_RESUME_Pos                4U
#define USBD_USB_CNTR_RESUME_Msk                (0x1U << USBD_USB_CNTR_RESUME_Pos)
#define USBD_USB_CNTR_RESUME                    USBD_USB_CNTR_RESUME_Msk
#define USBD_USB_CNTR_ESOFM_Pos                 8U
#define USBD_USB_CNTR_ESOFM_Msk                 (0x1U << USBD_USB_CNTR_ESOFM_Pos)
#define USBD_USB_CNTR_ESOFM                     USBD_USB_CNTR_ESOFM_Msk
#define USBD_USB_CNTR_SOFM_Pos                  9U
#define USBD_USB_CNTR_SOFM_Msk                  (0x1U << USBD_USB_CNTR_SOFM_Pos)
#define USBD_USB_CNTR_SOFM                      USBD_USB_CNTR_SOFM_Msk
#define USBD_USB_CNTR_RESETM_Pos                10U
#define USBD_USB_CNTR_RESETM_Msk                (0x1U << USBD_USB_CNTR_RESETM_Pos)
#define USBD_USB_CNTR_RESETM                    USBD_USB_CNTR_RESETM_Msk
#define USBD_USB_CNTR_SUSPM_Pos                 11U
#define USBD_USB_CNTR_SUSPM_Msk                 (0x1U << USBD_USB_CNTR_SUSPM_Pos)
#define USBD_USB_CNTR_SUSPM                     USBD_USB_CNTR_SUSPM_Msk
#define USBD_USB_CNTR_WKUPM_Pos                 12U
#define USBD_USB_CNTR_WKUPM_Msk                 (0x1U << USBD_USB_CNTR_WKUPM_Pos)
#define USBD_USB_CNTR_WKUPM                     USBD_USB_CNTR_WKUPM_Msk
#define USBD_USB_CNTR_ERRM_Pos                  13U
#define USBD_USB_CNTR_ERRM_Msk                  (0x1U << USBD_USB_CNTR_ERRM_Pos)
#define USBD_USB_CNTR_ERRM                      USBD_USB_CNTR_ERRM_Msk
#define USBD_USB_CNTR_PMAOVRM_Pos               14U
#define USBD_USB_CNTR_PMAOVRM_Msk               (0x1U << USBD_USB_CNTR_PMAOVRM_Pos)
#define USBD_USB_CNTR_PMAOVRM                   USBD_USB_CNTR_PMAOVRM_Msk
#define USBD_USB_CNTR_CTRM_Pos                  15U
#define USBD_USB_CNTR_CTRM_Msk                  (0x1U << USBD_USB_CNTR_CTRM_Pos)
#define USBD_USB_CNTR_CTRM                      USBD_USB_CNTR_CTRM_Msk

/* USBD_USB_ISTR */
#define USBD_USB_ISTR_EP_ID_Pos                 0U
#define USBD_USB_ISTR_EP_ID_Msk                 (0xFU << USBD_USB_ISTR_EP_ID_Pos)
#define USBD_USB_ISTR_EP_ID                     USBD_USB_ISTR_EP_ID_Msk
#define USBD_USB_ISTR_DIR_Pos                   4U
#define USBD_USB_ISTR_DIR_Msk                   (0x1U << USBD_USB_ISTR_DIR_Pos)
#define USBD_USB_ISTR_DIR                       USBD_USB_ISTR_DIR_Msk
#define USBD_USB_ISTR_DIR_To                    (0U << USBD_USB_ISTR_DIR_Pos)
#define USBD_USB_ISTR_DIR_From                  (1U << USBD_USB_ISTR_DIR_Pos)
#define USBD_USB_ISTR_ESOF_Pos                  8U
#define USBD_USB_ISTR_ESOF_Msk                  (0x1U << USBD_USB_ISTR_ESOF_Pos)
#define USBD_USB_ISTR_ESOF                      USBD_USB_ISTR_ESOF_Msk
#define USBD_USB_ISTR_SOF_Pos                   9U
#define USBD_USB_ISTR_SOF_Msk                   (0x1U << USBD_USB_ISTR_SOF_Pos)
#define USBD_USB_ISTR_SOF                       USBD_USB_ISTR_SOF_Msk
#define USBD_USB_ISTR_RESET_Pos                 10U
#define USBD_USB_ISTR_RESET_Msk                 (0x1U << USBD_USB_ISTR_RESET_Pos)
#define USBD_USB_ISTR_RESET                     USBD_USB_ISTR_RESET_Msk
#define USBD_USB_ISTR_SUSP_Pos                  11U
#define USBD_USB_ISTR_SUSP_Msk                  (0x1U << USBD_USB_ISTR_SUSP_Pos)
#define USBD_USB_ISTR_SUSP                      USBD_USB_ISTR_SUSP_Msk
#define USBD_USB_ISTR_WKUP_Pos                  12U
#define USBD_USB_ISTR_WKUP_Msk                  (0x1U << USBD_USB_ISTR_WKUP_Pos)
#define USBD_USB_ISTR_WKUP                      USBD_USB_ISTR_WKUP_Msk
#define USBD_USB_ISTR_ERR_Pos                   13U
#define USBD_USB_ISTR_ERR_Msk                   (0x1U << USBD_USB_ISTR_ERR_Pos)
#define USBD_USB_ISTR_ERR                       USBD_USB_ISTR_ERR_Msk
#define USBD_USB_ISTR_PMAOVR_Pos                14U
#define USBD_USB_ISTR_PMAOVR_Msk                (0x1U << USBD_USB_ISTR_PMAOVR_Pos)
#define USBD_USB_ISTR_PMAOVR                    USBD_USB_ISTR_PMAOVR_Msk
#define USBD_USB_ISTR_CTR_Pos                   15U
#define USBD_USB_ISTR_CTR_Msk                   (0x1U << USBD_USB_ISTR_CTR_Pos)
#define USBD_USB_ISTR_CTR                       USBD_USB_ISTR_CTR_Msk

/* USBD_USB_FNR */
#define USBD_USB_FNR_FN_Pos                     0U
#define USBD_USB_FNR_FN_Msk                     (0x7FFU << USBD_USB_FNR_FN_Pos)
#define USBD_USB_FNR_FN                         USBD_USB_FNR_FN_Msk
#define USBD_USB_FNR_LSOF_Pos                   11U
#define USBD_USB_FNR_LSOF_Msk                   (0x3U << USBD_USB_FNR_LSOF_Pos)
#define USBD_USB_FNR_LSOF                       USBD_USB_FNR_LSOF_Msk
#define USBD_USB_FNR_LCK_Pos                    13U
#define USBD_USB_FNR_LCK_Msk                    (0x1U << USBD_USB_FNR_LCK_Pos)
#define USBD_USB_FNR_LCK                        USBD_USB_FNR_LCK_Msk
#define USBD_USB_FNR_RXDM_Pos                   14U
#define USBD_USB_FNR_RXDM_Msk                   (0x1U << USBD_USB_FNR_RXDM_Pos)
#define USBD_USB_FNR_RXDM                       USBD_USB_FNR_RXDM_Msk
#define USBD_USB_FNR_RXDP_Pos                   15U
#define USBD_USB_FNR_RXDP_Msk                   (0x1U << USBD_USB_FNR_RXDP_Pos)
#define USBD_USB_FNR_RXDP                       USBD_USB_FNR_RXDP_Msk

/* USBD_USB_DADDR */
#define USBD_USB_DADDR_ADD_Pos                  0U
#define USBD_USB_DADDR_ADD_Msk                  (0x7FU << USBD_USB_DADDR_ADD_Pos)
#define USBD_USB_DADDR_ADD                      USBD_USB_DADDR_ADD_Msk
#define USBD_USB_DADDR_EF_Pos                   7U
#define USBD_USB_DADDR_EF_Msk                   (0x1U << USBD_USB_DADDR_EF_Pos)
#define USBD_USB_DADDR_EF                       USBD_USB_DADDR_EF_Msk

/* USBD_USB_BTABLE */
#define USBD_USB_BTABLE_BTABLE_Pos              3U
#define USBD_USB_BTABLE_BTABLE_Msk              (0x1FFFU << USBD_USB_BTABLE_BTABLE_Pos)
#define USBD_USB_BTABLE_BTABLE                  USBD_USB_BTABLE_BTABLE_Msk

/*===========================================================================*/
/* USBRAM (16x1_512) fields.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* WWDG (v00x) fields.                                                       */
/*===========================================================================*/

/* WWDG_CTLR */
#define WWDG_CTLR_T_Pos                         0U
#define WWDG_CTLR_T_Msk                         (0x7FU << WWDG_CTLR_T_Pos)
#define WWDG_CTLR_T                             WWDG_CTLR_T_Msk
#define WWDG_CTLR_WDGA_Pos                      7U
#define WWDG_CTLR_WDGA_Msk                      (0x1U << WWDG_CTLR_WDGA_Pos)
#define WWDG_CTLR_WDGA                          WWDG_CTLR_WDGA_Msk

/* WWDG_CFGR */
#define WWDG_CFGR_W_Pos                         0U
#define WWDG_CFGR_W_Msk                         (0x7FU << WWDG_CFGR_W_Pos)
#define WWDG_CFGR_W                             WWDG_CFGR_W_Msk
#define WWDG_CFGR_WDGTB_Pos                     7U
#define WWDG_CFGR_WDGTB_Msk                     (0x3U << WWDG_CFGR_WDGTB_Pos)
#define WWDG_CFGR_WDGTB                         WWDG_CFGR_WDGTB_Msk
#define WWDG_CFGR_EWI_Pos                       9U
#define WWDG_CFGR_EWI_Msk                       (0x1U << WWDG_CFGR_EWI_Pos)
#define WWDG_CFGR_EWI                           WWDG_CFGR_EWI_Msk

/* WWDG_STATR */
#define WWDG_STATR_EWIF_Pos                     0U
#define WWDG_STATR_EWIF_Msk                     (0x1U << WWDG_STATR_EWIF_Pos)
#define WWDG_STATR_EWIF                         WWDG_STATR_EWIF_Msk

#endif /* CH32V203_H */

/** @} */
