/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#ifndef DEMO_BLE_SECURE_H
#define DEMO_BLE_SECURE_H

#include "ble_peripheral_xhal.h"
#include "security/platform.h"

#if defined(DEMO_CH572) && defined(BLE_KEYBOARD)
/* The keyboard has no UART data path. The longest wired input is the
   33 byte seed record.*/
#define SC_QUEUE_SIZE 36U
#elif defined(DEMO_CH572)
#define SC_QUEUE_SIZE 128U
#else
#define SC_QUEUE_SIZE 512U
#endif
#define SC_MIC_FAILURE BLE_LL_MIC_FAILURE
#define SC_TICKS(us) ((uint32_t)(us) * (HAL_LLD_GET_CNT_FREQUENCY() / 1000000U))

/* Single board-owned SMP port. The controller owns encryption state. */
void scInit(void);
void scAdvertiser(uint8_t address[6]);
bool scPeer(unsigned random, const uint8_t *address);
void scConnect(ble_controller_t *c, unsigned random, const uint8_t *address);
void scDisconnect(ble_controller_t *c);
bool scPoll(ble_controller_t *c, bool subscribed);
bool scReady(void);
bool scDataAllowed(void);
const uint8_t *scKey(void *arg);
bool scEncrypted(ble_gatt_peer_t *peer);
int scSmp(void *arg, const uint8_t *p, size_t n);
#if defined(SC_SOAK)
void scCountInput(unsigned size);
void scCountOutput(unsigned size);
void scInspect(void *arg, uint8_t channel, const radio_result_t *result);
void scMeasure(void *arg, bool begin);
#endif
void scSubscribe(uint8_t subscriptions);
void scPrint(const char *s);
void scValue(const char *name, uint32_t value);
size_t scRead(uint8_t *data, size_t count, bool wait);
#endif
