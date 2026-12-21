/* SPDX-License-Identifier: Apache-2.0 OR MIT
 * Copyright (c) 2026 Eric Molitor
 * Choose either license for this file. Retain the original MIT notice
 * for the incorporated portions under either license.
 * CH572D and CH592F, 60 MHz, 1M indexed radio, nominal -10 dBm by default.
 * Adaptations of ch32fun iSLER are marked below. See NOTICE for the
 * original MIT copyright and permission notice.
 * The board port owns startup, PFIC dispatch and the SysTick time base.
 */
#include "radio.h"
#include <string.h>

#if CH5_HCLK != 60000000U
#error "This CH5 radio profile requires a 60 MHz HCLK"
#endif

#define LLE_VECTOR       Vector54
#define LLE_NUMBER       21U
#define LLE_PRIORITY     3U
#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(LLE_PRIORITY)
#error "LLE must be a kernel-aware vector"
#endif

/* LL2 is write-one-to-clear. LL3 enables the same sources. Decode
   the low nibble in the context of hw.phase. In AUTO a completion
   need not identify the direction of the last packet on air.
   TIM4 and TIM5 have separate flags in bits 16 and 17. */
#define LL_EVENT_MASK    15U
#define LL24_EXPIRED     (1U << 16)
#define LL25_EXPIRED     (1U << 17)
#define PHASE_FLAGS      (LL25_EXPIRED | LL_EVENT_MASK)
#define OWNED_FLAGS      (LL24_EXPIRED | PHASE_FLAGS)
#define CRC_ERROR        (1U << 5)
/* A CH592 CRC acknowledge at BB14 would overwrite CH572 timing.
   The START_TX bit and the two-bit BB0 mode field move as well. */
#if defined(DEMO_CH572)
#define CHIP_ID          CH5_EXPECTED_ID
#define START_TX         (1U << 24)
#define TX_CONTROL       BB(13)
#define CRC_STATUS       BB(16)
#define MODE_MASK        0x30000U
#define MODE_ON          0x20000U
#define MODE_IDLE        0x10000U
#else
#define CHIP_ID          0x92U
#define START_TX         (1U << 23)
#define TX_CONTROL       BB(11)
#define CRC_STATUS       BB(14)
#define MODE_MASK        0x300U
#define MODE_ON          0x280U
#define MODE_IDLE        0x100U
#endif
#define TX_ENABLE        (1U << 31)
#if defined(NUS_0DBM) && NUS_SOAK
/* Paired bench experiment only. Keep the same timing and bias fields. */
#define TX_CODE          0x15U
#else
#define TX_CODE          0x05U
#endif
/* LL20 profiles used with bits 17 and 16 set, including in idle.
   The individual analog controls have not all been isolated. */
#define RF_TUNE          0x558U
#define RF_TX            0x258U
#define RF_RX            0x158U
#define RX_CMD           1U
#define TX_CMD           2U
/* Local name for LL0 bit 3. Related CH587 EVT calls it SHUT and calls
   bit 2 STOP. The readback sequence below uses bit 3 on both targets. */
#define STOP_CMD         8U
#define AUTO             1U
#define TICKS_US(us)     ((us) * (CH5_HCLK / 1000000U))

#define RAM              __attribute__((section(".ramtext")))
/* The argument is a decimal word index. Multiply by four for byte
   offsets. The CPU and radio share SRAM. Order pointer and header
   writes before releasing the engine. */
#define BB(n)            (((volatile uint32_t *)0x4000C100U)[n])
#define LL(n)            (((volatile uint32_t *)0x4000C200U)[n])
#define RF(n)            (((volatile uint32_t *)0x4000D000U)[n])
#define ACK(bits)        (LL(2) = (bits))
#define CLEAR_CRC(bits)  (CRC_STATUS = (bits))
#define DMA_PTR(p)       ((uint32_t)(uintptr_t)(p))
#define BARRIER()        asm volatile ("fence" : : : "memory")
#define PAUSE4()         asm volatile ("nop\nnop\nnop\nnop" : : : "memory")

enum { IDLE, SINGLE_TX, SINGLE_RX, AUTO_TX, AUTO_RX, AUTO_REPLY,
       TX_LISTEN, LISTEN, FIRST_RX, FIRST_REPLY };

/* WCH ble_ll_hw_api_shut uses the STOP readback, four-NOP delay and
   idle state LL20 = 0x30000. Here we enter idle before issuing STOP.
   The RF/BB transitions in set_mode and stop command in quiesce adapt
   Lars Beemster's iSLERSetMode and iSLERStop (MIT). */
static RAM void set_mode(uint32_t mode) {

  /* Idle deliberately leaves RF2[16] alone. On CH592 MODE_ON also sets
     BB0[7] outside MODE_MASK. The start path clears it after selecting
     the direction, including when LL24 starts a deferred receive. */
  if (mode != 0U) {
    BB(0) = (BB(0) & ~MODE_MASK) | MODE_ON;
    RF(2) |= 0x330000U;
  }
  else {
    BB(0) = (BB(0) & ~MODE_MASK) | MODE_IDLE;
    RF(2) &= ~0x320000U;
  }
  /* The upper two bits are required even for idle. */
  LL(20) = mode | 0x30000U;
}

static RAM void quiesce(RadioDriver *rp) {

  /* Mask at the source before stopping the countdowns. Clearing a PFIC
     pending bit alone cannot consume latched LL2 flags. Drop AUTO before
     shutdown and drain flags before reusing the buffers. */
  LL(3) = 0U;
  LL(24) = 0U;
  LL(25) = 0U;
  LL(1) &= ~AUTO;
  set_mode(0U);
  if ((LL(0) & (RX_CMD | TX_CMD)) != 0U) {
    LL(0) |= STOP_CMD;
    if ((LL(0) & STOP_CMD) != 0U) {
      PAUSE4();
    }
  }
  ACK(OWNED_FLAGS);
  BARRIER();
  rp->hw.phase = IDLE;
}

/* WCH RFEND_TXCtune samples RF14[16:8] at 0xBF, 0xE7, 0xD3. This
   driver retains the iSLER upper sample of 0xE6. Sampling, interpolation
   and RF setup adapt Lars Beemster's iSLERTXCTune, iSLERTXTune and
   iSLERRXTune in ch32fun (MIT).
   Use an independent counter limit as well as LL25. A failed LL clock
   must not block drvStart or leave calibration enabled. */
static bool tune_point(unsigned index, uint32_t *sample) {
  uint32_t start;
  const uint32_t done = 3U << 25;

  RF(1) &= ~1U;
  RF(14) = (RF(14) & ~0x1FF00U) | ((0xBFU + index) << 8);
  RF(1) |= 1U;
  start = HAL_LLD_GET_CNT_VALUE();
  LL(25) = 8000U;
  while ((RF(36) & done) != done) {
    if ((LL(25) == 0U) ||
        ((uint32_t)(HAL_LLD_GET_CNT_VALUE() - start) >= TICKS_US(4100U))) {
      return false;
    }
  }
  /* Align the fields for RF14. RF36[5:0] supplies the low field and
     RF37[16:10] supplies bits 30:24. Preserve the frequency selector
     in RF14[16:8] when applying the middle sample. */
  *sample = (RF(36) & 63U) | (((RF(37) >> 10) & 127U) << 24);
  return true;
}

/* Build two ramps relative to the middle sample. Pack four entries
   per word, lowest index first. The shift, OR and byte mask preserve
   the unsigned arithmetic even when a delta exceeds a nibble.
   The shorter table forces its first and last bytes to zero. */
static void interpolate(unsigned reg, unsigned count, unsigned first,
                        unsigned mid, unsigned last, bool skip_edges) {
  unsigned i, half = count / 2U;
  uint32_t word = 0U;

  for (i = 0U; i < count; i++) {
    uint32_t value;

    if (skip_edges && ((i == 0U) || (i == count - 1U))) {
      value = 0U;
    }
    else if (i < half) {
      value = ((first - mid) * (half - i)) / half;
    }
    else {
      value = ((mid - last) * (i - half)) / half;
    }
    word |= ((value | (value << 4)) & 255U) << (8U * (i & 3U));
    if ((i & 3U) == 3U) {
      RF(reg + i / 4U) = word;
      word = 0U;
    }
  }
}

static bool calibrate(void) {
  uint32_t lo, mid, hi, start, filter;
  bool ok;

  set_mode(RF_TUNE);
  RF(1) &= ~0x100U;
  RF(10) &= ~0x1000U;
  RF(11) &= ~0x10U;
  RF(2) |= 0x20000U;
  RF(1) |= 0x10U;
  /* RF14 selector 0xBF + index gives 0xBF, 0xE6, 0xD3 in that order.
     Finish at mid for the RF14 baseline. RF40..49 take 40 low-field
     corrections, RF50..52 take 12 high-field corrections. Each point
     needs both RF36 completion bits. */
  ok = tune_point(0U, &lo) && tune_point(39U, &hi) && tune_point(20U, &mid);
  if (ok) {
    interpolate(40U, 40U, lo & 63U, mid & 63U, hi & 63U, false);
    interpolate(50U, 12U, lo >> 24, mid >> 24, hi >> 24, true);
  }
  RF(1) &= ~0x11U;
  RF(10) |= 0x1000U;
  RF(11) |= 0x10U;
  if (!ok) {
    RF(1) |= 0x100U;
    return false;
  }
  RF(14) = (RF(14) & ~0x7F00003FU) | mid;
  RF(1) |= 0x100U;

  /* Follow WCH RFEND_RXFilter. Pulse reset with the clock running and
     sample RF39 after DONE or 100 half-microsecond counts. The extra
     SysTick bound guards against a stopped LL timer. */
  /* RF20[16] selects the supplied code. Clear it while RF2[21] clocks
     the measurement. Keep four NOPs between RF3[4] edges. Start with
     RF1[12] set and wait while DONE (RF39[8]) is clear. */
  RF(20) &= ~0x10000U;
  RF(2) |= 0x200000U;
  RF(3) |= 0x10U;
  RF(3) &= ~0x10U;
  PAUSE4();
  RF(3) |= 0x10U;
  RF(1) |= 0x1000U;
  start = HAL_LLD_GET_CNT_VALUE();
  LL(25) = 100U;
  while ((LL(25) != 0U) && ((RF(39) & 0x100U) == 0U)) {
    if ((uint32_t)(HAL_LLD_GET_CNT_VALUE() - start) >= TICKS_US(100U)) {
      RF(20) |= 0x10000U;
      RF(2) &= ~0x200000U;
      return false;
    }
  }
  PAUSE4();
  /* The normal LL25 deadline still yields a sample. RF39 can change
     later, so read RF20[4:0] to see what was applied. The CH572 offset
     in RF20[10:8] is a separate input and survives this update. */
  filter = RF(39) & 31U;
  RF(20) |= 0x10000U;
  RF(20) = (RF(20) & ~31U) | filter;
  RF(2) &= ~0x200000U;
  RF(22) &= ~0x10000U;
  RF(2) |= 0x10000U;
  RF(3) |= 0x100U;
  RF(1) = (RF(1) & ~0x10000U) | 0x100000U;
  return true;
}

/* The LL timings and separate BB11 power and enable fields follow WCH
   LLE_DevInit and BB_DevInit for the selected power. The underlying
   register setup adapts Lars Beemster's iSLERDevInit (MIT). */
msg_t radio_lld_start(RadioDriver *rp) {
#if defined(DEMO_CH572)
  static const uint8_t timing[8] = {100, 110, 100, 100, 100, 100, 100, 110};
#else
  static const uint8_t timing[8] = {140, 118, 140, 110, 140, 110, 140, 118};
#endif
  unsigned i;
  bool ok;

  if ((CH5_CHIP_ID != CHIP_ID) ||
      ((CH5_CLK_SYS_CFG & CH5_CLK_SYS_MASK) != CH5_CLK_SELECT)) {
    return HAL_RET_HW_FAILURE;
  }
  pficDisableVector(LLE_NUMBER);
  quiesce(rp);
  /* These eight cold-start values do not survive loss of power. */
  for (i = 0U; i < 8U; i++) {
    LL(5U + 2U * i) = timing[i];
  }
  /* The odd LL words hold four timing pairs for the radio sequencer.
     LL24 and LL25 are separate countdowns. Pin LL21 to the tested
     startup value across driver restarts. */
  LL(21) = 0U;
  LL(31) = DMA_PTR(rp->hw.rx);
  RF(10) = 0x480U;
#if defined(DEMO_CH572)
  /* The filter offset must precede calibration. BB14 is timing here,
     including the AUTO turnaround correction for the 1M PHY.*/
  RF(18) &= ~(1U << 17);
  RF(20) = (RF(20) & ~(7U << 8)) | (3U << 8);
  BB(14) = 0x2020CU | 0x71FU;
  BB(15) = 0x50U;
  TX_CONTROL = (TX_CONTROL & 0x01FFFFFFU) | TX_ENABLE | (TX_CODE << 25);
  BB(0) &= ~0x300U;
#else
  BB(0) |= START_TX;
  CLEAR_CRC(0x3FFU);
  BB(13) = 0x50U;
  /* The six-bit power field is independent of BB11[31]. At code 5
     clearing bit 31 still produces local completions but no decodable
     advertisements on the CH592F. WCH sets it during BB init. */
  TX_CONTROL = (TX_CONTROL & 0x01FFFFFFU) | TX_ENABLE | (TX_CODE << 25);
  RF(23) = (RF(23) & ~0x7000000U) | 0x1000000U;
  BB(15) = 0x2020CU;
  BB(4) = (BB(4) & ~63U) | 14U;
#endif
  ok = calibrate();
  quiesce(rp);
  pficClearPending(LLE_NUMBER);
  if (!ok) {
    return HAL_RET_HW_FAILURE;
  }
  /* Clear only RF15[29]. This leaves the candidate bias field in
     bits 15:12 intact. The analog effect here remains uncertain. */
  RF(15) &= ~(1U << 29);
  return HAL_RET_SUCCESS;
}

void radio_lld_abort(RadioDriver *rp) {

  pficDisableVector(LLE_NUMBER);
  quiesce(rp);
  pficClearPending(LLE_NUMBER);
}

void radio_lld_stop(RadioDriver *rp) {

  radio_lld_abort(rp);
}

/* The 1M BB6 and BB4 fields match WCH BLE_SetPHYRxMode. Channel,
   PHY and TX/RX register setup adapts iSLERSetChannel,
   iSLERLinkConfig and iSLERLinkTX/RX by Lars Beemster (MIT). */
void radio_lld_prepare(RadioDriver *rp, const radio_plan_t *plan) {
  uint32_t start;

  radio_lld_abort(rp);
  if (plan->op == RADIO_RX_REPLY) {
    memcpy(rp->hw.tx, plan->reply, plan->reply_size);
    if (plan->select.use_alt != 0U) {
      memcpy(rp->hw.reply, plan->alternate, plan->alternate_size);
    }
    rp->hw.select = plan->select;
  }
  else if (plan->op != RADIO_RX) {
    memcpy(rp->hw.tx, plan->tx, plan->tx_size);
  }
  if (plan->op == RADIO_TX_RX_REPLY) {
    memcpy(rp->hw.reply, plan->reply, plan->reply_size);
    rp->hw.match = plan->match;
  }
  /* CRC status is sticky across plans. Write only the error mask.
     BB0 receives the BLE channel index. LL30 is provisional until
     AUTO selects the outgoing frame. */
  CLEAR_CRC(CRC_ERROR);
  RF(11) &= ~2U;
  BB(0) = (BB(0) & ~255U) | plan->channel;
  LL(30) = DMA_PTR(rp->hw.tx);
  LL(31) = DMA_PTR(rp->hw.rx);
#if defined(DEMO_CH572)
  BB(1) = plan->crc;
  /* CH572 AUTO exchanges use both banks. Restore the entire 1M field
     in BB9 even when a previous application selected the 2M PHY.*/
  BB(3) = plan->access;
  BB(22) = plan->crc;
  BB(24) = plan->access;
  /* Initialize both companion words, preserving their upper bytes.
     BB9[26:25] must become 01. Changing BB0 alone leaves acquisition
     dependent on the previously selected PHY. */
  BB(2) = (BB(2) & 0xFF000000U) | 0x80032DU;
  BB(23) = (BB(23) & 0xFF000000U) | 0x80032DU;
  BB(0) = (BB(0) & ~0x300U) | 0x100U;
  BB(9) = (BB(9) & ~(3U << 25)) | (1U << 25);
  BB(5) = (BB(5) & ~63U) | 0x0BU;
  BB(7) = (BB(7) & 0xFF00FC00U) | 0x79009CU;
#else
  BB(2) = plan->access;
  BB(1) = plan->crc;
  BB(6) = (BB(6) & ~0x3FFU) | 0x132U;
  BB(4) = (BB(4) & 0x00FFFFFFU) | 0x7F000000U;
#endif

  if ((plan->op == RADIO_RX) || (plan->op == RADIO_RX_REPLY)) {
    rp->hw.phase = plan->op == RADIO_RX ? SINGLE_RX : FIRST_RX;
    if (plan->scheduled) {
      /* Leave RF idle. The LL24 alarm starts RX from the LLE handler. */
      return;
    }
    if (rp->hw.phase == FIRST_RX) {
      LL(1) |= AUTO;
    }
    set_mode(RF_RX);
  }
  else {
    if ((plan->op == RADIO_TX_RX_REPLY) || (plan->op == RADIO_TX_RX)) {
      LL(1) |= AUTO;
      rp->hw.phase = plan->op == RADIO_TX_RX ? TX_LISTEN : AUTO_TX;
    }
    else {
      rp->hw.phase = SINGLE_TX;
    }
    set_mode(RF_TX);
    /* RF26[24] can stay low even on a working transmitter. */
    start = HAL_LLD_GET_CNT_VALUE();
    while (((RF(26) & (1U << 24)) == 0U) &&
           ((uint32_t)(HAL_LLD_GET_CNT_VALUE() - start) < TICKS_US(100U))) {
    }
    BB(0) |= START_TX;
    TX_CONTROL &= ~3U;
  }
  BB(0) &= ~0x80U;
}

bool radio_lld_trigger(RadioDriver *rp, const radio_plan_t *plan) {

  ACK(OWNED_FLAGS);
  pficEnableVector(LLE_NUMBER, LLE_PRIORITY);
  if (plan->scheduled) {
    uint32_t now, delay;

    rp->hw.arm_at = plan->arm_at;
    rp->hw.arm_by = plan->arm_by;
    rp->hw.timeout = 2U * plan->timeout_us;
    /* Only the alarm may interrupt until RX is armed. Round a positive
       60 MHz delta up to 2 MHz counts so it never becomes zero (cancel). */
    LL(3) = LL24_EXPIRED;
    BARRIER();
    now = HAL_LLD_GET_CNT_VALUE();
    delay = plan->arm_at - now;
    if ((int32_t)delay <= 0) {
      return false;
    }
    LL(24) = (delay + 29U) / 30U;
    return true;
  }
  LL(3) = PHASE_FLAGS;
  BARRIER();
  rp->result.armed = HAL_LLD_GET_CNT_VALUE();
  if ((int32_t)(plan->arm_by - rp->result.armed) <= 0) {
    return false;
  }
  LL(0) = ((rp->hw.phase == SINGLE_RX) || (rp->hw.phase == FIRST_RX)) ?
          RX_CMD : TX_CMD;
  LL(25) = 2U * plan->timeout_us;
  return true;
}

/* WCH RFIP_ReadRssi uses BB12[22:15]. RFIP_ReadCrc tests both BB14[5]
   and DMA byte length + 5 bit 4. Keep them separate to catch stale status.
   In ch32fun, Lars Beemster implemented iSLERRSSI and cnlohr added
   iSLERCRCOK, enabled for CH592 by Zeron (MIT). */
static RAM radio_status_t receive(RadioDriver *rp) {
  const uint8_t *rx = rp->hw.rx;
  unsigned n = rx[1];
  bool bb_error = (CRC_STATUS & CRC_ERROR) != 0U;
  bool dma_error = (rx[n + 5U] & 0x10U) != 0U;

  /* The buffer accommodates index 260 even if n is 255. Header and
     length occupy bytes 0 and 1. Payload ends before byte n + 2.
     Only an accepted receive exposes a frame pointer, which can
     survive a later request filter miss. */
  rp->result.length = n;
#if defined(DEMO_CH572)
  rp->result.rssi = (int8_t)rx[n + 4U];
#else
  rp->result.rssi = (int8_t)(BB(12) >> 15);
#endif
  if (n > RADIO_MAX_PAYLOAD) {
    return RADIO_OVERSIZE;
  }
  if (bb_error != dma_error) {
    return RADIO_CRC_DISAGREE;
  }
  if (bb_error) {
    return RADIO_BAD_CRC;
  }
  rp->result.frame = rx;
  return RADIO_RECEIVED;
}

static RAM radio_status_t match_request(RadioDriver *rp) {
  const radio_match_t *m = &rp->hw.match;
  const uint8_t *rx = rp->hw.rx;
  uint32_t gap = rp->result.rx_end - rp->result.tx_end;
  unsigned i;

  if (((rx[0] & m->mask) != m->value) || (rx[1] != m->length)) {
    return RADIO_FILTERED;
  }
  for (i = 0U; i < m->count; i++) {
    if (rx[m->offset + i] != m->bytes[i]) {
      return RADIO_FILTERED;
    }
  }
  if ((gap < m->earliest) || (gap > m->latest)) {
    return RADIO_LATE;
  }
  /* LL30 already points to the scan response. Measure both the receive
     interval and this decision from the end of the advertisement.
     This sample precedes the AUTO release. */
  rp->result.published = HAL_LLD_GET_CNT_VALUE();
  if ((uint32_t)(rp->result.published - rp->result.tx_end) >= m->publish_by) {
    rp->result.published = 0U;
    return RADIO_LATE;
  }
  return RADIO_RECEIVED;
}

static RAM radio_status_t choose_reply(RadioDriver *rp) {
  const radio_select_t *s = &rp->hw.select;
  const uint8_t *rx = rp->hw.rx;
  unsigned i;

  for (i = 0U; i < 2U; ++i) {
    const radio_pattern_t *p = &s->pattern[i];
    unsigned j, index;
    uint8_t *selected;

    if ((rx[0] & p->mask) != p->value) {
      continue;
    }
    if (p->max_length != 0U) {
      if ((rx[1] < p->length) || (rx[1] > p->max_length)) {
        continue;
      }
    }
    else {
      if (rx[1] != p->length) {
        continue;
      }
      for (j = 0U; j < p->length; ++j) {
        if (rx[2U + j] != p->bytes[j]) {
          break;
        }
      }
      if (j != p->length) {
        continue;
      }
    }
    /* The BLE binding takes NESN as bit 0 and SN as bit 1 of index.
       The owner prepared both payloads and four candidate headers.
       Only byte zero and LL30 change here. The owner checks the MIC
       after the radio exchange, outside the turnaround deadline. */
    index = (rx[0] >> s->shift) & 3U;
    selected = (s->use_alt & (1U << index)) != 0U ? rp->hw.reply : rp->hw.tx;
    selected[0] = s->headers[index];
    LL(30) = DMA_PTR(selected);
    rp->result.published = HAL_LLD_GET_CNT_VALUE();
    return RADIO_RECEIVED;
  }
  return RADIO_FILTERED;
}

/* LLE owns LL2. No intermediate transition invokes RT, a callback or
   application code. All clocks here are observations at interrupt entry. */
/* Acknowledge the active flags before dispatch as in WCH
   LLE_IRQSubHandler. AUTO release follows the BB0/BB11 writes in
   ll_scan_tx. Deadlines and reply selection belong to this driver. */
RAM CH_IRQ_HANDLER(LLE_VECTOR) {
  RadioDriver *rp = &RADIOD1;
  uint32_t now, flags, event;
  radio_status_t status = RADIO_FAULT;

  CH_IRQ_PROLOGUE();
  now = HAL_LLD_GET_CNT_VALUE();
  flags = LL(2) & LL(3) & OWNED_FLAGS;
  ACK(flags);
  BARRIER();
  if ((flags == 0U) || (rp->base.state != HAL_DRV_STATE_ACTIVE)) {
    goto leave;
  }
  if ((flags & LL24_EXPIRED) != 0U) {
    int32_t remaining = (int32_t)(rp->hw.arm_at - now);

    if (remaining > 0) {
      LL(24) = ((uint32_t)remaining + 29U) / 30U;
      goto leave;
    }
    /* Discard flags from before RX, switch LL3 to phase sources and
       measure arm latency after the RF writes. At arm_by it is already
       too late to issue LL0 even if the alarm arrived on time. */
    LL(24) = 0U;
    ACK(PHASE_FLAGS);
    LL(3) = PHASE_FLAGS;
    if (rp->hw.phase == FIRST_RX) {
      LL(1) |= AUTO;
    }
    set_mode(RF_RX);
    BB(0) &= ~0x80U;
    BARRIER();
    rp->result.armed = HAL_LLD_GET_CNT_VALUE();
    if ((int32_t)(rp->hw.arm_by - rp->result.armed) <= 0) {
      status = RADIO_LATE;
      goto finish;
    }
    LL(0) = RX_CMD;
    LL(25) = rp->hw.timeout;
    goto leave;
  }
  event = flags & LL_EVENT_MASK;
  /* LL25 is a hard phase watchdog, including reception. A tie cannot
     safely authorize a reply. Keep it distinct from a quiet RX window. */
  if ((flags & LL25_EXPIRED) != 0U) {
    status = (rp->hw.phase == AUTO_RX && event == 0U) ?
             RADIO_NO_REQUEST : RADIO_EXPIRED;
    goto finish;
  }
  /* Hold the TX control field at 01 while deciding. An accepted
     AUTO reply sets START_TX and clears the field to 00 after the
     fence. Issuing another LL0 command would start a new sequence.
     Unexpected or combined event masks fall through to RADIO_FAULT. */
  TX_CONTROL = (TX_CONTROL & ~3U) | 1U;
  switch (rp->hw.phase) {
  case SINGLE_TX:
    if (event == 2U) {
      rp->result.tx_end = now;
      status = RADIO_SENT;
    }
    break;
  case SINGLE_RX:
    if (event == 1U) {
      rp->result.rx_end = now;
      status = receive(rp);
    }
    break;
  case TX_LISTEN:
    if (event == 8U) {
      rp->result.tx_end = now;
      rp->hw.phase = LISTEN;
      LL(25) = 1300U;
      goto leave;
    }
    break;
  case LISTEN:
    if (event == 2U) {
      rp->result.rx_end = now;
      status = receive(rp);
    }
    break;
  case FIRST_RX:
    if (event == 4U) {
      rp->result.rx_end = now;
      status = receive(rp);
      if (status == RADIO_RECEIVED) {
        status = choose_reply(rp);
      }
      if (status == RADIO_RECEIVED) {
        rp->hw.phase = FIRST_REPLY;
        LL(25) = 1600U;
        BARRIER();
        BB(0) |= START_TX;
        TX_CONTROL &= ~3U;
#if defined(SC_SOAK)
        rp->result.released = HAL_LLD_GET_CNT_VALUE();
#endif
        goto leave;
      }
    }
    break;
  case FIRST_REPLY:
    if (event == 1U) {
      rp->result.tx_end = now;
      status = RADIO_REPLIED;
    }
    break;
  case AUTO_TX:
    if (event == 8U) {
      rp->result.tx_end = now;
      /* The engine has consumed the advertisement. Select the scan
         response now so a matching request only needs a release. */
      LL(30) = DMA_PTR(rp->hw.reply);
      rp->hw.phase = AUTO_RX;
      LL(25) = 2U * (rp->hw.match.listen_us != 0U ?
                     rp->hw.match.listen_us : RADIO_LISTEN_US);
      goto leave;
    }
    break;
  case AUTO_RX:
    if (event == 2U) {
      rp->result.rx_end = now;
      status = receive(rp);
      if (status == RADIO_RECEIVED) {
        status = match_request(rp);
      }
      if (status == RADIO_RECEIVED) {
        rp->hw.phase = AUTO_REPLY;
        LL(25) = 1600U;
        BARRIER();
        /* AUTO owns the transition. Never write a second start to LL0. */
        BB(0) |= START_TX;
        TX_CONTROL &= ~3U;
        goto leave;
      }
    }
    break;
  case AUTO_REPLY:
    if (event == 8U) {
      status = RADIO_REPLIED;
    }
    break;
  default:
    break;
  }
finish:
  quiesce(rp);
  radioCompleteISR(rp, status);
leave:
  CH_IRQ_EPILOGUE();
}
