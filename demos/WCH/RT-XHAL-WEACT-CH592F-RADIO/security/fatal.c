/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "platform.h"
#include "ble_secure.h"

void scFatal(const char *why) {

  scPrint("SC error ");
  scPrint(why);
  scPrint("\n");
  chThdSleepMilliseconds(50U);
  chSysHalt(why);
  for (;;) {
  }
}
