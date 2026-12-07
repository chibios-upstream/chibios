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

#include "hal.h"

#include "portab.h"

/*
 * Console configuration, 921600 baud 8N1. Full screen applications redraw
 * the whole screen on each key, a slower console makes them sluggish.
 */
const hal_sio_config_t portab_console_config = {
  .baud         = 921600U,
  .presc        = USART_PRESC1,
  .cr1          = USART_CR1_DATA8 | USART_CR1_OVER16,
  .cr2          = USART_CR2_STOP1_BITS,
  .cr3          = USART_CR3_TXFTCFG_NONFULL | USART_CR3_RXFTCFG_NONEMPTY
};

/*
 * SD card SPI configurations, SPI2 is clocked by PCLK1 at 85MHz.
 * Low speed, 332kHz (/256), used during the card initialization.
 * High speed, 21.25MHz (/4).
 */
const SPIConfig portab_mmc_ls_spicfg = {
  .mode         = SPI_MODE_FSIZE_8,
  .ssline       = PAL_LINE(GPIOB, 12U),
  .cr1          = SPI_CR1_BR_2 | SPI_CR1_BR_1 | SPI_CR1_BR_0,
  .cr2          = SPI_CR2_DS_2 | SPI_CR2_DS_1 | SPI_CR2_DS_0
};

const SPIConfig portab_mmc_hs_spicfg = {
  .mode         = SPI_MODE_FSIZE_8,
  .ssline       = PAL_LINE(GPIOB, 12U),
  .cr1          = SPI_CR1_BR_0,
  .cr2          = SPI_CR2_DS_2 | SPI_CR2_DS_1 | SPI_CR2_DS_0
};

void portab_setup(void) {

  /* USART3 pins, not configured by the board files.*/
  palSetPadMode(GPIOC, 10U, PAL_MODE_ALTERNATE(7U));
  palSetPadMode(GPIOC, 11U, PAL_MODE_ALTERNATE(7U));

  /* SPI2 pins, MISO pulled up so that a missing card reads as idle.*/
  palSetPadMode(GPIOB, 13U, PAL_MODE_ALTERNATE(5U) |
                            PAL_STM32_OSPEED_HIGHEST);
  palSetPadMode(GPIOB, 14U, PAL_MODE_ALTERNATE(5U) |
                            PAL_STM32_OSPEED_HIGHEST |
                            PAL_STM32_PUPDR_PULLUP);
  palSetPadMode(GPIOB, 15U, PAL_MODE_ALTERNATE(5U) |
                            PAL_STM32_OSPEED_HIGHEST);
  palSetPadMode(GPIOB, 12U, PAL_MODE_OUTPUT_PUSHPULL |
                            PAL_STM32_OSPEED_HIGHEST);
  palSetPad(GPIOB, 12U);

#if defined(PORTAB_LINE_SDCD)
  /* SD card detect switch.*/
  palSetLineMode(PORTAB_LINE_SDCD, PAL_MODE_INPUT_PULLUP);
#endif
}

/*
 * Card detect switch, without one the card presence is detected at
 * connection.
 */
bool portab_mmc_is_inserted(void *arg) {

  (void)arg;

#if defined(PORTAB_LINE_SDCD)
  return palReadLine(PORTAB_LINE_SDCD) == PORTAB_SDCD_INSERTED;
#else
  return true;
#endif
}

/*
 * No write protect switch.
 */
bool portab_mmc_is_write_protected(void *arg) {

  (void)arg;

  return false;
}
