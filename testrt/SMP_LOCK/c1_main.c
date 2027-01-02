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

#include "ch.h"
#include "hal.h"

#include "smp_lock.h"

/*
 * Core 1 entry point.
 */
void c1_main(void) {

  /* Waiting for the system initialization on the other side.*/
  chSysWaitSystemState(ch_sys_running);
  chInstanceObjectInit(&ch1, &ch_core1_cfg);

  /* It is alive now.*/
  chSysUnlock();

  /* This core only uses the regular lock, the main() thread on core 0 enters
     the same zone from other states.*/
  while (true) {
    if (zone_run) {
      chSysLock();
      zone_enter(1U);
      c1_loops++;
      chSysUnlock();

      /* A gap of variable length, the hardware spinlock is not fair and an
         immediate retry could keep the other core out forever.*/
      chSysPolledDelayX((rtcnt_t)(1U + (c1_loops & 3U)));
    }
    else {
      chThdSleepMilliseconds(1);
    }
  }
}
