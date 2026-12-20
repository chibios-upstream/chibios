/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Eric Molitor */
#include "ble_radio_xhal.h"

msg_t bleRadioExchange(RadioDriver *rp, radio_plan_t *plan, sysinterval_t guard,
                       radio_result_t *result) {
  msg_t msg;
  uint32_t ticket;
  const uint32_t ticks_ms = HAL_LLD_GET_CNT_FREQUENCY() / 1000U;

  if (!rp || !plan || !result) {
    return HAL_RET_CONFIG_ERROR;
  }
  if (plan->scheduled) {
    int32_t left = (int32_t)(plan->arm_at - HAL_LLD_GET_CNT_VALUE());

    /* Remain inside the radio's 32 ms arm horizon. The final approach
       belongs to the controller, including across counter wrap. */
    while (left > (int32_t)(18U * ticks_ms)) {
      chThdSleepMilliseconds((uint32_t)left / ticks_ms - 10U);
      left = (int32_t)(plan->arm_at - HAL_LLD_GET_CNT_VALUE());
    }
  }
  else {
    plan->arm_by = HAL_LLD_GET_CNT_VALUE() + ticks_ms;
  }
  msg = radioSubmit(rp, plan, &ticket);
  /* A missed submit deadline never publishes a ticket. An advertising
     event can miss its start under UART load too. Skip that channel and
     let the owner continue. An in-flight timeout still needs cancellation.*/
  if (msg == MSG_TIMEOUT) {
    *result = (radio_result_t) {
      .status = RADIO_LATE, .end = HAL_LLD_GET_CNT_VALUE()
    };
    return MSG_OK;
  }
  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  /* A timeout leaves the ticket outstanding. Collect the winner even
     when completion raced cancellation so the next submit is safe. */
  msg = radioWaitCompletion(rp, ticket, guard, result);
  if (msg == MSG_TIMEOUT) {
    (void)radioCancel(rp, ticket);
    msg = radioWaitCompletion(rp, ticket, TIME_IMMEDIATE, result);
  }
  return msg;
}
