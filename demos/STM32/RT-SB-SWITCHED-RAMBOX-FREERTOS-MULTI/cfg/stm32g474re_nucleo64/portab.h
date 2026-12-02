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
 * @file    portab.h
 * @brief   Application portability macros and structures.
 *
 * @addtogroup application_portability
 * @{
 */

#ifndef PORTAB_H
#define PORTAB_H

/* Console of the rambox sandbox, also used for host messages, LPUART1 on
   the ST-LINK virtual COM port, configured by portab_console_config.*/
#define PORTAB_SIO_CONSOLE                  LPSIOD1

/* Serial port of the FreeRTOS sandbox, USART3 on PC10/PC11 (CN7 pins 1
   and 2), not connected to the ST-LINK.*/
#define PORTAB_SIO_SB2                      SIOD3

/* LED of the FreeRTOS sandbox.*/
#define PORTAB_LED1_PORT                    GPIOA
#define PORTAB_LED1_PAD                     GPIOA_LED_GREEN

/* Optional SD card on SPI2, SCK on PB13, MISO on PB14, MOSI on PB15 and
   CS on PB12, all on the CN10 connector.*/
#define PORTAB_MMC_SPI                      SPID2

/* Optional SD card detect switch, PB11 on the CN10 connector, high when a
   card is inserted. Targets without a card detect line leave these
   undefined and only check for the card at startup.*/
#define PORTAB_LINE_SDCD                    PAL_LINE(GPIOB, 11U)
#define PORTAB_SDCD_INSERTED                PAL_HIGH

#ifdef __cplusplus
extern "C" {
#endif
  extern const hal_sio_config_t portab_console_config;
  extern const SPIConfig portab_mmc_ls_spicfg;
  extern const SPIConfig portab_mmc_hs_spicfg;
  void portab_setup(void);
  bool portab_mmc_is_inserted(void *arg);
  bool portab_mmc_is_write_protected(void *arg);
#ifdef __cplusplus
}
#endif

#endif /* PORTAB_H */

/** @} */
