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
 * @file        ble_controller_interface.h
 * @brief       Generated BLE Controller Interface header.
 * @note        This is a generated file, do not edit directly.
 *
 * @addtogroup  BLE_CONTROLLER_INTERFACE
 * @brief       Boundary between a BLE host and a BLE controller.
 * @details     The operations and events have the meaning they have in the
 *              Host Controller Interface of the Bluetooth Core Specification,
 *              but they are function calls and not packets. A link layer in
 *              the same image implements them directly. For an external
 *              controller an adapter packs and parses the HCI packets.
 *              <h2>Calling context</h2> One thread owns the host. It makes all
 *              the calls, @p blecStart() to @p blecStop() included, and all
 *              the events are delivered to it from inside @p blecProcess(). No
 *              operation waits. Only @p blecevWakeupX() is called from other
 *              contexts, it tells the owner that @p blecProcess() has work.
 *              <h2>Late calls of blecProcess()</h2> The owner should call @p
 *              blecProcess() soon after @p blecevWakeupX(). A delay costs
 *              throughput, because the peer repeats what was not acknowledged.
 *              Time that the host spends inside of an event is a delay too.
 *              What a connection survives depends on the encryption:<br><br> A
 *              connection that is not encrypted must not end because of a
 *              delay of up to 5 seconds, the time that a host has for the
 *              calculations of a pairing. The controller answers the peer
 *              without @p blecProcess() and meets the deadlines on air, like
 *              the instant of a new channel map.<br><br> An encrypted
 *              connection must not end because of a delay of up to 4
 *              connection intervals, a longer one can end it. The controller
 *              can need @p blecProcess() to decrypt what the peer has sent, a
 *              new channel map included. A connection counts as encrypted from
 *              @p blecKeyReply() on. The host is not told when the central
 *              changes the interval, the shortest one is 7.5 ms. A host with
 *              such a connection must not do long calculations in the owner
 *              thread.<br><br> Neither limit holds while the receive buffers
 *              of the controller are full. A controller that can have
 *              connections needs room for three packets of the peer at least.
 *              That is what can arrive during the calculations: a packet of
 *              the pairing, an ATT request and an L2CAP signal.
 *              <h2>Commands</h2> Every operation except @p blecGetInfo(), @p
 *              blecStop(), @p blecProcess() and @p blecSend() is a command. An
 *              accepted command ends with one @p blecevCompleted() event,
 *              unless @p blecStop() is called or the controller fails first. A
 *              refused one has no event.<br><br> A controller handles one
 *              command at a time. It refuses another one, except @p
 *              blecStart(), with @p BLE_HCI_DISALLOWED until the command has
 *              ended, which is just before its event is delivered. A
 *              controller is ready from the successful end of @p blecStart()
 *              until @p blecStop() or a failure. While it is not ready it
 *              refuses @p blecSend() and all the commands except @p
 *              blecStart() with the same code. These two reasons come first,
 *              if there are several others the returned code can be any of
 *              them.<br><br> A command for a connection that closes meanwhile
 *              still ends with its event, before or after @p
 *              blecevDisconnected() and with any status. Inside an event other
 *              than @p blecevWakeupX() the host can call @p blecSend(), @p
 *              blecGetInfo() and any command except @p blecStart(), but not
 *              the other operations.<br><br> After @p blecevFailed(), or if @p
 *              blecStart() was accepted and then ended with an error, no other
 *              event is delivered. The host calls @p blecStop() when @p
 *              blecProcess() has returned, only then it can start
 *              again.<br><br> There is no clock here. A host that wants to
 *              survive a controller that does not answer measures the time
 *              itself and calls @p blecStop(). <h2>Order of the events</h2>
 *              The events are delivered in the order in which things happened
 *              on air. This matters for security: after a @p
 *              blecevEncryption() event that enables a key, all the data
 *              delivered was received under that key, what came before was
 *              not. The order in which an external controller delivers data
 *              and events does not always tell this, for example if they are
 *              on separate channels like those of USB, or if the flow control
 *              holds back the data only. An adapter that cannot guarantee it
 *              must not offer @p BLE_HCI_FEATURE_ENCRYPTION. <h2>Optional
 *              operations and changes</h2> All the methods must be
 *              implemented, there is no check for @p NULL. An operation that a
 *              controller does not support returns @p BLE_HCI_UNSUPPORTED, @p
 *              blecGetInfo() tells it in advance. New methods are added after
 *              the existing ones. Existing controllers then need a method that
 *              returns @p BLE_HCI_UNSUPPORTED and existing hosts one that does
 *              nothing. <h2>Byte order</h2> Addresses, random numbers and keys
 *              are least significant octet first, as in HCI packets.
 * @{
 */

#ifndef BLE_CONTROLLER_INTERFACE_H
#define BLE_CONTROLLER_INTERFACE_H

#include "oop_base_interface.h"

/*===========================================================================*/
/* Module constants.                                                         */
/*===========================================================================*/

/**
 * @name    HCI status and reason codes, others are possible
 * @{
 */
/**
 * @brief       Accepted, or completed.
 */
#define BLE_HCI_SUCCESS                     0x00U

/**
 * @brief       No such connection.
 */
#define BLE_HCI_UNKNOWN_CONNECTION          0x02U

/**
 * @brief       The controller failed.
 */
#define BLE_HCI_HARDWARE_FAILURE            0x03U

/**
 * @brief       Authentication failed.
 */
#define BLE_HCI_AUTHENTICATION_FAILURE      0x05U

/**
 * @brief       No key for this peer.
 */
#define BLE_HCI_KEY_MISSING                 0x06U

/**
 * @brief       Supervision timeout.
 */
#define BLE_HCI_CONNECTION_TIMEOUT          0x08U

/**
 * @brief       Not possible now.
 */
#define BLE_HCI_DISALLOWED                  0x0CU

/**
 * @brief       Not supported.
 */
#define BLE_HCI_UNSUPPORTED                 0x11U

/**
 * @brief       Invalid parameters.
 */
#define BLE_HCI_INVALID_PARAMETERS          0x12U

/**
 * @brief       Ended by the peer.
 */
#define BLE_HCI_REMOTE_TERMINATED           0x13U

/**
 * @brief       Ended by @p blecDisconnect().
 */
#define BLE_HCI_LOCAL_TERMINATED            0x16U

/**
 * @brief       Integrity check failed.
 */
#define BLE_HCI_MIC_FAILURE                 0x3DU
/** @} */

/**
 * @name    Address types
 * @{
 */
/**
 * @brief       Public address.
 */
#define BLE_HCI_ADDRESS_PUBLIC              0U

/**
 * @brief       Random address.
 */
#define BLE_HCI_ADDRESS_RANDOM              1U
/** @} */

/**
 * @name    Types of legacy advertising, with the HCI values
 * @{
 */
/**
 * @brief       Connectable and scannable.
 */
#define BLE_HCI_ADVERTISING_CONNECTABLE     0x00U

/**
 * @brief       Scannable, but not connectable.
 */
#define BLE_HCI_ADVERTISING_SCANNABLE       0x02U

/**
 * @brief       Neither connectable nor scannable.
 */
#define BLE_HCI_ADVERTISING_NONCONNECTABLE  0x03U
/** @} */

/**
 * @name    Controller features
 * @{
 */
/**
 * @brief       Link encryption.
 */
#define BLE_HCI_FEATURE_ENCRYPTION          0x00000001U

/**
 * @brief       The controller has a public address.
 */
#define BLE_HCI_FEATURE_PUBLIC_ADDRESS      0x00000002U
/** @} */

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
 * @brief       Type of a connection handle, unique among open connections.
 * @note        A new connection can have the handle of one that has closed.
 */
typedef uint16_t ble_hci_handle_t;

/**
 * @brief       Type of a command, as reported by @p blecevCompleted().
 */
typedef enum {
  /**
   * @brief       @p blecStart().
   */
  BLE_HCI_START,
  /**
   * @brief       @p blecAdvertise().
   */
  BLE_HCI_ADVERTISE,
  /**
   * @brief       @p blecAdvertiseStop().
   */
  BLE_HCI_ADVERTISE_STOP,
  /**
   * @brief       @p blecKeyReply().
   */
  BLE_HCI_KEY_REPLY,
  /**
   * @brief       @p blecKeyRefuse().
   */
  BLE_HCI_KEY_REFUSE,
  /**
   * @brief       @p blecDisconnect().
   */
  BLE_HCI_DISCONNECT
} ble_hci_command_t;

/**
 * @brief       Type of a device address.
 */
typedef struct {
  /**
   * @brief       @p BLE_HCI_ADDRESS_PUBLIC or @p BLE_HCI_ADDRESS_RANDOM.
   */
  uint8_t                   type;
  /**
   * @brief       Address, least significant octet first.
   */
  uint8_t                   octets[6];
} ble_hci_address_t;

/**
 * @brief       Type of the properties of a controller.
 */
typedef struct {
  /**
   * @brief       Mask of @p BLE_HCI_FEATURE_xxx values.
   */
  uint32_t                  features;
  /**
   * @brief       Public address, with @p BLE_HCI_FEATURE_PUBLIC_ADDRESS.
   */
  ble_hci_address_t         address;
  /**
   * @brief       Longest data that @p blecSend() accepts.
   * @note        27 or more octets if the controller can have connections. It
   *              is not the size of a packet on air, a controller splits
   *              longer data itself.
   */
  uint16_t                  acl_size;
  /**
   * @brief       Number of transmit buffers, shared by all connections.
   */
  uint8_t                   acl_count;
  /**
   * @brief       Longest data that @p blecevReceived() delivers.
   * @note        It is not the size of a packet on air, a controller can join
   *              them. An adapter must agree on the limit with its controller
   *              or split longer data.
   */
  uint16_t                  receive_size;
  /**
   * @brief       Number of connections that can be open at the same time.
   * @note        Zero if the controller can only advertise, @p acl_size, @p
   *              acl_count and @p receive_size are zero then too. HCI has no
   *              command for this number, an adapter reports the one that it
   *              is configured for.
   */
  uint8_t                   links;
} ble_hci_info_t;

/**
 * @brief       Type of the parameters and data of legacy advertising.
 * @note        The data is in the format of the advertising packet payloads,
 *              without the device address.
 */
typedef struct {
  /**
   * @brief       One of the @p BLE_HCI_ADVERTISING_xxx values.
   */
  uint8_t                   type;
  /**
   * @brief       Own address.
   * @note        The public type needs @p BLE_HCI_FEATURE_PUBLIC_ADDRESS, its
   *              octets are ignored.
   */
  ble_hci_address_t         own;
  /**
   * @brief       Minimum interval in units of 0.625 ms, 0x0020 or more.
   */
  uint16_t                  interval_min;
  /**
   * @brief       Maximum interval in units of 0.625 ms, 0x4000 or less and not
   *              below the minimum.
   */
  uint16_t                  interval_max;
  /**
   * @brief       Advertising data, up to 31 octets, not used if the size is
   *              zero.
   */
  const uint8_t             *data;
  /**
   * @brief       Size of the advertising data.
   */
  size_t                    data_size;
  /**
   * @brief       Scan response, up to 31 octets, not used if the size is zero.
   * @note        It is also not used if the type is not scannable.
   */
  const uint8_t             *response;
  /**
   * @brief       Size of the scan response data.
   */
  size_t                    response_size;
} ble_hci_advertising_t;

/**
 * @brief       Type of a new connection.
 * @note        The parameters are the initial ones. The central can change
 *              them later, there is no event for it.
 */
typedef struct {
  /**
   * @brief       Handle, valid until the @p blecevDisconnected() event.
   */
  ble_hci_handle_t          handle;
  /**
   * @brief       Address used by the peer.
   */
  ble_hci_address_t         peer;
  /**
   * @brief       Connection interval in units of 1.25 ms.
   */
  uint16_t                  interval;
  /**
   * @brief       Number of events that the peripheral can skip.
   */
  uint16_t                  latency;
  /**
   * @brief       Supervision timeout in units of 10 ms.
   */
  uint16_t                  timeout;
} ble_hci_connection_t;

/**
 * @interface   ble_controller_events_i
 * @extends     base_interface_i
 *
 * @brief       Events of a BLE controller, implemented by the host.
 * @details     The controller calls all the methods except @p blecevWakeupX()
 *              from inside @p blecProcess().
 * @note        What a pointer parameter points to is valid until the method
 *              returns.
 *
 * @name        Interface @p ble_controller_events_i structures
 * @{
 */

/**
 * @brief       Type of a BLE controller events interface.
 */
typedef struct ble_controller_events ble_controller_events_i;

/**
 * @brief       Interface @p ble_controller_events_i virtual methods table.
 */
struct ble_controller_events_vmt {
  /* Memory offset between this interface structure and begin of
     the implementing class structure.*/
  size_t instance_offset;
  /* From base_interface_i.*/
  /* From ble_controller_events_i.*/
  void (*wakeup)(void *ip);
  void (*completed)(void *ip, ble_hci_command_t command, uint8_t status);
  void (*connected)(void *ip, const ble_hci_connection_t *connection);
  void (*disconnected)(void *ip, ble_hci_handle_t handle, uint8_t reason);
  bool (*received)(void *ip, ble_hci_handle_t handle, bool first, const uint8_t *data, size_t size);
  void (*sent)(void *ip, ble_hci_handle_t handle, unsigned count);
  void (*key_wanted)(void *ip, ble_hci_handle_t handle, const uint8_t *random, uint16_t diversifier);
  void (*encryption)(void *ip, ble_hci_handle_t handle, uint8_t status, bool enabled);
  void (*failed)(void *ip, uint8_t reason);
};

/**
 * @brief       Structure representing a BLE controller events interface.
 */
struct ble_controller_events {
  /**
   * @brief       Virtual Methods Table.
   */
  const struct ble_controller_events_vmt *vmt;
};
/** @} */

/**
 * @interface   ble_controller_i
 * @extends     base_interface_i
 *
 * @brief       Operations of a BLE controller.
 * @details     A returned code other than @p BLE_HCI_SUCCESS means that the
 *              operation was not accepted and has no effect.
 * @note        Buffers passed to an operation can be reused as soon as it
 *              returns.
 *
 * @name        Interface @p ble_controller_i structures
 * @{
 */

/**
 * @brief       Type of a BLE controller interface.
 */
typedef struct ble_controller ble_controller_i;

/**
 * @brief       Interface @p ble_controller_i virtual methods table.
 */
struct ble_controller_vmt {
  /* Memory offset between this interface structure and begin of
     the implementing class structure.*/
  size_t instance_offset;
  /* From base_interface_i.*/
  /* From ble_controller_i.*/
  const ble_hci_info_t * (*get_info)(void *ip);
  uint8_t (*start)(void *ip, ble_controller_events_i *events);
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
 * @brief       Structure representing a BLE controller interface.
 */
struct ble_controller {
  /**
   * @brief       Virtual Methods Table.
   */
  const struct ble_controller_vmt *vmt;
};
/** @} */

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#ifdef __cplusplus
extern "C" {
#endif
  /* Regular functions.*/
#ifdef __cplusplus
}
#endif

/*===========================================================================*/
/* Module inline functions.                                                  */
/*===========================================================================*/

/**
 * @name        Virtual methods of ble_controller_events_i
 * @{
 */
/**
 * @brief       There is work for @p blecProcess().
 * @details     Called at least once for anything that becomes ready after @p
 *              blecStart() or the last call of @p blecProcess() began, except
 *              for data that the host refused. The host must remember it if
 *              the owner thread is not waiting.
 * @note        Called from threads and regular interrupt handlers, inside or
 *              outside of a lock zone and also from inside an operation, but
 *              not from fast interrupt handlers. It must only signal the owner
 *              thread and must not call the controller.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 *
 * @xclass
 */
CC_FORCE_INLINE
static inline void blecevWakeupX(void *ip) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->wakeup(ip);
}

/**
 * @brief       A command ended.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     command       The command.
 * @param[in]     status        @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevCompleted(void *ip, ble_hci_command_t command,
                                   uint8_t status) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->completed(ip, command, status);
}

/**
 * @brief       A connection is open, advertising has stopped.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     connection    The connection.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevConnected(void *ip,
                                   const ble_hci_connection_t *connection) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->connected(ip, connection);
}

/**
 * @brief       A connection is closed.
 * @note        The transmit buffers it used are free, without @p blecevSent()
 *              events. It comes after the last data of the connection.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     handle        Connection, no longer valid.
 * @param[in]     reason        Reason code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevDisconnected(void *ip, ble_hci_handle_t handle,
                                      uint8_t reason) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->disconnected(ip, handle, reason);
}

/**
 * @brief       Data received.
 * @details     If the host has no room it returns @p false. The controller
 *              then keeps the data, delivers no other event and offers the
 *              data again in the next call of @p blecProcess(), before
 *              anything else. There is no wakeup for it, the host makes this
 *              call when it has room. The peer is held back when the buffers
 *              of the controller are full. An adapter has two ways to pass
 *              this on to an external controller. If it stops reading its
 *              transport the order is kept, but the events wait too, a
 *              disconnection for example. With the flow control of HCI for
 *              received data the events do not wait and can overtake the data,
 *              such an adapter must not offer @p BLE_HCI_FEATURE_ENCRYPTION.
 * @note        The host must not wait for another event before it takes the
 *              data, that event would not come.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     handle        Connection.
 * @param[in]     first         @p true if an L2CAP packet begins here, @p
 *                              false if the data continues the previous one.
 * @param[in]     data          Received data.
 * @param[in]     size          Size of the data, from one to @p receive_size.
 * @return                      The data state.
 * @retval true                 If the host has taken the data.
 * @retval false                If the data must be offered again.
 *
 * @api
 */
CC_FORCE_INLINE
static inline bool blecevReceived(void *ip, ble_hci_handle_t handle,
                                  bool first, const uint8_t *data, size_t size) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  return self->vmt->received(ip, handle, first, data, size);
}

/**
 * @brief       Transmit buffers are free again.
 * @note        The controller is done with the data. This does not tell that
 *              the peer has received it.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     handle        Connection.
 * @param[in]     count         Number of buffers.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevSent(void *ip, ble_hci_handle_t handle,
                              unsigned count) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->sent(ip, handle, count);
}

/**
 * @brief       The peer wants encryption, the controller needs the key.
 * @details     The host answers with @p blecKeyReply() or @p blecKeyRefuse(),
 *              now or later. The controller sends no data on this connection
 *              until then.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     handle        Connection.
 * @param[in]     random        Random number sent by the peer, 8 octets.
 * @param[in]     diversifier   Diversifier sent by the peer.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevKeyWanted(void *ip, ble_hci_handle_t handle,
                                   const uint8_t *random, uint16_t diversifier) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->key_wanted(ip, handle, random, diversifier);
}

/**
 * @brief       The encryption of a connection changed.
 * @note        Also for a new key on a connection that is already encrypted.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     handle        Connection.
 * @param[in]     status        @p BLE_HCI_SUCCESS or an error code.
 * @param[in]     enabled       @p true if the connection is now encrypted.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevEncryption(void *ip, ble_hci_handle_t handle,
                                    uint8_t status, bool enabled) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->encryption(ip, handle, status, enabled);
}

/**
 * @brief       The controller has failed or has reset itself.
 * @details     Connections, advertising and a pending command are gone without
 *              other events. This is the last event, see the commands above
 *              for what the host does next.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_events_i
 *                              instance.
 * @param[in]     reason        Reason code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecevFailed(void *ip, uint8_t reason) {
  ble_controller_events_i *self = (ble_controller_events_i *)ip;

  self->vmt->failed(ip, reason);
}
/** @} */

/**
 * @name        Virtual methods of ble_controller_i
 * @{
 */
/**
 * @brief       Gets the properties of the controller.
 * @note        The contents are valid from the @p blecevCompleted() event of a
 *              successful @p blecStart(), inside of it too, to @p blecStop().
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @return                      The properties, the pointer does not change.
 *
 * @api
 */
CC_FORCE_INLINE
static inline const ble_hci_info_t *blecGetInfo(void *ip) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->get_info(ip);
}

/**
 * @brief       Resets the controller and prepares it.
 * @details     The controller must not be started already, a second start is
 *              an error of the host and is not refused. If the command is
 *              accepted the controller counts as started, although it is not
 *              ready before the command has ended.
 * @note        An adapter must discard everything that belongs to the time
 *              before this call, like the answer to a command that @p
 *              blecStop() cut off. If it cannot tell old and new apart the
 *              command must end with an error.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     events        Host events, must exist until @p blecStop()
 *                              returns.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecStart(void *ip, ble_controller_events_i *events) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->start(ip, events);
}

/**
 * @brief       Stops the controller, in any state.
 * @details     Connections, advertising and a pending command end without
 *              events. No event method is called after it returns, @p
 *              blecevWakeupX() included. @p blecStart() can be called again.
 * @note        A radio in the same image is off when it returns. An external
 *              controller is only told to stop, its radio can be on a little
 *              longer.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecStop(void *ip) {
  ble_controller_i *self = (ble_controller_i *)ip;

  self->vmt->stop(ip);
}

/**
 * @brief       Delivers the pending events and does the deferred work.
 * @details     It does not wait. A controller in the same image can use it for
 *              what is too slow for an interrupt, like encryption. The text of
 *              the module tells how late the call can be.
 * @note        The controller must be started, the @p blecStart() command can
 *              still be pending.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 *
 * @api
 */
CC_FORCE_INLINE
static inline void blecProcess(void *ip) {
  ble_controller_i *self = (ble_controller_i *)ip;

  self->vmt->process(ip);
}

/**
 * @brief       Advertises until a connection or @p blecAdvertiseStop().
 * @details     If the type is connectable any peer can open the connection,
 *              there is no filter. A host closes one that it does not want
 *              with @p blecDisconnect().
 * @note        The controller must not be advertising already.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     advertising   Parameters and data.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 * @retval BLE_HCI_INVALID_PARAMETERS If a value is not allowed, see @p
 *                              ble_hci_advertising_t.
 * @retval BLE_HCI_UNSUPPORTED  If the type is connectable and @p links is zero
 *                              in the properties.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecAdvertise(void *ip,
                                    const ble_hci_advertising_t *advertising) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->advertise(ip, advertising);
}

/**
 * @brief       Stops advertising.
 * @note        A connection can open at the same moment. Its @p
 *              blecevConnected() event can come before or after the command
 *              has completed. The command completes with success also when the
 *              controller was not advertising.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecAdvertiseStop(void *ip) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->advertise_stop(ip);
}

/**
 * @brief       Sends data on a connection, using one transmit buffer.
 * @details     The host counts the free buffers: @p acl_count after the start,
 *              one less for each accepted call, more with the @p blecevSent()
 *              and @p blecevDisconnected() events.
 * @note        Data that must be protected can only be sent after a @p
 *              blecevEncryption() event with success and encryption enabled.
 *              Data accepted before it can go out in clear, either before @p
 *              blecevKeyWanted() or, if the encryption does not start, after
 *              @p blecKeyRefuse().
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     handle        Connection.
 * @param[in]     first         @p true if an L2CAP packet begins here, @p
 *                              false if the data continues the previous one.
 * @param[in]     data          Data to send, it is copied.
 * @param[in]     size          Size of the data, from one to @p acl_size.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 * @retval BLE_HCI_DISALLOWED   If there is no free buffer or the controller is
 *                              not ready.
 * @retval BLE_HCI_INVALID_PARAMETERS If the size is not allowed.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecSend(void *ip, ble_hci_handle_t handle, bool first,
                               const uint8_t *data, size_t size) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->send(ip, handle, first, data, size);
}

/**
 * @brief       Answers @p blecevKeyWanted() with the key.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     handle        Connection.
 * @param[in]     key           Long term key, 16 octets, least significant
 *                              first.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecKeyReply(void *ip, ble_hci_handle_t handle,
                                   const uint8_t *key) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->key_reply(ip, handle, key);
}

/**
 * @brief       Answers @p blecevKeyWanted() without a key.
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     handle        Connection.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecKeyRefuse(void *ip, ble_hci_handle_t handle) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->key_refuse(ip, handle);
}

/**
 * @brief       Closes a connection.
 * @note        The command completes when the controller has taken the
 *              request. The connection exists until the @p
 *              blecevDisconnected() event, events for it can come before that.
 *              If the controller cannot close it after all, it fails with @p
 *              blecevFailed().
 *
 * @param[in,out] ip            Pointer to a @p ble_controller_i instance.
 * @param[in]     handle        Connection.
 * @param[in]     reason        Reason code for the peer, one that HCI allows
 *                              here: @p BLE_HCI_REMOTE_TERMINATED for a normal
 *                              end, @p BLE_HCI_AUTHENTICATION_FAILURE and a
 *                              few more.
 * @return                      @p BLE_HCI_SUCCESS or an error code.
 *
 * @api
 */
CC_FORCE_INLINE
static inline uint8_t blecDisconnect(void *ip, ble_hci_handle_t handle,
                                     uint8_t reason) {
  ble_controller_i *self = (ble_controller_i *)ip;

  return self->vmt->disconnect(ip, handle, reason);
}
/** @} */

#endif /* BLE_CONTROLLER_INTERFACE_H */

/** @} */
