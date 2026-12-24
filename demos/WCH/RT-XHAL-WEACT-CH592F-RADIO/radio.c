/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor
 * Prototype using the XHAL callback driver as a first member. The generated
 * base class still owns STOP/STARTING/READY/STOPPING and configuration.
 */
#include "radio.h"

RadioDriver RADIOD1;
static const uint8_t default_config;

static const void *set_config(void *ip, const void *cfg) {

  (void)ip;
  return cfg == &default_config ? cfg : NULL;
}

static const void *select_config(void *ip, unsigned index) {

  (void)ip;
  return index == 0U ? &default_config : NULL;
}

static msg_t start(void *ip, const void *cfg) {
  RadioDriver *rp = ip;
  msg_t msg;

  if ((cfg != NULL) && (cfg != &default_config)) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (rp->pending) {
    return HAL_RET_HW_BUSY;
  }
  msg = radio_lld_start(rp);
  if (msg == HAL_RET_SUCCESS) {
    rp->base.config = &default_config;
  }
  return msg;
}

/* Completion slot stays occupied even after a thread stop. */
static void finish_i(RadioDriver *rp, radio_status_t status) {

  rp->result.status = status;
  rp->result.end = HAL_LLD_GET_CNT_VALUE();
  rp->pending = true;
  chThdResumeI(&rp->waiter, MSG_OK);
}

static void stop(void *ip, driver_state_t previous) {
  RadioDriver *rp = ip;

  chSysLock();
  radio_lld_stop(rp);
  if (previous == HAL_DRV_STATE_ACTIVE) {
    finish_i(rp, RADIO_CANCELLED);
    chSchRescheduleS();
  }
  chSysUnlock();
}

static const struct hal_cb_driver_vmt radio_vmt = {
  .dispose = __cbdrv_dispose_impl,
  .start = start,
  .stop = stop,
  .setcfg = set_config,
  .selcfg = select_config,
  .oncbset = __cbdrv_oncbset_impl
};

void radioInit(void) {

  __cbdrv_objinit_impl(&RADIOD1.base, &radio_vmt);
}

static bool frame_valid(const uint8_t *buf, size_t size, unsigned limit) {

  return (buf != NULL) && (size >= 2U) && (size <= limit + 2U) &&
         (buf[1] + 2U == size);
}

static bool valid(const radio_plan_t *p) {
  const radio_match_t *m = &p->match;

  if ((p->channel > 39U) || (p->access == 0U) || (p->crc > 0xFFFFFFU) ||
      (p->timeout_us == 0U) || (p->timeout_us > 16000U)) {
    return false;
  }
  if (p->scheduled && (((p->op != RADIO_RX) && (p->op != RADIO_RX_REPLY)) ||
                       ((int32_t)(p->arm_by - p->arm_at) <= 0))) {
    return false;
  }
  if ((p->op != RADIO_RX_REPLY) &&
      ((p->alternate != NULL) || (p->alternate_size != 0U))) {
    return false;
  }
  if (p->op == RADIO_RX_REPLY) {
    unsigned i;

    for (i = 0U; i < 2U; i++) {
      const radio_pattern_t *pat = &p->select.pattern[i];

      if ((pat->mask == 0U) || ((pat->value & pat->mask) != pat->value) ||
          (pat->max_length == 0U ? pat->length > sizeof pat->bytes :
           ((pat->length > pat->max_length) || (pat->max_length > RADIO_MAX_PAYLOAD)))) {
        return false;
      }
    }
    if (p->select.use_alt != 0U) {
      if ((p->select.use_alt > 15U) ||
          !frame_valid(p->alternate, p->alternate_size, RADIO_MAX_REPLY)) {
        return false;
      }
    }
    else if ((p->alternate != NULL) || (p->alternate_size != 0U)) {
      return false;
    }
    return (p->tx == NULL) && (p->tx_size == 0U) && (p->select.shift <= 6U) &&
           frame_valid(p->reply, p->reply_size, RADIO_MAX_REPLY);
  }
  if (p->op == RADIO_RX) {
    return (p->tx == NULL) && (p->tx_size == 0U) &&
           (p->reply == NULL) && (p->reply_size == 0U);
  }
  if (!frame_valid(p->tx, p->tx_size, RADIO_MAX_PAYLOAD)) {
    return false;
  }
  if ((p->op == RADIO_TX) || (p->op == RADIO_TX_RX)) {
    return (p->reply == NULL) && (p->reply_size == 0U);
  }
  return (p->op == RADIO_TX_RX_REPLY) &&
         ((m->listen_us == 0U) || ((m->listen_us >= RADIO_LISTEN_US) &&
                                  (m->listen_us <= 650U))) &&
         frame_valid(p->reply, p->reply_size, RADIO_MAX_REPLY) &&
         ((m->value & m->mask) == m->value) && (m->length <= RADIO_MAX_PAYLOAD) &&
         (m->count > 0U) && (m->count <= sizeof m->bytes) &&
         (m->offset >= 2U) && (m->offset + m->count <= m->length + 2U) &&
         (m->earliest <= m->latest) && (m->latest < m->publish_by) &&
         (m->publish_by <= RADIO_LISTEN_US *
          (HAL_LLD_GET_CNT_FREQUENCY() / 1000000U));
}

msg_t radioSubmit(RadioDriver *rp, const radio_plan_t *plan, uint32_t *ticket) {
  uint32_t next, previous;

  if ((rp != &RADIOD1) || (ticket == NULL) || (plan == NULL) || !valid(plan)) {
    return HAL_RET_CONFIG_ERROR;
  }
  chSysLock();
  if ((rp->base.state != HAL_DRV_STATE_READY) || rp->pending) {
    chSysUnlock();
    return HAL_RET_HW_BUSY;
  }
  chSysUnlock();

  /* Single owner. No active ticket while copying frames or settling RF.
     Only LLE is masked, never hold the kernel lock across this work. */
  if ((int32_t)(plan->arm_by - HAL_LLD_GET_CNT_VALUE()) <= 0) {
    return MSG_TIMEOUT;
  }
  if (plan->scheduled &&
      ((uint32_t)(plan->arm_at - HAL_LLD_GET_CNT_VALUE()) >
       32000U * (HAL_LLD_GET_CNT_FREQUENCY() / 1000000U))) {
    return MSG_TIMEOUT;
  }
  radio_lld_prepare(rp, plan);
  previous = rp->result.ticket;
  next = previous + 1U;
  rp->result = (radio_result_t) {.ticket = next != 0U ? next : 1U};
  chSysLock();
  if (!radio_lld_trigger(rp, plan)) {
    radio_lld_abort(rp);
    rp->result.ticket = previous;
    chSysUnlock();
    return MSG_TIMEOUT;
  }
  /* The peripheral can complete immediately. Publish the ticket and
     ACTIVE state before the kernel unlock permits its handler to run. */
  *ticket = rp->result.ticket;
  rp->base.state = HAL_DRV_STATE_ACTIVE;
  chSysUnlock();
  return HAL_RET_SUCCESS;
}

/* Called only on terminal hardware events after releasing the RF engine. */
void radioCompleteISR(RadioDriver *rp, radio_status_t status) {

  chSysLockFromISR();
  if (rp->base.state == HAL_DRV_STATE_ACTIVE) {
    finish_i(rp, status);
    __cbdrv_invoke_cb_with_transition_i(&rp->base, HAL_DRV_STATE_COMPLETE,
                                       HAL_DRV_STATE_READY);
  }
  chSysUnlockFromISR();
}

msg_t radioCancel(RadioDriver *rp, uint32_t ticket) {

  if (rp != &RADIOD1) {
    return HAL_RET_CONFIG_ERROR;
  }
  chSysLock();
  if ((rp->base.state != HAL_DRV_STATE_ACTIVE) ||
      (rp->result.ticket != ticket)) {
    chSysUnlock();
    return HAL_RET_INV_STATE;
  }
  radio_lld_abort(rp);
  rp->base.state = HAL_DRV_STATE_READY;
  finish_i(rp, RADIO_CANCELLED);
  chSchRescheduleS();
  chSysUnlock();
  return HAL_RET_SUCCESS;
}

msg_t radioWaitCompletion(RadioDriver *rp, uint32_t ticket, sysinterval_t timeout,
                          radio_result_t *result) {
  msg_t msg = MSG_OK;

  if ((rp != &RADIOD1) || (result == NULL)) {
    return HAL_RET_CONFIG_ERROR;
  }
  chSysLock();
  if ((ticket == 0U) || (rp->result.ticket != ticket) || (rp->waiter != NULL) ||
      (!rp->pending && (rp->base.state != HAL_DRV_STATE_ACTIVE))) {
    msg = HAL_RET_INV_STATE;
  }
  else {
    if (!rp->pending) {
      msg = timeout == TIME_IMMEDIATE ? MSG_TIMEOUT :
            chThdSuspendTimeoutS(&rp->waiter, timeout);
    }
    if (msg == MSG_OK) {
      *result = rp->result;
      rp->pending = false;
    }
  }
  chSysUnlock();
  return msg;
}
