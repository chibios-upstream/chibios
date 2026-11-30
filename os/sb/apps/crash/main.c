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

/*
 * Terminates abnormally on purpose, to show that a fault only terminates
 * the sandbox running it:
 * - null, a write through a NULL pointer, outside any sandbox region.
 * - sys, a write to an NVIC register, not accessible to unprivileged code.
 * - undef, an undefined instruction.
 */

#include <stdint.h>
#include <string.h>
#include <unistd.h>

/* NVIC interrupt set-enable register 0, writing zero has no effect.*/
#define NVIC_ISER0          0xE000E100U

static void print(int fd, const char *s) {
  size_t n = strlen(s);

  while (n > 0U) {
    ssize_t ret = write(fd, s, n);

    if (ret <= 0) {
      return;
    }
    s += ret;
    n -= (size_t)ret;
  }
}

int main(int argc, char *argv[], char *envp[]) {
  const char *kind;

  (void)envp;

  kind = (argc == 2) ? argv[1] : "null";
  if (argc > 2) {
    kind = "";
  }

  if (strcmp(kind, "null") == 0) {
    /* The pointer is read from a volatile object, so the compiler cannot
       replace the store with a trap instruction.*/
    volatile uint32_t *volatile p = NULL;

    print(STDOUT_FILENO, "crash: writing through a NULL pointer\n");
    *p = 0U;
  }
  else if (strcmp(kind, "sys") == 0) {
    volatile uint32_t *volatile p = (volatile uint32_t *)NVIC_ISER0;

    print(STDOUT_FILENO, "crash: writing an NVIC register\n");
    *p = 0U;
  }
  else if (strcmp(kind, "undef") == 0) {
    print(STDOUT_FILENO, "crash: executing an undefined instruction\n");
    __builtin_trap();
  }
  else {
    print(STDERR_FILENO, "usage: crash [null|sys|undef]\n");
    return 2;
  }

  print(STDERR_FILENO, "crash: no fault\n");

  return 1;
}
