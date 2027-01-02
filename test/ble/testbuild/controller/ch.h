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
 * @file    ch.h
 * @brief   Stand-in for the kernel header.
 * @details Declares only what the controller base class uses. The tests can
 *          observe the lock zones and the assertions.
 */

#ifndef CH_H
#define CH_H

#include "ccportab.h"
#include "support.h"

/**
 * @brief   Check of a parameter.
 */
#define chDbgCheck(c)                                                       \
  chDbgAssert(c, "check")

/**
 * @brief   Assertion.
 */
#define chDbgAssert(c, r)                                                   \
  do {                                                                      \
    if (!(c)) {                                                             \
      kernel_halt(r, __FILE__, __LINE__);                                   \
    }                                                                       \
  } while (false)

/**
 * @brief   Type of a system status, true if a lock zone was active already.
 */
typedef bool syssts_t;

/**
 * @brief   Type of the state of the stand-in.
 */
typedef struct {
  /* A lock zone is active.*/
  bool                      locked;
  /* Failed assertions are ignored, as in a kernel without them.*/
  bool                      ignore;
  /* What an interrupt does before and after each lock zone.*/
  step_t                    interrupt;
} test_kernel_t;

extern test_kernel_t kernel;

void chSysLock(void);
void chSysUnlock(void);
syssts_t chSysGetStatusAndLockX(void);
void chSysRestoreStatusX(syssts_t sts);
void kernel_halt(const char *reason, const char *file, int line);
const char *kernel_catch(step_t step);

#endif /* CH_H */
