/*
    ChibiOS - Copyright (C) 2026 Eric Molitor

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

/**
 * @file    support.h
 * @brief   Checks and helpers shared by the tests of the controller base class.
 * @details The tests are made of steps, a step is something that the host or
 *          the controller does. The calls that arrive at the controller and
 *          at the host are written to a text, which the tests compare.
 */

#ifndef SUPPORT_H
#define SUPPORT_H

#include "ble_controller_interface.h"

/**
 * @brief   Ends the test with a message if a condition is false.
 */
#define CHECK(c)                                                            \
  test_check((c), #c, __FILE__, __LINE__)

/**
 * @brief   Compares the calls since the last time with an expected text, the
 *          arguments are those of @p printf().
 */
#define CHECK_CALLS(...)                                                    \
  test_calls(__FILE__, __LINE__, __VA_ARGS__)

/**
 * @brief   Checks that a step ends in an assertion with a given reason. The
 *          controller cannot be used any longer.
 */
#define CHECK_ASSERTS(s, r)                                                 \
  test_asserts(__FILE__, __LINE__, (s), (r))

/**
 * @brief   Sets the steps of the controller for the next calls of
 *          @p blecProcess().
 */
#define SCRIPT(...)                                                         \
  test_script((const step_t[]) {__VA_ARGS__, NOTHING})

/**
 * @brief   Calls @p blecProcess() with these steps of the controller.
 */
#define PROCESS(...)                                                        \
  (SCRIPT(__VA_ARGS__), (void)perform(HOST_PROCESS))

/**
 * @brief   Number of elements of an array.
 */
#define ELEMENTS(a)                                                         \
  (sizeof (a) / sizeof (a)[0])

/**
 * @brief   Type of a step.
 */
typedef enum {
  /* Commands of the host.*/
  HOST_START                = BLE_HCI_START,
  HOST_ADVERTISE            = BLE_HCI_ADVERTISE,
  HOST_ADVERTISE_STOP       = BLE_HCI_ADVERTISE_STOP,
  HOST_KEY_REPLY            = BLE_HCI_KEY_REPLY,
  HOST_KEY_REFUSE           = BLE_HCI_KEY_REFUSE,
  HOST_DISCONNECT           = BLE_HCI_DISCONNECT,
  /* Other operations of the host.*/
  HOST_SEND,
  HOST_STOP,
  HOST_PROCESS,
  /* Operations with a pointer missing.*/
  HOST_START_NO_EVENTS,
  HOST_ADVERTISE_NO_PARAMETERS,
  HOST_ADVERTISE_NO_DATA,
  HOST_ADVERTISE_NO_RESPONSE,
  HOST_SEND_NO_DATA,
  HOST_KEY_REPLY_NO_KEY,
  /* Events of the controller.*/
  REPORT_COMPLETED,
  REPORT_CONNECTED,
  REPORT_DISCONNECTED,
  REPORT_RECEIVED,
  REPORT_RECEIVED_MORE,
  REPORT_SENT,
  REPORT_KEY_WANTED,
  REPORT_ENCRYPTION,
  REPORT_ENCRYPTION_FAILED,
  REPORT_FAILED,
  /* The end of a command with an error, received data without contents, and
     received data of which the controller ignores the refusal.*/
  REPORT_ERROR,
  REPORT_RECEIVED_EMPTY,
  REPORT_RECEIVED_CARELESS,
  /* Checks to be made inside of an event: the properties are valid, no command
     is pending, a wakeup does not arrive.*/
  EXPECT_INFO,
  EXPECT_NOT_BUSY,
  EXPECT_NO_WAKEUP,
  WAKEUP,
  DISPOSE,
  NOTHING
} step_t;

/* Ranges for loops: all the commands except the start, HOST_SEND is the next
   step after them, and all the events.*/
#define FIRST_COMMAND               HOST_ADVERTISE
#define LAST_COMMAND                HOST_DISCONNECT
#define FIRST_EVENT                 REPORT_COMPLETED
#define LAST_EVENT                  REPORT_FAILED

/**
 * @brief   Type of a state of the controller.
 */
typedef enum {
  STOPPED,
  STARTING,
  READY,
  /* Ready, the methods for the keys are those of the base class.*/
  READY_NO_KEYS,
  /* Ready, a disconnect command is pending.*/
  BUSY,
  FAILED,
  /* The start command has ended with an error.*/
  FAILED_START
} state_t;

/**
 * @brief   Type of the host.
 */
typedef struct {
  /* The host can get events.*/
  bool                      attached;
  /* Number of times that it refuses received data.*/
  unsigned                  refusals;
  /* Number of wakeups.*/
  unsigned                  wakeups;
  /* Step inside of the next event, and the status that it has returned.*/
  step_t                    inside;
  uint8_t                   status;
  /* Implemented interface, it is not at the begin of the object.*/
  ble_controller_events_i   events;
} test_host_t;

extern test_host_t host;

/* All that the host knows of the controller.*/
extern ble_controller_i *ctl;

/* Text of the call for each operation and event. The completed command is the
   one of the state BUSY.*/
extern const char *const calls[];

/* Name of each command in the texts.*/
extern const char *const names[];

void test_name(const char *text);
void test_check(bool ok, const char *text, const char *file, int line);
void test_calls(const char *file, int line, const char *format, ...);
void test_asserts(const char *file, int line, step_t step,
                  const char *expected);
void test_script(const step_t *steps);
void begin(state_t state);
uint8_t perform(step_t step);
void called(const char *format, ...);
const char *hex(const uint8_t *data, size_t size);
bool is_locked(void);
void zone_begins(void);
void zone_ends(void);
void host_objinit(test_host_t *self);

void test_object(void);
void test_state(void);
void test_command(void);
void test_argument(void);
void test_event(void);
void test_order(void);
void test_wakeup(void);

#endif /* SUPPORT_H */
