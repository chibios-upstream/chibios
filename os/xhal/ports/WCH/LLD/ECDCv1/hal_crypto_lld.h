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
 * @file    ECDCv1/hal_crypto_lld.h
 * @brief   WCH ECDC low level driver header.
 * @details AES-ECB and AES-CTR cipher streams with keys of 128, 192 and 256
 *          bits. The unit also has the SM4 algorithm, which has no selector
 *          in the driver interface.
 *          The unit is held by a stream from begin to abort, a second
 *          concurrent stream gets @p CRY_ERR_BUSY. The only key is the
 *          transient AES key.
 *          Input and output can be the same buffer, other overlaps are not
 *          supported. The bus master of the unit is used when the output is
 *          aligned to 16 bytes, the alignment of the input does not matter.
 *          With another alignment the blocks are moved by the CPU, which is
 *          slower.
 *
 * @addtogroup HAL_CRYPTO
 * @{
 */

#ifndef HAL_CRYPTO_LLD_H
#define HAL_CRYPTO_LLD_H

#if (HAL_USE_CRY == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver constants.                                                         */
/*===========================================================================*/

/*===========================================================================*/
/* Driver pre-compile time settings.                                         */
/*===========================================================================*/

/**
 * @name    Configuration options
 * @{
 */
/**
 * @brief   CRYD1 driver enable switch.
 * @details If set to @p TRUE the support for ECDC1 is included.
 * @note    The default is @p FALSE.
 */
#if !defined(CH32_CRY_USE_ECDC1) || defined(__DOXYGEN__)
#define CH32_CRY_USE_ECDC1                  FALSE
#endif

/**
 * @brief   Minimum size, in bytes, of a fragment moved by the bus master of
 *          the unit.
 * @note    If set to zero then the bus master is never used.
 */
#if !defined(CH32_CRY_ECDC_DMA_THRESHOLD) || defined(__DOXYGEN__)
#define CH32_CRY_ECDC_DMA_THRESHOLD         64
#endif

/**
 * @brief   Minimum size, in bytes, of a transfer whose end is waited by
 *          suspending the thread, the others are polled.
 * @note    With the unit at 400MHz, 1024 bytes take about 10 microseconds.
 */
#if !defined(CH32_CRY_ECDC_IRQ_THRESHOLD) || defined(__DOXYGEN__)
#define CH32_CRY_ECDC_IRQ_THRESHOLD         1024
#endif
/** @} */

/*===========================================================================*/
/* Derived constants and error checks.                                       */
/*===========================================================================*/

#if !defined(CH32_HAS_ECDC1)
#error "CH32_HAS_ECDC1 not defined in registry"
#endif

#if CH32_CRY_USE_ECDC1 && !CH32_HAS_ECDC1
#error "ECDC1 not present in the selected device"
#endif

#if !CH32_CRY_USE_ECDC1
#error "CRY driver activated but no ECDC peripheral assigned"
#endif

/* The clock of the unit comes from the PLL and it must not be slower than
   HCLK.*/
#if CH32_ACTIVATE_PLL == FALSE
#error "ECDC1 requires the PLL"
#endif

#if CH32_CRY_ECDC_DMA_THRESHOLD < 0
#error "invalid CH32_CRY_ECDC_DMA_THRESHOLD value"
#endif

#if CH32_CRY_ECDC_IRQ_THRESHOLD < 0
#error "invalid CH32_CRY_ECDC_IRQ_THRESHOLD value"
#endif

#if !defined(CH32_IRQ_ECDC_PRIORITY)
#error "CH32_IRQ_ECDC_PRIORITY not defined in xmcuconf.h"
#endif

#if !CH_IRQ_IS_VALID_KERNEL_PRIORITY(CH32_IRQ_ECDC_PRIORITY)
#error "Invalid IRQ priority assigned to CH32_IRQ_ECDC_PRIORITY"
#endif

/*===========================================================================*/
/* Driver data structures and types.                                         */
/*===========================================================================*/

/**
 * @brief   Caller-owned stream context.
 */
struct cry_operation {
  /**
   * @brief   Driver owning the stream, NULL while idle.
   */
  hal_crypto_driver_c       *driver;
  /**
   * @brief   Driver generation at begin.
   */
  uint32_t                  generation;
  /**
   * @brief   Class of the stream.
   */
  cry_class_t               cl;
  /**
   * @brief   The stream holds the unit and the transient key.
   */
  bool                      held;
  /**
   * @brief   Counter mode, else electronic codebook.
   */
  bool                      ctr;
  /**
   * @brief   Value of the CTRL register, without the mode of the transfer.
   */
  uint32_t                  ctrl;
  /**
   * @brief   Next counter value, most significant word first.
   */
  uint32_t                  counter[4];
  /**
   * @brief   Valid bytes in @p partial.
   */
  size_t                    partial_size;
  /**
   * @brief   Input bytes of an incomplete block in codebook mode, the last
   *          bytes of a keystream block in counter mode.
   */
  uint8_t                   partial[16];
};

/*===========================================================================*/
/* Driver macros.                                                            */
/*===========================================================================*/

/**
 * @brief   LLD configuration fields.
 */
#define cry_lld_config_fields                                               \
  /* No configuration needed.*/                                             \
  uint32_t                  dummy

/**
 * @brief   LLD driver fields.
 */
#define cry_lld_driver_fields                                               \
  /* Pointer to the ECDCx registers block.*/                                \
  ECDC_TypeDef              *ecdc;                                          \
  /* Unit free, not held by a stream.*/                                     \
  bool                      unit_free;                                      \
  /* Transient key loaded.*/                                                \
  bool                      tkey_loaded;                                    \
  /* KLEN field for the transient key.*/                                    \
  uint32_t                  tkey_klen;                                      \
  /* Transient key in the order of the registers, right-aligned.*/          \
  uint32_t                  tkey[8];                                        \
  /* Thread waiting for the end of a transfer.*/                            \
  thread_reference_t        thread;                                         \
  /* Incremented by cry_lld_stop(), invalidating all open contexts.*/       \
  uint32_t                  generation

/**
 * @brief   Returns the driver owning an operation context.
 *
 * @param[in] op        initialized operation context
 * @return              The owning driver, or NULL if idle or invalidated.
 *
 * @notapi
 */
#define cry_lld_operation_driver(op)                                        \
  ((((op)->driver != NULL) &&                                               \
    ((op)->generation == (op)->driver->generation)) ? (op)->driver : NULL)

/**
 * @brief   Initializes an operation context as idle.
 *
 * @param[out] op       operation context
 *
 * @notapi
 */
#define cry_lld_operation_clear(op)                                         \
  ((void)memset((op), 0, sizeof (cry_operation_t)))

/*===========================================================================*/
/* External declarations.                                                    */
/*===========================================================================*/

#if CH32_CRY_USE_ECDC1 && !defined(__DOXYGEN__)
extern hal_crypto_driver_c CRYD1;
#endif

#ifdef __cplusplus
extern "C" {
#endif
  void cry_lld_init(void);
  void cry_lld_object_init(hal_crypto_driver_c *cryp);
  msg_t cry_lld_start(hal_crypto_driver_c *cryp);
  void cry_lld_stop(hal_crypto_driver_c *cryp);
  const hal_crypto_config_t *cry_lld_setcfg(hal_crypto_driver_c *cryp,
                                            const hal_crypto_config_t *config);
  const hal_crypto_config_t *cry_lld_selcfg(hal_crypto_driver_c *cryp,
                                            unsigned cfgnum);
  msg_t cry_lld_get_capabilities(hal_crypto_driver_c *cryp,
                                 cry_algorithm_t algorithm,
                                 cry_capabilities_t *caps);
  msg_t cry_lld_key_load(hal_crypto_driver_c *cryp, crykey_t key,
                         const cry_key_params_t *params,
                         cry_key_format_t format, size_t size,
                         const uint8_t *data);
  msg_t cry_lld_hash_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           cry_algorithm_t algorithm);
  msg_t cry_lld_cipher_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                             crykey_t key, cry_algorithm_t algorithm,
                             cry_direction_t direction,
                             const cry_cipher_params_t *params);
  msg_t cry_lld_mac_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                          crykey_t key, cry_algorithm_t algorithm,
                          bool verify, size_t tag_size);
  msg_t cry_lld_aead_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           crykey_t key, cry_algorithm_t algorithm,
                           cry_direction_t direction,
                           const cry_aead_params_t *params);
  msg_t cry_lld_hash_update(cry_operation_t *op, size_t size,
                            const uint8_t *in);
  msg_t cry_lld_mac_update(cry_operation_t *op, size_t size,
                           const uint8_t *in);
  msg_t cry_lld_cipher_update(cry_operation_t *op, size_t size,
                              const uint8_t *in, size_t out_size,
                              uint8_t *out, size_t *out_length);
  msg_t cry_lld_aead_update(cry_operation_t *op, size_t size,
                            const uint8_t *in, size_t out_size,
                            uint8_t *out, size_t *out_length);
  msg_t cry_lld_aead_update_aad(cry_operation_t *op, size_t size,
                                const uint8_t *in);
  msg_t cry_lld_hash_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length);
  msg_t cry_lld_cipher_final(cry_operation_t *op, size_t out_size,
                             uint8_t *out, size_t *out_length);
  msg_t cry_lld_mac_final(cry_operation_t *op, size_t out_size,
                          uint8_t *out, size_t *out_length);
  msg_t cry_lld_mac_verify(cry_operation_t *op, size_t tag_size,
                           const uint8_t *tag);
  msg_t cry_lld_aead_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length,
                           size_t tag_size, uint8_t *tag);
  msg_t cry_lld_aead_verify(cry_operation_t *op, size_t out_size,
                            uint8_t *out, size_t *out_length,
                            size_t tag_size, const uint8_t *tag);
  void cry_lld_abort(cry_operation_t *op);
  msg_t cry_lld_execute(hal_crypto_driver_c *cryp, crykey_t key,
                        cry_algorithm_t algorithm, const cry_job_t *job);
#ifdef __cplusplus
}
#endif

#endif /* HAL_USE_CRY == TRUE */

#endif /* HAL_CRYPTO_LLD_H */

/** @} */
