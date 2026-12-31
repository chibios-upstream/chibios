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
 * @file    main.c
 * @brief   Host test of the controller base class.
 * @details Checks that the base class keeps the rules that are stated in
 *          @p ble_controller_interface.xml and @p ble_controller_base.xml. The
 *          test ends at the first failure.
 */

#include <stdio.h>
#include <stdlib.h>

#include "support.h"

static const char *name = "";

/**
 * @brief   Sets the name that is printed with a failed check.
 *
 * @param[in] text      name of the case
 */
void test_name(const char *text) {

  name = text;
}

/**
 * @brief   Ends the test with a message if a condition is false.
 *
 * @param[in] ok        the condition
 * @param[in] text      text of the condition
 * @param[in] file      file of the check
 * @param[in] line      line of the check
 */
void test_check(bool ok, const char *text, const char *file, int line) {

  if (!ok) {
    fprintf(stderr, "%s:%d: \"%s\" failed: %s\n", file, line, name, text);
    exit(1);
  }
}

/**
 * @brief   Runs all the tests.
 *
 * @return              Zero, a failed check does not return.
 */
int main(void) {

  test_object();
  test_state();
  test_command();
  test_argument();
  test_event();
  test_order();
  test_wakeup();
  printf("controller: passed\n");

  return 0;
}
