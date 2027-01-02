/*
    ChibiOS - Copyright (C) 2026 Eric Molitor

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
 * @file    ch.c
 * @brief   Stand-in for the kernel.
 */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "ch.h"

test_kernel_t kernel;

/* Return point and reason of an assertion that is expected.*/
static jmp_buf escape;
static bool catching;
static const char *halted;

/* The interrupt is running, it cannot interrupt itself.*/
static bool interrupted;

/**
 * @brief   Runs the interrupt.
 */
static void interrupt(void) {

  if (!interrupted) {
    interrupted = true;
    (void)perform(kernel.interrupt);
    interrupted = false;
  }
}

/**
 * @brief   Enters a lock zone.
 */
void chSysLock(void) {

  CHECK(!kernel.locked);
  interrupt();
  zone_begins();
  kernel.locked = true;
}

/**
 * @brief   Leaves a lock zone.
 */
void chSysUnlock(void) {

  CHECK(kernel.locked);
  zone_ends();
  kernel.locked = false;
  interrupt();
}

/**
 * @brief   Enters a lock zone from any context.
 *
 * @return              The status before the call.
 */
syssts_t chSysGetStatusAndLockX(void) {
  syssts_t sts = kernel.locked;

  if (!sts) {
    chSysLock();
  }

  return sts;
}

/**
 * @brief   Restores the status, this can end the lock zone.
 *
 * @param[in] sts       status returned by @p chSysGetStatusAndLockX()
 */
void chSysRestoreStatusX(syssts_t sts) {

  if (!sts) {
    chSysUnlock();
  }
}

/**
 * @brief   An assertion has failed.
 *
 * @param[in] reason    reason given with the assertion
 * @param[in] file      file of the assertion
 * @param[in] line      line of the assertion
 */
void kernel_halt(const char *reason, const char *file, int line) {

  if (kernel.ignore) {
    return;
  }
  if (!catching) {
    fprintf(stderr, "%s:%d: unexpected assertion: %s\n", file, line, reason);
    exit(1);
  }
  halted = reason;
  longjmp(escape, 1);
}

/**
 * @brief   Performs a step that must end in an assertion.
 *
 * @param[in] step      step
 * @return              The reason of the assertion, @p NULL if there was none.
 */
const char *kernel_catch(step_t step) {

  halted   = NULL;
  catching = true;
  if (setjmp(escape) == 0) {
    (void)perform(step);
  }
  catching    = false;
  interrupted = false;

  return halted;
}
