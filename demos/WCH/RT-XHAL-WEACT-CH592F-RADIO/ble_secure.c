/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * LE Secure Connections for one peripheral. Only an authenticated,
 * encrypted connection to the saved peer can use protected services. No legacy SMP.
 */
#include "ble_secure.h"
#include "security/crypto.h"
#include "security/identity.h"
#include "security/entry.h"
#include "security/platform.h"

static Identity id;
static uint32_t generation;
static bool subscriptions_dirty;
#if defined(SC_SOAK)
typedef struct {
  uint32_t events, crc, other, assessed, unacked, both;
} sc_channel_t;

static struct {
  uint32_t writes, notifications, wrong_size, tx_repeats, samples, order;
  sc_channel_t channel[37];
  unsigned current, previous;
  const ble_radio_event_t *timing;
  uint32_t woken, start;
  struct {
    uint32_t min, max;
    uint64_t total;
  } times[6];
} bench;

static uint32_t now_us(void) {

  return bleradioGetTimeX(&BLERADIOD1);
}

static void scRecordEvent(unsigned channel, ble_event_outcome_t outcome) {
  sc_channel_t *row = &bench.channel[channel];

  bench.current = channel;
  ++row->events;
  if (outcome == BLE_EVENT_BAD_CRC) {
    ++row->crc;
  }
  else if (outcome != BLE_EVENT_REPLIED) {
    ++row->other;
  }
}

/* The next valid NESN describes the previous TX, possibly after missing
   events. Attribute the outcome to the original TX channel, never the
   channel on which its acknowledgment happened to arrive. */
static void assess_reply(const ble_ll_link_t *l, uint8_t header) {
  sc_channel_t *row = &bench.channel[bench.previous];

  if (l->pending && (l->slot[l->current].frame[1] != 0U)) {
    ++row->assessed;
    if (((header >> 2) & 1U) == l->current) {
      ++bench.tx_repeats;
      ++row->unacked;
      row->both += ((header >> 3) & 1U) != l->expected;
    }
  }
  bench.previous = bench.current;
}

void scCountInput(unsigned size) {

  ++bench.writes;
  bench.wrong_size += size != BLE_ATT_VALUE_MAX;
}

/* Full encrypted frames only. All columns are microseconds after the end of
   the received packet except the fifth (CCM duration). Do not log any packet
   contents. */
static void sample(const ble_radio_event_t *ep, uint32_t start, uint32_t end) {
  const uint32_t rx_end = bleRadioRxEnd(ep);
  const uint32_t t[] = {
    ep->entered - rx_end, ep->decided - rx_end,
    bench.woken - rx_end, start - rx_end,
    end - start, end - rx_end
  };
  unsigned i;

  if ((t[0] > t[1]) || (t[1] >= t[2]) || (t[2] > t[3]) ||
      (t[3] >= t[5]) || (t[5] > 5000U)) {
    ++bench.order;
  }
  for (i = 0; i < 6U; ++i) {
    if (!bench.samples || t[i] < bench.times[i].min) {
      bench.times[i].min = t[i];
    }
    if (t[i] > bench.times[i].max) {
      bench.times[i].max = t[i];
    }
    bench.times[i].total += t[i];
  }
  ++bench.samples;
}

static void report(const ble_controller_t *b) {
  const ble_ll_link_t *l = &b->ll;
  unsigned i;

  scValue("SC stats ", b->conn.timing.interval);
  scValue(" ", l->events);
  scValue(" ", l->replies);
  scValue(" ", l->misses);
  scValue(" ", l->crc_errors);
  scValue(" ", l->late);
  scValue(" ", l->duplicates);
  scValue(" ", bench.tx_repeats);
  scValue(" ", bench.writes);
  scValue(" ", bench.notifications);
  scValue(" ", bench.wrong_size);
  scValue(" ", bench.samples);
  scValue(" ", bench.order);
  scPrint("\n");
  for (i = 0; i < 6U; ++i) {
    scValue("SC us ", i);
    scValue(" ", bench.times[i].min);
    scValue(" ", (uint32_t)(bench.times[i].total / (bench.samples ? bench.samples : 1U)));
    scValue(" ", bench.times[i].max);
    scPrint("\n");
  }
  for (i = 0; i < 37U; ++i) {
    const sc_channel_t *row = &bench.channel[i];

    scValue("SC ch ", i);
    scValue(" ", row->events);
    scValue(" ", row->crc);
    scValue(" ", row->other);
    scValue(" ", row->assessed);
    scValue(" ", row->unacked);
    scValue(" ", row->both);
    scPrint("\n");
  }
}
#endif
static void persist(void) {

  if (!scBondSave(&id, &generation)) {
    scFatal("identity commit");
  }
}

static void random_bytes(byte *p, unsigned n) {

  if (!scRandom(p, n)) {
    scFatal("entropy");
  }
}

#include "ble_smp.h"

static ble_smp_t sm;
static KeyEntry entry;
static unsigned closed;

static struct {
  uint32_t tick;
  ble_controller_t *controller;
  bool ready;
} acl;

static struct {
  byte priv[32], peer[64], dh[32];
  int result;
  bool busy;
  thread_t *worker;
  binary_semaphore_t done;
} job;

#if defined(DEMO_CH572) && !defined(DEMO_CH572_HW_AES)
/* The agreement worker runs P-256. Software AES runs on the owner stack. The
   longest path of the call graph needs 640 bytes, the macro adds the frames of
   the port. */
static THD_WORKING_AREA(waAgreement, 768);
#elif defined(DEMO_CH572)
static THD_WORKING_AREA(waAgreement, 1152);
#else
static THD_WORKING_AREA(waAgreement, 3584);
#endif
static THD_FUNCTION(agreement_worker, arg) {

  (void)arg;
  job.result = p256_ecdh_shared_secret(job.dh, job.priv, job.peer);
  wipe(job.priv, sizeof job.priv);
  chBSemSignal(&job.done);
}

static bool agreement_begin(void *arg, const byte *priv, const byte *peer) {

  (void)arg;
  if (job.busy) {
    return false;
  }
  memcpy(job.priv, priv, 32U);
  memcpy(job.peer, peer, 64U);
  job.busy = true;
  chBSemObjectInit(&job.done, true);
  job.worker = chThdCreateStatic(waAgreement, sizeof waAgreement,
                                NORMALPRIO - 1, agreement_worker, NULL);
  return true;
}

static void agreement_finish(bool wait) {
  int failed;

  if (!job.busy) {
    return;
  }
  if (!wait && (chBSemWaitTimeout(&job.done, TIME_IMMEDIATE) != MSG_OK)) {
    return;
  }
  (void)chThdWait(job.worker);
  wipe(waAgreement, sizeof waAgreement);
  failed = job.result;
  if (!wait && !closed) {
    bleSmpAgreement(&sm, failed ? NULL : job.dh);
  }
  wipe(&job, sizeof job);
}

/* Before ready, only allowlisted diagnostics go to the wired setup port.
   No packet contents, identity addresses or keys are printed. */
static void security_event(void *arg, ble_smp_event_t event, byte value) {

  (void)arg;
  if (acl.ready) {
    return;
  }
  key_clear(&entry);
  if (event == BLE_SMP_PROMPT) {
    entry.waiting = 1U;
    scPrint("SC passkey\n");
  }
  else if (event == BLE_SMP_SAVED) {
    scPrint("SC bonded\n");
  }
  else {
    scValue(event == BLE_SMP_REJECT ? "SC reject " : "SC peer reject ", value);
    scPrint("\n");
  }
}

static bool send_smp(void *arg, const byte *data, unsigned n) {

  (void)arg;
  return acl.controller && bleChannelsSend(&acl.controller->channels, BLE_L2CAP_SMP, data, n);
}

static bool save_peer(void *arg, byte type, const byte *address,
                      const byte *irk, const byte *ltk) {

  (void)arg;
  if (id.bonded || !acl.controller || acl.controller->security.stage != BLE_LL_PROTECTED) {
    return false;
  }
  id.peer_id[0] = type;
  memcpy(id.peer_id + 1, address, 6U);
  memcpy(id.peer_irk, irk, 16U);
  memcpy(id.ltk, ltk, 16U);
  id.bonded = 1U;
  persist();
  return true;
}

static void security_init(void) {
  static const ble_smp_ops_t ops = {
    .keypair = p256_gen_keypair, .random = random_bytes,
    .f4 = f4, .f5 = f5, .f6 = f6, .agreement = agreement_begin,
    .send = send_smp, .save = save_peer, .event = security_event
  };

  key_clear(&entry);
  if (!bleSmpInit(&sm, &ops, NULL, id.address, id.irk, id.bonded)) {
    scFatal("SMP init");
  }
}

static void input_digit(byte digit) {
  int result = key_digit(&entry, digit);

  if (result < 0) {
    bleSmpCancel(&sm);
  }
  else if (result == 1) {
    bleSmpPasskey(&sm, entry.value);
    key_clear(&entry);
  }
}

void scInit(void) {
  static const byte expected[16] = {
    0x66, 0xE9, 0x4B, 0xD4, 0xEF, 0x8A, 0x2C, 0x3B,
    0x88, 0x4C, 0xFA, 0x59, 0xCA, 0x34, 0x2B, 0x2E
  };
  byte seed[16] = {0}, result[16];

  scPrint("SC boot\n");
  scAes128(seed, seed, result);
  if (!same(result, expected, 16U)) {
    scFatal("AES self test");
  }
  if (!scBondOpen(&id, &generation)) {
    scFatal("reserved pages");
  }
  if (generation) {
    scSeed(id.seed);
  }
  else {
    if (!scProvision()) {
      scFatal("provision");
    }
    random_bytes(id.address, 6U);
    id.address[5] |= 0xC0U;
    random_bytes(id.irk, 16U);
  }
  /* Advance persistent entropy before starting radio service. */
  random_bytes(id.seed, 32U);
  persist();
  scValue("SC generation ", generation);
  scValue(" bonds ", id.bonded);
  scPrint("\n");
  security_init();
  scPrint("SC advertising\n");
}

void scAdvertiser(uint8_t address[6]) {

  memcpy(address, id.address, 6U);
}

bool scPeer(unsigned random, const uint8_t *addr) {

  return bleGapPeer(random, addr, id.bonded ? id.peer_id : NULL, id.peer_irk, scAes128);
}

void scConnect(ble_controller_t *b, unsigned random, const uint8_t *addr) {

#if defined(SC_SOAK)
  memset(&bench, 0, sizeof bench);
#endif
  closed = 0;
  wipe(&acl, sizeof acl);
  acl.controller = b;
  bleSmpStart(&sm, random, addr);
  acl.tick = HAL_LLD_GET_CNT_VALUE();
  scPrint("SC link\n");
}

bool scReady(void) {

  return acl.ready && scDataAllowed();
}

bool scDataAllowed(void) {

  return bleSmpAuthorized(&sm) && id.bonded &&
         acl.controller && acl.controller->security.stage == BLE_LL_PROTECTED &&
         !acl.controller->security.error && !closed;
}

void scSubscribe(uint8_t subscriptions) {

  if (scDataAllowed() && !(subscriptions & ~3U) &&
      (id.notify != subscriptions)) {
    /* A CCCD can change repeatedly in a single connection. Avoid a
       sector erase while the next radio event is already scheduled.*/
    id.notify = subscriptions;
    subscriptions_dirty = true;
  }
}

bool scPoll(ble_controller_t *b, bool subscribed) {
  uint32_t now = HAL_LLD_GET_CNT_VALUE();
  byte data[32];
  size_t n, i, drained = 0U;

  if (b->security.error) {
    closed = b->security.error;
    return false;
  }
  agreement_finish(false);
  if (!acl.ready && !closed) {
    /* Drain at most one queue of setup bytes per poll. RX interrupts
       remain enabled. A byte arriving after the final drain can become
       application data while the ready message is still in flight.
       The wired peer must wait for the complete SC ready line. */
    do {
      n = scRead(data, sizeof data, false);
      drained += n;
      if (entry.waiting) {
        for (i = 0U; i < n; ++i) {
          input_digit(data[i]);
        }
      }
    } while ((n == sizeof data) && (drained < SC_QUEUE_SIZE));
    wipe(data, sizeof data);
  }
  if (!closed) {
    uint32_t ms = (now - acl.tick) / SC_TICKS(1000U);

    acl.tick += ms * SC_TICKS(1000U);
    bleSmpPoll(&sm, ms, (b->security.stage == BLE_LL_CLEAR) && b->ll.pending);
    closed = sm.error;
  }
  if (scDataAllowed() && subscribed && !acl.ready) {
    scPrint("SC ready\n");
    acl.ready = true;
  }
  return !closed;
}

void scDisconnect(ble_controller_t *b) {

  if (b->security.error) {
    closed = b->security.error;
  }
  agreement_finish(true);
  if (subscriptions_dirty) {
    persist();
    subscriptions_dirty = false;
  }
#if defined(SC_SOAK)
  report(b);
#endif
  scValue("SC down ", closed);
  scValue(" phase ", sm.phase);
  scPrint("\n");
  wipe(&acl, sizeof acl);
  security_init();
  scPrint("SC advertising\n");
}

int scSmp(void *arg, const uint8_t *p, size_t n) {

  (void)arg;

  if (n == 0U || n > 65U) {
    return -1;
  }
  bleSmpReceive(&sm, p, n);
  if (sm.error) {
    closed = sm.error;
  }
  return closed ? -1 : 0;
}

const uint8_t *scKey(void *arg) {

  (void)arg;
  return closed ? NULL : bleSmpKey(&sm, id.ltk);
}

bool scEncrypted(ble_gatt_peer_t *peer) {
  bool resume = id.bonded;

  if (closed || !acl.controller || acl.controller->security.stage != BLE_LL_PROTECTED) {
    return false;
  }
  bleSmpEncrypted(&sm);
  closed = sm.error;
  if (closed) {
    return false;
  }
  peer->subscriptions = resume ? id.notify : 0U;
  scPrint(resume ? "SC encrypted resume\n" : "SC encrypted fresh\n");
  return true;
}

#if defined(SC_SOAK)
void scCountOutput(unsigned size) {

  ++bench.notifications;
  bench.wrong_size += size != BLE_ATT_VALUE_MAX;
}

void scInspect(void *arg, const ble_radio_event_t *ep) {
  const uint8_t *frame = bleRadioRxFrame(ep);

  (void)arg;
  bench.woken = now_us();
  scRecordEvent(ep->operation.channel, ep->outcome);
  bench.timing = NULL;
  if (ep->outcome == BLE_EVENT_REPLIED) {
    assess_reply(&acl.controller->ll, frame[0]);
    if (acl.ready && frame[1] == 31U) {
      bench.timing = ep;
    }
  }
}

void scMeasure(void *arg, bool begin) {

  (void)arg;
  if (bench.timing) {
    if (begin) {
      bench.start = now_us();
    }
    else {
      sample(bench.timing, bench.start, now_us());
      bench.timing = NULL;
    }
  }
}
#endif
