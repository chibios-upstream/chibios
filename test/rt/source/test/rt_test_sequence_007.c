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

#include "hal.h"
#include "rt_test_root.h"

/**
 * @file    rt_test_sequence_007.c
 * @brief   Test Sequence 007 code.
 *
 * @page rt_test_sequence_007 [7] Counter Semaphores
 *
 * File: @ref rt_test_sequence_007.c
 *
 * <h2>Description</h2>
 * This sequence tests the ChibiOS/RT functionalities related to
 * counter semaphores.
 *
 * <h2>Conditions</h2>
 * This sequence is only executed if the following preprocessor condition
 * evaluates to true:
 * - CH_CFG_USE_SEMAPHORES == TRUE
 * .
 *
 * <h2>Test Cases</h2>
 * - @subpage rt_test_007_001
 * - @subpage rt_test_007_002
 * - @subpage rt_test_007_003
 * - @subpage rt_test_007_004
 * - @subpage rt_test_007_005
 * - @subpage rt_test_007_006
 * - @subpage rt_test_007_007
 * .
 */

#if (CH_CFG_USE_SEMAPHORES == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Shared code.                                                              */
/*===========================================================================*/

#include "ch.h"

static CH_MEM_GLOBAL_COHERENT_BSS semaphore_t sem1;
static CH_MEM_GLOBAL_COHERENT_BSS semaphore_t sem2;

static THD_FUNCTION(thread1, p) {

  chSemWait(&sem1);
  test_emit_token(*(char *)p);
}

static THD_FUNCTION(thread2, p) {

  (void)p;
  chThdSleep(TEST_STEP_MS(50, 2U));
  chSysLock();
  chSemSignalI(&sem1); /* For coverage reasons */
  chSchRescheduleS();
  chSysUnlock();
}

static THD_FUNCTION(thread3, p) {

  (void)p;
  chSemWait(&sem1);
  chSemSignal(&sem2);
}

static THD_FUNCTION(thread4, p) {

  chBSemSignal((binary_semaphore_t *)p);
}

/*===========================================================================*/
/* Test cases.                                                               */
/*===========================================================================*/

/**
 * @page rt_test_007_001 [7.1] Semaphore primitives, no state change
 *
 * <h2>Description</h2>
 * Wait, Signal and Reset primitives are tested. The testing thread
 * does not trigger a state change.
 *
 * <h2>Test Steps</h2>
 * - [7.1.1] The function chSemWait() is invoked, after return the
 *   counter and the returned message are tested.
 * - [7.1.2] The function chSemSignal() is invoked, after return the
 *   counter is tested.
 * - [7.1.3] The function chSemReset() is invoked, after return the
 *   counter is tested.
 * .
 */

static void rt_test_007_001_setup(void) {
  chSemObjectInit(&sem1, 1);
}

static void rt_test_007_001_teardown(void) {
  chSemReset(&sem1, 0);
  chSemObjectDispose(&sem1);
}

static void rt_test_007_001_execute(void) {

  /* [7.1.1] The function chSemWait() is invoked, after return the
     counter and the returned message are tested.*/
  test_set_step(1);
  {
    msg_t msg;

    msg = chSemWait(&sem1);
    test_assert_lock(chSemGetCounterI(&sem1) == 0, "wrong counter value");
    test_assert(MSG_OK == msg, "wrong returned message");
  }
  test_end_step(1);

  /* [7.1.2] The function chSemSignal() is invoked, after return the
     counter is tested.*/
  test_set_step(2);
  {
    chSemSignal(&sem1);
    test_assert_lock(chSemGetCounterI(&sem1) == 1, "wrong counter value");
  }
  test_end_step(2);

  /* [7.1.3] The function chSemReset() is invoked, after return the
     counter is tested.*/
  test_set_step(3);
  {
    chSemReset(&sem1, 2);
    test_assert_lock(chSemGetCounterI(&sem1) == 2, "wrong counter value");
  }
  test_end_step(3);
}

static const testcase_t rt_test_007_001 = {
  "Semaphore primitives, no state change",
  rt_test_007_001_setup,
  rt_test_007_001_teardown,
  rt_test_007_001_execute
};

/**
 * @page rt_test_007_002 [7.2] Semaphore enqueuing test
 *
 * <h2>Description</h2>
 * Mixed-priority threads are enqueued then awakened one at time to
 * verify signal selection. Equal-priority threads are then released
 * together to verify that reset preserves peer order.
 *
 * <h2>Test Steps</h2>
 * - [7.2.1] Five threads are created with mixed priority levels (not
 *   increasing nor decreasing). Threads enqueue on a semaphore
 *   initialized to zero.
 * - [7.2.2] The semaphore is signaled 5 times, first through the
 *   I-class API. The thread activation sequence and, when enabled, a
 *   ready trace message are tested.
 * - [7.2.3] Five equal-priority threads are enqueued then released
 *   using a semaphore reset with a non-default message. The thread
 *   activation sequence and, when enabled, the ready trace message are
 *   tested.
 * .
 */

static void rt_test_007_002_setup(void) {
  chSemObjectInit(&sem1, 0);
}

static void rt_test_007_002_teardown(void) {
  chSemObjectDispose(&sem1);
}

static void rt_test_007_002_execute(void) {
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
       ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
  msg_t tracemsg;
  bool found;
#endif

  /* [7.2.1] Five threads are created with mixed priority levels (not
     increasing nor decreasing). Threads enqueue on a semaphore
     initialized to zero.*/
  test_set_step(1);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE, chThdGetPriorityX()+5, thread1, "A");
    threads[1] = chThdCreateStatic(wa[1], WA_SIZE, chThdGetPriorityX()+1, thread1, "B");
    threads[2] = chThdCreateStatic(wa[2], WA_SIZE, chThdGetPriorityX()+3, thread1, "C");
    threads[3] = chThdCreateStatic(wa[3], WA_SIZE, chThdGetPriorityX()+4, thread1, "D");
    threads[4] = chThdCreateStatic(wa[4], WA_SIZE, chThdGetPriorityX()+2, thread1, "E");
  }
  test_end_step(1);

  /* [7.2.2] The semaphore is signaled 5 times, first through the
     I-class API. The thread activation sequence and, when enabled, a
     ready trace message are tested.*/
  test_set_step(2);
  {
    chSysLock();
    chSemSignalI(&sem1);
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    found = test_find_ready_trace(threads[0], CH_STATE_WTSEM, &tracemsg);
#endif
    chSchRescheduleS();
    chSysUnlock();
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    test_assert(found, "ready trace not found");
    test_assert(tracemsg == MSG_OK, "invalid ready trace message");
#endif
    chSemSignal(&sem1);
    chSemSignal(&sem1);
    chSemSignal(&sem1);
    chSemSignal(&sem1);
    test_wait_threads();
#if CH_CFG_USE_SEMAPHORES_PRIORITY
    test_assert_sequence("ADCEB", "invalid sequence");
#else
    test_assert_sequence("ABCDE", "invalid sequence");
#endif
  }
  test_end_step(2);

  /* [7.2.3] Five equal-priority threads are enqueued then released
     using a semaphore reset with a non-default message. The thread
     activation sequence and, when enabled, the ready trace message are
     tested.*/
  test_set_step(3);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE, chThdGetPriorityX()+1, thread1, "A");
    threads[1] = chThdCreateStatic(wa[1], WA_SIZE, chThdGetPriorityX()+1, thread1, "B");
    threads[2] = chThdCreateStatic(wa[2], WA_SIZE, chThdGetPriorityX()+1, thread1, "C");
    threads[3] = chThdCreateStatic(wa[3], WA_SIZE, chThdGetPriorityX()+1, thread1, "D");
    threads[4] = chThdCreateStatic(wa[4], WA_SIZE, chThdGetPriorityX()+1, thread1, "E");
    chSemResetWithMessage(&sem1, 0, MSG_TIMEOUT);
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    chSysLock();
    found = test_find_ready_trace(threads[0], CH_STATE_WTSEM, &tracemsg);
    chSysUnlock();
    test_assert(found, "ready trace not found");
    test_assert(tracemsg == MSG_TIMEOUT, "invalid ready trace message");
#endif
    test_wait_threads();
    test_assert_sequence("ABCDE", "invalid sequence");
  }
  test_end_step(3);
}

static const testcase_t rt_test_007_002 = {
  "Semaphore enqueuing test",
  rt_test_007_002_setup,
  rt_test_007_002_teardown,
  rt_test_007_002_execute
};

/**
 * @page rt_test_007_003 [7.3] Semaphore timeout test
 *
 * <h2>Description</h2>
 * Immediate, successful, and expired timed semaphore waits are
 * explored. The test expects that the semaphore wait function returns
 * the correct value and that the semaphore structure status is correct
 * after each operation.
 *
 * <h2>Test Steps</h2>
 * - [7.3.1] Immediate waits are tested with one available unit and
 *   with an empty semaphore.
 * - [7.3.2] Testing non-timeout condition.
 * - [7.3.3] Testing timeout condition.
 * .
 */

static void rt_test_007_003_setup(void) {
  chSemObjectInit(&sem1, 0);
}

static void rt_test_007_003_teardown(void) {
  chSemObjectDispose(&sem1);
}

static void rt_test_007_003_execute(void) {
  unsigned i;
  systime_t target_time;
  msg_t msg;

  /* [7.3.1] Immediate waits are tested with one available unit and
     with an empty semaphore.*/
  test_set_step(1);
  {
    chSemSignal(&sem1);
    msg = chSemWaitTimeout(&sem1, TIME_IMMEDIATE);
    test_assert(msg == MSG_OK, "wrong wake-up message");
    test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
    test_assert(sem1.cnt == 0, "counter not zero");

    msg = chSemWaitTimeout(&sem1, TIME_IMMEDIATE);
    test_assert(msg == MSG_TIMEOUT, "wrong wake-up message");
    test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
    test_assert(sem1.cnt == 0, "counter not zero");
  }
  test_end_step(1);

  /* [7.3.2] Testing non-timeout condition.*/
  test_set_step(2);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE, chThdGetPriorityX() - 1,
                                   thread2, 0);
    msg = chSemWaitTimeout(&sem1, TEST_MS2I(500));
    test_wait_threads();
    test_assert(msg == MSG_OK, "wrong wake-up message");
    test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
    test_assert(sem1.cnt == 0, "counter not zero");
  }
  test_end_step(2);

  /* [7.3.3] Testing timeout condition.*/
  test_set_step(3);
  {
    const sysinterval_t interval = TEST_STEP_MS(50, 5U);

    target_time = chTimeAddX(test_wait_tick(), 5U * interval);
    for (i = 0; i < 5; i++) {
      test_emit_token('A' + i);
      msg = chSemWaitTimeout(&sem1, interval);
      test_assert(msg == MSG_TIMEOUT, "wrong wake-up message");
      test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
      test_assert(sem1.cnt == 0, "counter not zero");
    }
    test_assert_sequence("ABCDE", "invalid sequence");
    test_assert_time_window(target_time,
                            chTimeAddX(target_time, ALLOWED_DELAY),
                            "out of time window");
  }
  test_end_step(3);
}

static const testcase_t rt_test_007_003 = {
  "Semaphore timeout test",
  rt_test_007_003_setup,
  rt_test_007_003_teardown,
  rt_test_007_003_execute
};

/**
 * @page rt_test_007_004 [7.4] Testing chSemAddCounterI() functionality
 *
 * <h2>Description</h2>
 * The functon is tested by waking up a thread then the semaphore
 * counter value is tested.
 *
 * <h2>Test Steps</h2>
 * - [7.4.1] A thread is created, it goes to wait on the semaphore.
 * - [7.4.2] The semaphore counter is increased by two, it is then
 *   tested to be one, the thread must have completed and, when
 *   enabled, its ready trace message is tested.
 * .
 */

static void rt_test_007_004_setup(void) {
  chSemObjectInit(&sem1, 0);
}

static void rt_test_007_004_teardown(void) {
  chSemObjectDispose(&sem1);
}

static void rt_test_007_004_execute(void) {
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
       ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
  msg_t tracemsg;
  bool found;
#endif

  /* [7.4.1] A thread is created, it goes to wait on the semaphore.*/
  test_set_step(1);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE, chThdGetPriorityX()+1, thread1, "A");
  }
  test_end_step(1);

  /* [7.4.2] The semaphore counter is increased by two, it is then
     tested to be one, the thread must have completed and, when
     enabled, its ready trace message is tested.*/
  test_set_step(2);
  {
    chSysLock();
    chSemAddCounterI(&sem1, 2);
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    found = test_find_ready_trace(threads[0], CH_STATE_WTSEM, &tracemsg);
#endif
    chSchRescheduleS();
    chSysUnlock();
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    test_assert(found, "ready trace not found");
    test_assert(tracemsg == MSG_OK, "invalid ready trace message");
#endif
    test_wait_threads();
    test_assert_lock(chSemGetCounterI(&sem1) == 1, "invalid counter");
    test_assert_sequence("A", "invalid sequence");
  }
  test_end_step(2);
}

static const testcase_t rt_test_007_004 = {
  "Testing chSemAddCounterI() functionality",
  rt_test_007_004_setup,
  rt_test_007_004_teardown,
  rt_test_007_004_execute
};

/**
 * @page rt_test_007_005 [7.5] Testing chSemWaitSignal() functionality
 *
 * <h2>Description</h2>
 * This test case explicitly addresses the @p chSemWaitSignal()
 * function. A thread is created that performs a wait on the signal
 * semaphore then signals the wait semaphore. The tester thread is
 * awakened from an atomic wait/signal operation. The test expects that
 * the semaphore wait function returns the correct value and that both
 * semaphore structures are correct after each operation.
 *
 * <h2>Test Steps</h2>
 * - [7.5.1] A higher priority thread is created that waits on the
 *   signal semaphore then signals the wait semaphore.
 * - [7.5.2] The function chSemSignalWait() is invoked with distinct
 *   signal and wait semaphores. Their counters and, when enabled, the
 *   signaled thread's ready trace message are tested on exit.
 * - [7.5.3] The wait semaphore is pre-signaled, then chSemSignalWait()
 *   is invoked again and verified to complete without blocking.
 * .
 */

static void rt_test_007_005_setup(void) {
  chSemObjectInit(&sem1, 0);
  chSemObjectInit(&sem2, 0);
}

static void rt_test_007_005_teardown(void) {
  test_wait_threads();
  chSemObjectDispose(&sem1);
  chSemObjectDispose(&sem2);
}

static void rt_test_007_005_execute(void) {
  msg_t msg;
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
       ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
  msg_t tracemsg;
  bool found;
#endif

  /* [7.5.1] A higher priority thread is created that waits on the
     signal semaphore then signals the wait semaphore.*/
  test_set_step(1);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE, chThdGetPriorityX()+1, thread3, 0);
  }
  test_end_step(1);

  /* [7.5.2] The function chSemSignalWait() is invoked with distinct
     signal and wait semaphores. Their counters and, when enabled, the
     signaled thread's ready trace message are tested on exit.*/
  test_set_step(2);
  {
    msg = chSemSignalWait(&sem1, &sem2);
#if ((CH_DBG_TRACE_MASK != CH_DBG_TRACE_MASK_DISABLED) &&                 \
         ((CH_DBG_TRACE_MASK & CH_DBG_TRACE_MASK_READY) != 0U))
    chSysLock();
    found = test_find_ready_trace(threads[0], CH_STATE_WTSEM, &tracemsg);
    chSysUnlock();
    test_assert(found, "ready trace not found");
    test_assert(tracemsg == MSG_OK, "invalid ready trace message");
#endif
    test_assert(msg == MSG_OK, "wrong returned message");
    test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
    test_assert(ch_queue_isempty(&sem2.queue), "queue not empty");
    test_assert((sem1.cnt == 0) && (sem2.cnt == 0), "counter not zero");
  }
  test_end_step(2);

  /* [7.5.3] The wait semaphore is pre-signaled, then chSemSignalWait()
     is invoked again and verified to complete without blocking.*/
  test_set_step(3);
  {
    chSemSignal(&sem2);
    msg = chSemSignalWait(&sem1, &sem2);
    test_assert(msg == MSG_OK, "wrong returned message");
    test_assert(ch_queue_isempty(&sem1.queue), "queue not empty");
    test_assert(ch_queue_isempty(&sem2.queue), "queue not empty");
    test_assert((sem1.cnt == 1) && (sem2.cnt == 0), "invalid counter");
  }
  test_end_step(3);
}

static const testcase_t rt_test_007_005 = {
  "Testing chSemWaitSignal() functionality",
  rt_test_007_005_setup,
  rt_test_007_005_teardown,
  rt_test_007_005_execute
};

/**
 * @page rt_test_007_006 [7.6] Testing Binary Semaphores special case
 *
 * <h2>Description</h2>
 * This test case tests the binary semaphores functionality. The test
 * both checks the binary semaphore status and the expected status of
 * the underlying counting semaphore.
 *
 * <h2>Test Steps</h2>
 * - [7.6.1] Creating a binary semaphore in "taken" state, the state is
 *   checked.
 * - [7.6.2] Resetting the binary semaphore in "taken" state, the state
 *   must not change.
 * - [7.6.3] Starting a signaler thread at a lower priority.
 * - [7.6.4] Waiting for the binary semaphore to be signaled, the
 *   semaphore is expected to be taken.
 * - [7.6.5] Signaling the binary semaphore, checking the binary
 *   semaphore state to be "not taken" and the underlying counter
 *   semaphore counter to be one.
 * - [7.6.6] Signaling the binary semaphore again, the internal state
 *   must not change from "not taken".
 * .
 */

static void rt_test_007_006_teardown(void) {
  test_wait_threads();
}

static void rt_test_007_006_execute(void) {
  binary_semaphore_t bsem;
  msg_t msg;

  /* [7.6.1] Creating a binary semaphore in "taken" state, the state is
     checked.*/
  test_set_step(1);
  {
    chBSemObjectInit(&bsem, true);
    test_assert_lock(chBSemGetStateI(&bsem) == true, "not taken");
  }
  test_end_step(1);

  /* [7.6.2] Resetting the binary semaphore in "taken" state, the state
     must not change.*/
  test_set_step(2);
  {
    chBSemReset(&bsem, true);
    test_assert_lock(chBSemGetStateI(&bsem) == true, "not taken");
  }
  test_end_step(2);

  /* [7.6.3] Starting a signaler thread at a lower priority.*/
  test_set_step(3);
  {
    threads[0] = chThdCreateStatic(wa[0], WA_SIZE,
                                   chThdGetPriorityX()-1, thread4, &bsem);
  }
  test_end_step(3);

  /* [7.6.4] Waiting for the binary semaphore to be signaled, the
     semaphore is expected to be taken.*/
  test_set_step(4);
  {
    msg = chBSemWait(&bsem);
    test_assert_lock(chBSemGetStateI(&bsem) == true, "not taken");
    test_assert(msg == MSG_OK, "unexpected message");
  }
  test_end_step(4);

  /* [7.6.5] Signaling the binary semaphore, checking the binary
     semaphore state to be "not taken" and the underlying counter
     semaphore counter to be one.*/
  test_set_step(5);
  {
    chBSemSignal(&bsem);
    test_assert_lock(chBSemGetStateI(&bsem) ==false, "still taken");
    test_assert_lock(chSemGetCounterI(&bsem.sem) == 1, "unexpected counter");
  }
  test_end_step(5);

  /* [7.6.6] Signaling the binary semaphore again, the internal state
     must not change from "not taken".*/
  test_set_step(6);
  {
    chBSemSignal(&bsem);
    test_assert_lock(chBSemGetStateI(&bsem) == false, "taken");
    test_assert_lock(chSemGetCounterI(&bsem.sem) == 1, "unexpected counter");
  }
  test_end_step(6);
}

static const testcase_t rt_test_007_006 = {
  "Testing Binary Semaphores special case",
  NULL,
  rt_test_007_006_teardown,
  rt_test_007_006_execute
};

/**
 * @page rt_test_007_007 [7.7] Semaphore counter boundaries
 *
 * <h2>Description</h2>
 * The representable semaphore counter boundaries and the operations
 * that can validly reach them are tested.
 *
 * <h2>Test Steps</h2>
 * - [7.7.1] The public counter and waiter limits are checked.
 * - [7.7.2] Signal, add-counter, and fast operations are exercised up
 *   to the maximum counter value.
 * - [7.7.3] A distinct-object signal/wait operation is verified at the
 *   maximum signal counter value.
 * .
 */

static void rt_test_007_007_setup(void) {
  chSemObjectInit(&sem1, 0);
  chSemObjectInit(&sem2, 0);
}

static void rt_test_007_007_teardown(void) {
  chSemObjectDispose(&sem1);
  chSemObjectDispose(&sem2);
}

static void rt_test_007_007_execute(void) {
  cnt_t cnt;
  msg_t msg;
  bool empty;

  /* [7.7.1] The public counter and waiter limits are checked.*/
  test_set_step(1);
  {
    test_assert(SEMAPHORE_MAX_COUNT > (cnt_t)0,
                "invalid maximum counter");
    test_assert(SEMAPHORE_MAX_WAITERS ==
                (ucnt_t)SEMAPHORE_MAX_COUNT + (ucnt_t)1,
                "invalid maximum waiters");
  }
  test_end_step(1);

  /* [7.7.2] Signal, add-counter, and fast operations are exercised up
     to the maximum counter value.*/
  test_set_step(2);
  {
    chSemReset(&sem1, SEMAPHORE_MAX_COUNT - (cnt_t)1);
    chSemSignal(&sem1);
    test_assert_lock(chSemGetCounterI(&sem1) == SEMAPHORE_MAX_COUNT,
                     "signal boundary failed");

    chSemReset(&sem1, SEMAPHORE_MAX_COUNT - (cnt_t)1);
    chSysLock();
    chSemSignalI(&sem1);
    cnt = chSemGetCounterI(&sem1);
    chSysUnlock();
    test_assert(cnt == SEMAPHORE_MAX_COUNT,
                "I-class signal boundary failed");

    chSemReset(&sem1, SEMAPHORE_MAX_COUNT - (cnt_t)2);
    chSysLock();
    chSemAddCounterI(&sem1, (cnt_t)2);
    cnt = chSemGetCounterI(&sem1);
    chSysUnlock();
    test_assert(cnt == SEMAPHORE_MAX_COUNT,
                "add-counter boundary failed");

    chSemReset(&sem1, SEMAPHORE_MAX_COUNT - (cnt_t)1);
    chSysLock();
    chSemFastSignalI(&sem1);
    cnt = chSemGetCounterI(&sem1);
    chSemFastWaitI(&sem1);
    chSysUnlock();
    test_assert(cnt == SEMAPHORE_MAX_COUNT,
                "fast signal boundary failed");
  }
  test_end_step(2);

  /* [7.7.3] A distinct-object signal/wait operation is verified at the
     maximum signal counter value.*/
  test_set_step(3);
  {
    chSemReset(&sem1, SEMAPHORE_MAX_COUNT - (cnt_t)1);
    chSemReset(&sem2, 1);
    msg = chSemSignalWait(&sem1, &sem2);
    chSysLock();
    cnt = chSemGetCounterI(&sem1);
    empty = ch_queue_isempty(&sem1.queue) &&
            ch_queue_isempty(&sem2.queue) &&
            (chSemGetCounterI(&sem2) == (cnt_t)0);
    chSysUnlock();
    test_assert(msg == MSG_OK, "wrong returned message");
    test_assert(cnt == SEMAPHORE_MAX_COUNT, "invalid signal counter");
    test_assert(empty, "invalid wait semaphore");
  }
  test_end_step(3);
}

static const testcase_t rt_test_007_007 = {
  "Semaphore counter boundaries",
  rt_test_007_007_setup,
  rt_test_007_007_teardown,
  rt_test_007_007_execute
};

/*===========================================================================*/
/* Exported data.                                                            */
/*===========================================================================*/

/**
 * @brief   Array of test cases.
 */
const testcase_t * const rt_test_sequence_007_array[] = {
  &rt_test_007_001,
  &rt_test_007_002,
  &rt_test_007_003,
  &rt_test_007_004,
  &rt_test_007_005,
  &rt_test_007_006,
  &rt_test_007_007,
  NULL
};

/**
 * @brief   Counter Semaphores.
 */
const testsequence_t rt_test_sequence_007 = {
  "Counter Semaphores",
  rt_test_sequence_007_array
};

#endif /* CH_CFG_USE_SEMAPHORES == TRUE */
