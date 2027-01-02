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
 * @brief   Host test of the link layer core.
 */

#include <stdio.h>
#include <stdlib.h>

#include "support.h"

static unsigned checks;
static const char *name = "";

/**
 * @brief   Sets the name that is printed with a failed check.
 *
 * @param[in] text      name of the test or of the row of its table
 */
void test_name(const char *text) {

  name = text;
}

/**
 * @brief   Counts a check. The first one that fails ends the test.
 *
 * @param[in] ok        result of the check
 * @param[in] text      text of the condition
 * @param[in] file      file of the check
 * @param[in] line      line of the check
 */
void test_check(bool ok, const char *text, const char *file, int line) {

  checks++;
  if (!ok) {
    fprintf(stderr, "%s:%d: \"%s\" failed: %s\n", file, line, name, text);
    exit(1);
  }
}

/**
 * @brief   Runs all the tests.
 *
 * @return              Zero, all the checks passed.
 */
int main(void) {

  test_access();
  test_connect();
  test_channel();
  test_event();
  test_sequence();
  test_control();

  printf("ll: %u checks passed\n", checks);

  return 0;
}
