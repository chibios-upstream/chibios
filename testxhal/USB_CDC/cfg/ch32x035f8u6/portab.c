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

  /*
   * The USBFS controller sets up its data lines, PC16 (D-) and PC17 (D+),
   * when the driver is started. The blink line is a spare pad, made an
   * output here.
   */
  palSetLineMode(PORTAB_BLINK_LED1, PAL_MODE_OUTPUT_PUSHPULL);
}
