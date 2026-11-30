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
 * Prints a greeting and its arguments, a minimal sandbox application.
 */

#include <string.h>
#include <unistd.h>

static void print(const char *s) {
  size_t n = strlen(s);

  while (n > 0U) {
    ssize_t ret = write(STDOUT_FILENO, s, n);

    if (ret <= 0) {
      return;
    }
    s += ret;
    n -= (size_t)ret;
  }
}

int main(int argc, char *argv[], char *envp[]) {
  int i;

  (void)envp;

  print("Hello from a sandbox!\n");
  for (i = 0; i < argc; i++) {
    print("  ");
    print(argv[i]);
    print("\n");
  }

  return 0;
}
