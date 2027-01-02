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
 * @file    controller.h
 * @brief   Controller derived from the base class.
 */

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "ble_controller_base.h"

#include "support.h"

/**
 * @brief   Type of a controller that does what the test tells.
 */
typedef struct {
  /* Ancestor.*/
  ble_controller_base_c     base;
  /* Status returned by the operations.*/
  uint8_t                   answer;
  /* Step inside of each operation.*/
  step_t                    inside;
  /* Steps in the process method, NOTHING is the end.*/
  step_t                    script[5];
  /* Next one of them.*/
  size_t                    next;
  /* Number of calls of the process method.*/
  unsigned                  processed;
} test_controller_c;

extern test_controller_c controller;

void controller_objinit(test_controller_c *self, bool keys);
bool controller_report(test_controller_c *self, step_t step);

#endif /* CONTROLLER_H */
