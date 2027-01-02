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

/**
 * @file        ble_controller_base.h
 * @brief       Generated BLE Controller Base header.
 * @note        This is a generated file, do not edit directly.
 *
 * @addtogroup  BLE_CONTROLLER_BASE
 * @brief       Common base class for BLE controllers.
 * @details     This abstract class implements the controller interface and the
 *              rules that are the same for all controllers: the states, one
 *              command at a time, the end of the events after a failure and
 *              the checks of the parameters. A derived class implements the
 *              operations and reports the events with the functions of this
 *              class, never by calling the events interface itself. It is also
 *              up to the derived class that a connection survives late calls
 *              of @p blecProcess() as the interface demands. <h2>Operations of
 *              a derived class</h2> They are called after the checks and
 *              return @p BLE_HCI_SUCCESS or the reason why the operation is
 *              refused. An operation never reports an event itself, except the
 *              wakeup, also not when a library calls back from inside of it:
 *              the event is kept for the process method. An accepted command
 *              must end with @p __blecb_completed(), unless the controller is
 *              stopped or fails first. The methods for the keys are only
 *              called if the properties include @p BLE_HCI_FEATURE_ENCRYPTION.
 *              Without encryption the table takes @p __blecb_key_reply_impl()
 *              and @p __blecb_key_refuse_impl(). <h2>Events of a derived
 *              class</h2> They are only reported from inside the process
 *              method, except the wakeup. When @p __blecb_received() returns
 *              @p false and the controller has not failed the process method
 *              must return, and offer the same data again before anything else
 *              when it is called the next time, also before events of other
 *              connections. After a failure the functions do nothing and @p
 *              __blecb_received() returns @p false.
 * @{
 */

#ifndef BLE_CONTROLLER_BASE_H
#define BLE_CONTROLLER_BASE_H

#include "oop_base_object.h"
#include "ble_controller_interface.h"

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Module pre-compile time settings.                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module macros.                                                            */
/*===========================================================================*/

/*===========================================================================*/
/* Module data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief       Type of the state of a controller.
 */
typedef enum {
  /**
   * @brief       Not initialized.
   */
  BLE_CONTROLLER_UNINIT = 0,
  /**
   * @brief       Stopped.
   */
  BLE_CONTROLLER_STOP = 1,
  /**
   * @brief       The start command has not ended.
   */
  BLE_CONTROLLER_STARTING = 2,
  /**
   * @brief       Ready.
   */
  BLE_CONTROLLER_READY = 3,
  /**
   * @brief       Failed, it can only be stopped.
   */
  BLE_CONTROLLER_FAILED = 4
} ble_controller_state_t;

/**
 * @class       ble_controller_base_c
 * @extends     base_object_c
 * @implements  ble_controller_i
 *
 * @brief       Base class of all BLE controllers.
 *
 * @name        Class @p ble_controller_base_c structures
 * @{
 */

/**
 * @brief       Type of a BLE controller base class.
 */
typedef struct ble_controller_base ble_controller_base_c;

/**
 * @brief       Class @p ble_controller_base_c virtual methods table.
 */
struct ble_controller_base_vmt {
  /* From base_object_c.*/
  void (*dispose)(void *ip);
  /* From ble_controller_base_c.*/
  uint8_t (*start)(void *ip);
  void (*stop)(void *ip);
  void (*process)(void *ip);
  uint8_t (*advertise)(void *ip, const ble_hci_advertising_t *advertising);
  uint8_t (*advertise_stop)(void *ip);
  uint8_t (*send)(void *ip, ble_hci_handle_t handle, bool first, const uint8_t *data, size_t size);
  uint8_t (*key_reply)(void *ip, ble_hci_handle_t handle, const uint8_t *key);
  uint8_t (*key_refuse)(void *ip, ble_hci_handle_t handle);
  uint8_t (*disconnect)(void *ip, ble_hci_handle_t handle, uint8_t reason);
};

/**
 * @brief       Structure representing a BLE controller base class.
 */
struct ble_controller_base {
  /**
   * @brief       Virtual Methods Table.
   */
  const struct ble_controller_base_vmt *vmt;
  /**
   * @brief       Implemented interface @p ble_controller_i.
   */
  ble_controller_i          blec;
  /**
   * @brief       State of the controller.
   * @note        It changes inside a lock zone, together with @p events,
   *              because a wakeup can come from an interrupt or from another
   *              core.
   */
  ble_controller_state_t    state;
  /**
   * @brief       Command that is given or pending, if @p busy is set.
   */
  ble_hci_command_t         command;
  /**
   * @brief       A command is given or pending.
   */
  bool                      busy;
  /**
   * @brief       The process method is running.
   */
  bool                      processing;
  /**
   * @brief       An operation of the derived class is running.
   */
  bool                      operating;
  /**
   * @brief       The host has refused data that must be offered again.
   */
  bool                      refused;
  /**
   * @brief       Properties, written by the derived class.
   * @note        They must be valid before the start command ends. This class
   *              clears them at the creation and does not change them later.
   */
  ble_hci_info_t            info;
  /**
   * @brief       Events of the host, @p NULL if stopped.
   */
  ble_controller_events_i   *events;
};
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  /* Methods of ble_controller_base_c.*/
  void *__blecb_objinit_impl(void *ip, const void *vmt);
  void __blecb_dispose_impl(void *ip);
  uint8_t __blecb_key_reply_impl(void *ip, ble_hci_handle_t handle,
                                 const uint8_t *key);
  uint8_t __blecb_key_refuse_impl(void *ip, ble_hci_handle_t handle);
  void __blecb_wakeup_x(void *ip);
  void __blecb_completed(void *ip, uint8_t status);
  void __blecb_connected(void *ip, const ble_hci_connection_t *connection);
  void __blecb_disconnected(void *ip, ble_hci_handle_t handle, uint8_t reason);
  bool __blecb_received(void *ip, ble_hci_handle_t handle, bool first,
                        const uint8_t *data, size_t size);
  void __blecb_sent(void *ip, ble_hci_handle_t handle, unsigned count);
  void __blecb_key_wanted(void *ip, ble_hci_handle_t handle,
                          const uint8_t *random, uint16_t diversifier);
  void __blecb_encryption(void *ip, ble_hci_handle_t handle, uint8_t status,
                          bool enabled);
  void __blecb_failed(void *ip, uint8_t reason);
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

/**
 * @name        Virtual methods of ble_controller_base_c
 * @{
 */
/**
 * @brief       Resets the controller and prepares it.
 * @note        If it refuses it must not have called @p __blecb_wakeup_x().
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_start(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->start(ip);
}

/**
 * @brief       Stops the controller.
 * @note        It is not called if the controller is stopped already. What was
 *              going on ends here: nothing of it can be reported after it
 *              returns, also not after another start, and the interrupts that
 *              call @p __blecb_wakeup_x() are off.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline void __blecb_stop(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  self->vmt->stop(ip);
}

/**
 * @brief       Reports the pending events and does the deferred work.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline void __blecb_process(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  self->vmt->process(ip);
}

/**
 * @brief       Starts advertising.
 * @note        The parameters are valid. The state of the advertising is not
 *              checked.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     advertising   Parameters and data.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_advertise(void *ip,
                                        const ble_hci_advertising_t *advertising) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->advertise(ip, advertising);
}

/**
 * @brief       Stops advertising.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_advertise_stop(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->advertise_stop(ip);
}

/**
 * @brief       Sends data on a connection, using one transmit buffer.
 * @note        The size is valid. The connection and the free buffers are not
 *              checked.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     first         @p true if an L2CAP packet begins here.
 * @param[in]     data          Data to send.
 * @param[in]     size          Size of the data.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_send(void *ip, ble_hci_handle_t handle,
                                   bool first, const uint8_t *data,
                                   size_t size) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->send(ip, handle, first, data, size);
}

/**
 * @brief       Gives the key of a connection.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     key           Long term key, 16 octets, least significant
 *                              first.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 * @retval BLE_HCI_UNSUPPORTED  If the derived class does not implement it.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_key_reply(void *ip, ble_hci_handle_t handle,
                                        const uint8_t *key) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->key_reply(ip, handle, key);
}

/**
 * @brief       Tells that there is no key for a connection.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 * @retval BLE_HCI_UNSUPPORTED  If the derived class does not implement it.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_key_refuse(void *ip, ble_hci_handle_t handle) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->key_refuse(ip, handle);
}

/**
 * @brief       Closes a connection.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     reason        Reason code for the peer.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
CC_FORCE_INLINE
static inline uint8_t __blecb_disconnect(void *ip, ble_hci_handle_t handle,
                                         uint8_t reason) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  return self->vmt->disconnect(ip, handle, reason);
}
/** @} */

#endif /* BLE_CONTROLLER_BASE_H */

/** @} */
