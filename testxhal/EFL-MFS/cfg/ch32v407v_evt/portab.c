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

void portab_setup(void) {

  palSetLineMode(PORTAB_LINE_BUTTON, PAL_MODE_INPUT_PULLDOWN);

  /* USART1, PA9 is TX and PA10 is RX, connected to the WCH-Link.*/
  palSetPadMode(GPIOA, 9U, PAL_MODE_ALTERNATE_PUSHPULL);
  palSetPadMode(GPIOA, 10U, PAL_MODE_INPUT_PULLUP);
}
