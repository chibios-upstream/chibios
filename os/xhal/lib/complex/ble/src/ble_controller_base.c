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
 * @file        ble_controller_base.c
 * @brief       Generated BLE Controller Base source.
 * @note        This is a generated file, do not edit directly.
 *
 * @addtogroup  BLE_CONTROLLER_BASE
 * @{
 */

#include "ch.h"
#include "ble_controller_base.h"

/*===========================================================================*/
/* Module local definitions.                                                 */
/*===========================================================================*/

/*===========================================================================*/
/* Module local macros.                                                      */
/*===========================================================================*/

/*===========================================================================*/
/* Module exported variables.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module local types.                                                       */
/*===========================================================================*/

/*===========================================================================*/
/* Module local variables.                                                   */
/*===========================================================================*/

/*===========================================================================*/
/* Module local functions.                                                   */
/*===========================================================================*/

/**
 * @brief       Tells if a command can be accepted.
 *
 * @param[in]     self          The controller.
 * @return                      The answer.
 *
 * @notapi
 */
static bool blecb_can_accept(const ble_controller_base_c *self) {

  return (self->state == BLE_CONTROLLER_READY) && !self->busy;
}

/**
 * @brief       Reserves the controller for a command.
 *
 * @param[in,out] self          The controller.
 * @param[in]     command       The command.
 *
 * @notapi
 */
static void blecb_begin(ble_controller_base_c *self, ble_hci_command_t command) {

  self->command   = command;
  self->busy      = true;
  self->operating = true;
}

/**
 * @brief       The derived class has accepted or refused the command.
 *
 * @param[in,out] self          The controller.
 * @param[in]     status        Result of the derived class.
 * @return                      The status.
 *
 * @notapi
 */
static uint8_t blecb_end(ble_controller_base_c *self, uint8_t status) {

  self->operating = false;
  if (status != BLE_HCI_SUCCESS) {
    self->busy = false;
  }

  return status;
}

/**
 * @brief       Tells if an event of a ready controller can be reported.
 *
 * @param[in]     self          The controller.
 * @return                      The answer.
 * @retval false                If the controller has failed.
 *
 * @notapi
 */
static bool blecb_can_report(const ble_controller_base_c *self) {

  chDbgAssert(self->processing && !self->operating && !self->refused,
              "not allowed now");
  chDbgAssert(self->state != BLE_CONTROLLER_STARTING, "not ready");

  return self->state != BLE_CONTROLLER_FAILED;
}

/*===========================================================================*/
/* Module exported functions.                                                */
/*===========================================================================*/

/*===========================================================================*/
/* Module class "ble_controller_base_c" methods.                             */
/*===========================================================================*/

/**
 * @name        Interfaces implementation of ble_controller_base_c
 * @{
 */
/**
 * @brief       Implementation of interface method @p blecGetInfo().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @return                      The properties, the pointer does not change.
 */
static const ble_hci_info_t *__blecb_blec_get_info_impl(void *ip) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);

  return &self->info;
}

/**
 * @brief       Implementation of interface method @p blecStart().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     events        Host events, must exist until @p blecStop()
 *                              returns.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_start_impl(void *ip,
                                       ble_controller_events_i *events) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);
  uint8_t status;

  chDbgCheck((self != NULL) && (events != NULL));
  chDbgAssert(self->state == BLE_CONTROLLER_STOP, "invalid state");

  /* Wakeups are possible before the method of the derived class returns.*/
  chSysLock();
  self->events = events;
  self->state  = BLE_CONTROLLER_STARTING;
  chSysUnlock();

  blecb_begin(self, BLE_HCI_START);
  status = blecb_end(self, self->vmt->start(self));
  if (status != BLE_HCI_SUCCESS) {
    chSysLock();
    self->state  = BLE_CONTROLLER_STOP;
    self->events = NULL;
    chSysUnlock();
  }

  return status;
}

/**
 * @brief       Implementation of interface method @p blecStop().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 */
static void __blecb_blec_stop_impl(void *ip) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);
  chDbgAssert(self->state != BLE_CONTROLLER_UNINIT, "invalid state");
  chDbgAssert(!self->processing, "called from an event");

  if (self->state != BLE_CONTROLLER_STOP) {
    self->vmt->stop(self);

    chSysLock();
    self->state  = BLE_CONTROLLER_STOP;
    self->events = NULL;
    chSysUnlock();

    self->busy    = false;
    self->refused = false;
  }
}

/**
 * @brief       Implementation of interface method @p blecProcess().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 */
static void __blecb_blec_process_impl(void *ip) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);
  chDbgAssert((self->state == BLE_CONTROLLER_STARTING) ||
              (self->state == BLE_CONTROLLER_READY) ||
              (self->state == BLE_CONTROLLER_FAILED), "invalid state");
  chDbgAssert(!self->processing, "called from an event");

  if (self->state != BLE_CONTROLLER_FAILED) {
    self->processing = true;
    self->vmt->process(self);
    self->processing = false;
  }
}

/**
 * @brief       Implementation of interface method @p blecAdvertise().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     advertising   Parameters and data.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_advertise_impl(void *ip,
                                           const ble_hci_advertising_t *advertising) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck((self != NULL) && (advertising != NULL));
  chDbgCheck((advertising->data != NULL) || (advertising->data_size == 0U));
  chDbgCheck((advertising->response != NULL) ||
             (advertising->response_size == 0U));

  if (!blecb_can_accept(self)) {
    return BLE_HCI_DISALLOWED;
  }

  if ((advertising->data_size > 31U) || (advertising->response_size > 31U) ||
      (advertising->interval_min < 0x0020U) ||
      (advertising->interval_max > 0x4000U) ||
      (advertising->interval_min > advertising->interval_max) ||
      (advertising->own.type > BLE_HCI_ADDRESS_RANDOM)) {
    return BLE_HCI_INVALID_PARAMETERS;
  }
  if ((advertising->type != BLE_HCI_ADVERTISING_CONNECTABLE) &&
      (advertising->type != BLE_HCI_ADVERTISING_SCANNABLE) &&
      (advertising->type != BLE_HCI_ADVERTISING_NONCONNECTABLE)) {
    return BLE_HCI_INVALID_PARAMETERS;
  }
  if ((advertising->own.type == BLE_HCI_ADDRESS_PUBLIC) &&
      ((self->info.features & BLE_HCI_FEATURE_PUBLIC_ADDRESS) == 0U)) {
    return BLE_HCI_INVALID_PARAMETERS;
  }
  if ((advertising->type == BLE_HCI_ADVERTISING_CONNECTABLE) &&
      (self->info.links == 0U)) {
    return BLE_HCI_UNSUPPORTED;
  }

  blecb_begin(self, BLE_HCI_ADVERTISE);

  return blecb_end(self, self->vmt->advertise(self, advertising));
}

/**
 * @brief       Implementation of interface method @p blecAdvertiseStop().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_advertise_stop_impl(void *ip) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);

  if (!blecb_can_accept(self)) {
    return BLE_HCI_DISALLOWED;
  }

  blecb_begin(self, BLE_HCI_ADVERTISE_STOP);

  return blecb_end(self, self->vmt->advertise_stop(self));
}

/**
 * @brief       Implementation of interface method @p blecSend().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     handle        Connection.
 * @param[in]     first         @p true if an L2CAP packet begins here, @p
 *                              false if the data continues the previous one.
 * @param[in]     data          Data to send, it is copied.
 * @param[in]     size          Size of the data, from one to @p acl_size.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_send_impl(void *ip, ble_hci_handle_t handle,
                                      bool first, const uint8_t *data,
                                      size_t size) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);
  uint8_t status;

  chDbgCheck((self != NULL) && (data != NULL));

  if (self->state != BLE_CONTROLLER_READY) {
    return BLE_HCI_DISALLOWED;
  }
  if ((size == 0U) || (size > self->info.acl_size)) {
    return BLE_HCI_INVALID_PARAMETERS;
  }

  self->operating = true;
  status = self->vmt->send(self, handle, first, data, size);
  self->operating = false;

  return status;
}

/**
 * @brief       Implementation of interface method @p blecKeyReply().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     handle        Connection.
 * @param[in]     key           Long term key, 16 octets, least significant
 *                              first.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_key_reply_impl(void *ip, ble_hci_handle_t handle,
                                           const uint8_t *key) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck((self != NULL) && (key != NULL));

  if (!blecb_can_accept(self)) {
    return BLE_HCI_DISALLOWED;
  }
  if ((self->info.features & BLE_HCI_FEATURE_ENCRYPTION) == 0U) {
    return BLE_HCI_UNSUPPORTED;
  }

  blecb_begin(self, BLE_HCI_KEY_REPLY);

  return blecb_end(self, self->vmt->key_reply(self, handle, key));
}

/**
 * @brief       Implementation of interface method @p blecKeyRefuse().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     handle        Connection.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_key_refuse_impl(void *ip, ble_hci_handle_t handle) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);

  if (!blecb_can_accept(self)) {
    return BLE_HCI_DISALLOWED;
  }
  if ((self->info.features & BLE_HCI_FEATURE_ENCRYPTION) == 0U) {
    return BLE_HCI_UNSUPPORTED;
  }

  blecb_begin(self, BLE_HCI_KEY_REFUSE);

  return blecb_end(self, self->vmt->key_refuse(self, handle));
}

/**
 * @brief       Implementation of interface method @p blecDisconnect().
 *
 * @param[in,out] ip            Pointer to the @p ble_controller_i class
 *                              interface.
 * @param[in]     handle        Connection.
 * @param[in]     reason        Reason code for the peer, one that HCI allows
 *                              here: @p BLE_HCI_REMOTE_TERMINATED for a normal
 *                              end, @p BLE_HCI_AUTHENTICATION_FAILURE and a
 *                              few more.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
static uint8_t __blecb_blec_disconnect_impl(void *ip, ble_hci_handle_t handle,
                                            uint8_t reason) {
  ble_controller_base_c *self = oopIfGetOwner(ble_controller_base_c, ip);

  chDbgCheck(self != NULL);

  if (!blecb_can_accept(self)) {
    return BLE_HCI_DISALLOWED;
  }

  blecb_begin(self, BLE_HCI_DISCONNECT);

  return blecb_end(self, self->vmt->disconnect(self, handle, reason));
}
/** @} */

/**
 * @name        Methods implementations of ble_controller_base_c
 * @{
 */
/**
 * @brief       Implementation of object creation.
 * @note        This function is meant to be used by derived classes.
 *
 * @param[out]    ip            Pointer to a @p ble_controller_base_c instance
 *                              to be initialized.
 * @param[in]     vmt           VMT pointer for the new object.
 * @return                      A new reference to the object.
 */
void *__blecb_objinit_impl(void *ip, const void *vmt) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  /* Initialization of the ancestors-defined parts.*/
  __bo_objinit_impl(self, vmt);

  /* Initialization of interface ble_controller_i.*/
  {
    static const struct ble_controller_vmt blecb_blec_vmt = {
      .instance_offset      = offsetof(ble_controller_base_c, blec),
      .get_info             = __blecb_blec_get_info_impl,
      .start                = __blecb_blec_start_impl,
      .stop                 = __blecb_blec_stop_impl,
      .process              = __blecb_blec_process_impl,
      .advertise            = __blecb_blec_advertise_impl,
      .advertise_stop       = __blecb_blec_advertise_stop_impl,
      .send                 = __blecb_blec_send_impl,
      .key_reply            = __blecb_blec_key_reply_impl,
      .key_refuse           = __blecb_blec_key_refuse_impl,
      .disconnect           = __blecb_blec_disconnect_impl
    };
    oopIfObjectInit(&self->blec, &blecb_blec_vmt);
  }

  /* Initialization code.*/
  self->state      = BLE_CONTROLLER_STOP;
  self->command    = BLE_HCI_START;
  self->busy       = false;
  self->processing = false;
  self->operating  = false;
  self->refused    = false;
  self->info       = (ble_hci_info_t) {0};
  self->events     = NULL;

  return self;
}

/**
 * @brief       Implementation of object finalization.
 * @note        This function is meant to be used by derived classes.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance
 *                              to be disposed.
 */
void __blecb_dispose_impl(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  /* Finalization code.*/
  chDbgAssert(self->state == BLE_CONTROLLER_STOP, "invalid state");

  self->state = BLE_CONTROLLER_UNINIT;

  /* Finalization of the ancestors-defined parts.*/
  __bo_dispose_impl(self);
}

/**
 * @brief       Implementation of method @p __blecb_key_reply().
 * @note        This function is meant to be used by derived classes.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     key           Long term key, 16 octets, least significant
 *                              first.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
uint8_t __blecb_key_reply_impl(void *ip, ble_hci_handle_t handle,
                               const uint8_t *key) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  (void)self;
  (void)handle;
  (void)key;

  return BLE_HCI_UNSUPPORTED;
}

/**
 * @brief       Implementation of method @p __blecb_key_refuse().
 * @note        This function is meant to be used by derived classes.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 */
uint8_t __blecb_key_refuse_impl(void *ip, ble_hci_handle_t handle) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  (void)self;
  (void)handle;

  return BLE_HCI_UNSUPPORTED;
}
/** @} */

/**
 * @name        Regular methods of ble_controller_base_c
 * @{
 */
/**
 * @brief       Reports that there is work for the process method.
 * @note        Called from threads and regular interrupt handlers, inside or
 *              outside of a lock zone, but not in the suspended and disabled
 *              states. A thread that calls it inside of a lock zone must
 *              reschedule before it leaves the zone. It does nothing if the
 *              controller is stopped or has failed.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 *
 * @notapi
 */
void __blecb_wakeup_x(void *ip) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;
  syssts_t sts;

  /* The lock keeps a stop or a failure on another core apart from this.*/
  sts = chSysGetStatusAndLockX();
  if ((self->state == BLE_CONTROLLER_STARTING) ||
      (self->state == BLE_CONTROLLER_READY)) {
    blecevWakeupX(self->events);
  }
  chSysRestoreStatusX(sts);
}

/**
 * @brief       Reports the end of the pending command.
 * @details     The next command can be accepted from inside this call, unless
 *              a start has ended with an error.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     status        @p BLE_HCI_SUCCESS or an error code.
 *
 * @notapi
 */
void __blecb_completed(void *ip, uint8_t status) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  chDbgAssert(self->processing && !self->operating && !self->refused,
              "not allowed now");
  chDbgAssert(self->busy || (self->state == BLE_CONTROLLER_FAILED),
              "no command");

  if (self->busy) {
    self->busy = false;
    if (self->command == BLE_HCI_START) {
      chSysLock();
      self->state = (status == BLE_HCI_SUCCESS) ? BLE_CONTROLLER_READY :
                                                  BLE_CONTROLLER_FAILED;
      chSysUnlock();
    }
    blecevCompleted(self->events, self->command, status);
  }
}

/**
 * @brief       Reports a new connection, advertising has stopped.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     connection    The connection.
 *
 * @notapi
 */
void __blecb_connected(void *ip, const ble_hci_connection_t *connection) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  if (blecb_can_report(self)) {
    blecevConnected(self->events, connection);
  }
}

/**
 * @brief       Reports the end of a connection.
 * @note        The transmit buffers of the connection must be free.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     reason        Reason code.
 *
 * @notapi
 */
void __blecb_disconnected(void *ip, ble_hci_handle_t handle, uint8_t reason) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  if (blecb_can_report(self)) {
    blecevDisconnected(self->events, handle, reason);
  }
}

/**
 * @brief       Offers received data to the host.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     first         @p true if an L2CAP packet begins here.
 * @param[in]     data          Received data.
 * @param[in]     size          Size of the data, from one to the receive size
 *                              in the properties.
 * @return                      The data state.
 * @retval true                 If the host has taken the data.
 * @retval false                If the process method must return now, and
 *                              offer the data again the next time.
 *
 * @notapi
 */
bool __blecb_received(void *ip, ble_hci_handle_t handle, bool first,
                      const uint8_t *data, size_t size) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  /* This is the only event that can follow a refusal.*/
  self->refused = false;
  if (!blecb_can_report(self)) {
    return false;
  }
  chDbgAssert((size > 0U) && (size <= self->info.receive_size),
              "invalid size");
  self->refused = !blecevReceived(self->events, handle, first, data, size);

  return !self->refused;
}

/**
 * @brief       Reports free transmit buffers.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     count         Number of buffers.
 *
 * @notapi
 */
void __blecb_sent(void *ip, ble_hci_handle_t handle, unsigned count) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  if (blecb_can_report(self)) {
    blecevSent(self->events, handle, count);
  }
}

/**
 * @brief       Reports that the peer wants encryption.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     random        Random number sent by the peer, 8 octets.
 * @param[in]     diversifier   Diversifier sent by the peer.
 *
 * @notapi
 */
void __blecb_key_wanted(void *ip, ble_hci_handle_t handle,
                        const uint8_t *random, uint16_t diversifier) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  if (blecb_can_report(self)) {
    blecevKeyWanted(self->events, handle, random, diversifier);
  }
}

/**
 * @brief       Reports a change of the encryption of a connection.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     handle        Connection.
 * @param[in]     status        @p BLE_HCI_SUCCESS or an error code.
 * @param[in]     enabled       @p true if the connection is now encrypted.
 *
 * @notapi
 */
void __blecb_encryption(void *ip, ble_hci_handle_t handle, uint8_t status,
                        bool enabled) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  if (blecb_can_report(self)) {
    blecevEncryption(self->events, handle, status, enabled);
  }
}

/**
 * @brief       Reports a failure, this is the last event.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_base_c instance.
 * @param[in]     reason        Reason code.
 *
 * @notapi
 */
void __blecb_failed(void *ip, uint8_t reason) {
  ble_controller_base_c *self = (ble_controller_base_c *)ip;

  chDbgAssert(self->processing && !self->operating && !self->refused,
              "not allowed now");

  if (self->state != BLE_CONTROLLER_FAILED) {
    chSysLock();
    self->state = BLE_CONTROLLER_FAILED;
    chSysUnlock();
    self->busy = false;
    blecevFailed(self->events, reason);
  }
}
/** @} */

/** @} */
