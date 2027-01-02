/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "uart_app.h"
#if defined(NUS_SECURE)
#include "ble_secure.h"
#endif
#include <string.h>

static int receive(void *arg, const uint8_t *p, size_t n) {
  uart_app_t *app = arg;
  uint8_t in[NUS_CAPACITY];
  int count = nusAttReceive(&app->att, p, n, in);

  if (count <= 0) {
    return count;
  }
#if defined(BLE_BATTERY_TEST)
  if (app->steps < 2U) {
    nusSetBattery(&app->att, app->steps++ == 0U ? 79U : 80U);
  }
#endif
#if defined(SC_SOAK)
  scCountInput((unsigned)count);
#endif
  return app->write(app->io, in, (size_t)count) ? count : -1;
}

static size_t transmit(void *arg, uint8_t out[ATT_MTU], uint16_t *token) {
  uart_app_t *app = arg;
  uint8_t data[NUS_CAPACITY];
  size_t n = nusAttResponse(&app->att, out);

  (void)token;
  if (n || !nusSubscribed(&app->att)) {
    return n;
  }
#if defined(NUS_SECURE)
  if (!scReady()) {
    return 0U;
  }
#endif
  n = app->read(app->io, data);
#if defined(SC_SOAK)
  if (n) {
    scCountOutput(n);
  }
#endif
  return nusAttNotify(&app->att, data, n, out);
}

static void connected(void *arg, unsigned type, const uint8_t *address) {
  uart_app_t *app = arg;

  memset(&app->att, 0, sizeof app->att);
#if defined(BLE_BATTERY_TEST)
  app->steps = 0U;
#endif
#if defined(NUS_SECURE)
  scConnect(&app->controller, type, address);
#else
  (void)type;
  (void)address;
#endif
}

static bool poll_app(void *arg) {
  uart_app_t *app = arg;

#if defined(NUS_SECURE)
  return scPoll(&app->controller, nusSubscribed(&app->att));
#else
  if (!nusSubscribed(&app->att) && app->reset) {
    app->reset(app->io);
  }
  return true;
#endif
}

static void disconnected(void *arg) {
  uart_app_t *app = arg;

#if defined(NUS_SECURE)
  scDisconnect(&app->controller);
#endif
  memset(&app->att, 0, sizeof app->att);
  if (app->reset) {
    app->reset(app->io);
  }
}

#if defined(NUS_SECURE)
static bool encrypted(void *arg) {
  uart_app_t *app = arg;

  return scEncrypted(&app->att.gatt);
}
#endif

void uartAppConfig(ble_peripheral_config_t *cfg) {
  static const ble_controller_ops_t ops = {
    .transmit = transmit, .receive.att = receive,
#if defined(NUS_SECURE)
    .crypto = &scCrypto, .key = scKey, .encrypted = encrypted,
    .receive.smp = scSmp,
#if defined(SC_SOAK)
    .measure = scMeasure,
#endif
#endif
  };

  *cfg = (ble_peripheral_config_t) {
    .gap = &nusGap, .ops = &ops, .connected = connected,
    .poll = poll_app, .disconnected = disconnected,
#if defined(NUS_SECURE)
    .allow = scPeer,
#if defined(SC_SOAK)
    .inspect = scInspect,
#endif
#else
    .address = {0x71, 0x42, 0xA5, 0x59, 0x92, 0xD6},
#endif
  };
#if defined(NUS_SECURE)
  scAdvertiser(cfg->address);
#endif
}
