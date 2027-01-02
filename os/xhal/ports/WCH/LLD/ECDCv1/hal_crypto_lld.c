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
 * @file    ECDCv1/hal_crypto_lld.c
 * @brief   WCH ECDC low level driver source.
 *
 * @addtogroup HAL_CRYPTO
 * @{
 */

#include <string.h>

#include "hal.h"

#if (HAL_USE_CRY == TRUE) || defined(__DOXYGEN__)

/*===========================================================================*/
/* Driver local definitions.                                                 */
/*===========================================================================*/

/**
 * @brief   AES block size, in bytes.
 */
#define ECDC_BLOCK_SIZE                     16U

/**
 * @brief   Maximum number of blocks of a transfer.
 * @note    The length field has 13 bits, the number of blocks is always even.
 */
#define ECDC_MAX_BLOCKS                     8190U

/**
 * @brief   Time limit of a polled operation, 10 milliseconds.
 * @note    The longest transfer takes less than one millisecond.
 */
#define ECDC_POLL_TIMEOUT                   (CH32_HCLK / 100U)

/**
 * @brief   Time limit of a transfer with interrupt.
 */
#define ECDC_IRQ_TIMEOUT                    TIME_MS2I(100)

/**
 * @brief   Clock of the unit, at most 400MHz.
 */
#if (CH32_PLLCLKOUT <= 400000000U) || defined(__DOXYGEN__)
#define ECDC_CLOCK_BITS                     (ECDC_CTRL_CLOCK_EN |           \
                                             ECDC_CTRL_CLOCK_SELECT)
#else
#define ECDC_CLOCK_BITS                     (ECDC_CTRL_CLOCK_EN |           \
                                             (2U << ECDC_CTRL_CLKDIV_Pos))
#endif

/**
 * @brief   Delay after the end flag of the key expansion, in HCLK cycles.
 * @note    The flag is early, by up to 260 cycles of the clock of the unit as
 *          measured with keys of 256 bits. This is 512 cycles of that clock.
 */
#if (CH32_PLLCLKOUT <= 400000000U) || defined(__DOXYGEN__)
#define ECDC_KEYEX_DELAY                                                    \
  ((rtcnt_t)((512U / (CH32_PLLCLKOUT / CH32_HCLK)) + 1U))
#else
#define ECDC_KEYEX_DELAY                                                    \
  ((rtcnt_t)((1024U / (CH32_PLLCLKOUT / CH32_HCLK)) + 1U))
#endif

/*===========================================================================*/
/* Driver exported variables.                                                */
/*===========================================================================*/

/**
 * @brief   ECDC1 driver identifier.
 */
#if CH32_CRY_USE_ECDC1 || defined(__DOXYGEN__)
hal_crypto_driver_c CRYD1;
#endif

/*===========================================================================*/
/* Driver local variables and types.                                         */
/*===========================================================================*/

/**
 * @brief   Driver default configuration.
 */
static const hal_crypto_config_t cry_default_config = {0};

/*===========================================================================*/
/* Driver local functions.                                                   */
/*===========================================================================*/

/**
 * @brief   Reads a big-endian word, at any address.
 *
 * @param[in] p         pointer to the word
 * @return              The word.
 */
static inline uint32_t ecdc_get_word(const uint8_t *p) {

  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

/**
 * @brief   Writes a big-endian word, at any address.
 *
 * @param[out] p        pointer to the word
 * @param[in] w         the word
 */
static inline void ecdc_put_word(uint8_t *p, uint32_t w) {

  p[0] = (uint8_t)(w >> 24);
  p[1] = (uint8_t)(w >> 16);
  p[2] = (uint8_t)(w >> 8);
  p[3] = (uint8_t)w;
}

/**
 * @brief   Orders the accesses to the buffers and to the registers.
 */
static inline void ecdc_barrier(void) {

  __asm__ volatile ("fence" : : : "memory");
}

/**
 * @brief   Initializes an operation context without resources.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context
 * @param[in] cl        operation class
 */
static void cry_op_init(hal_crypto_driver_c *cryp, cry_operation_t *op,
                        cry_class_t cl) {

  memset(op, 0, sizeof (*op));
  op->driver     = cryp;
  op->generation = cryp->generation;
  op->cl         = cl;
}

/**
 * @brief   Waits for an event of the unit and clears its flag.
 *
 * @param[in] ecdc      pointer to the registers block
 * @param[in] flag      flag in the INT_FG register
 * @return              The operation status.
 * @retval false        if the event happened.
 * @retval true         on timeout.
 */
static bool ecdc_wait(ECDC_TypeDef *ecdc, uint32_t flag) {
  bool expired;

  expired = halRegWaitAllSet32X(&ecdc->INT_FG, flag, ECDC_POLL_TIMEOUT, NULL);
  ecdc->INT_FG = flag;

  return expired;
}

/**
 * @brief   Adds to the counter of a stream.
 * @note    It is a 128 bits number, as in the unit.
 *
 * @param[in,out] op    operation context
 * @param[in] n         number of blocks
 */
static void ecdc_advance_counter(cry_operation_t *op, uint32_t n) {
  unsigned i = 4U;

  while ((n != 0U) && (i > 0U)) {
    i--;
    op->counter[i] += n;
    n = (op->counter[i] < n) ? 1U : 0U;
  }
}

/**
 * @brief   Processes a block through the registers.
 *
 * @param[in] op        operation context
 * @param[in] in        input words, most significant first
 * @param[out] out      output words, most significant first
 * @return              The operation status.
 * @retval false        if the block has been processed.
 * @retval true         on timeout.
 */
static bool ecdc_block(const cry_operation_t *op, const uint32_t *in,
                       uint32_t *out) {
  ECDC_TypeDef *ecdc = op->driver->ecdc;
  unsigned i;

  /* The counter mode of the unit is not used here, in this transfer mode it
     does not increment the counter. The last write starts the unit.*/
  ecdc->CTRL = op->ctrl | ECDC_CTRL_DAT_MOD | ECDC_CTRL_NORMAL_EN;
  for (i = 0U; i < 4U; i++) {
    ecdc->SGSD[i] = in[i];
  }
  if (ecdc_wait(ecdc, ECDC_INT_FG_SINGLE)) {
    return true;
  }
  for (i = 0U; i < 4U; i++) {
    out[i] = ecdc->SGRT[i];
  }

  return false;
}

/**
 * @brief   Produces the keystream of a block and advances the counter.
 *
 * @param[in,out] op    operation context
 * @param[out] ks       keystream words, most significant first
 * @return              The operation status.
 * @retval false        if the block has been processed.
 * @retval true         on timeout.
 */
static bool ecdc_keystream(cry_operation_t *op, uint32_t *ks) {

  if (ecdc_block(op, op->counter, ks)) {
    return true;
  }
  ecdc_advance_counter(op, 1U);

  return false;
}

#if (CH32_CRY_ECDC_DMA_THRESHOLD > 0) || defined(__DOXYGEN__)
/**
 * @brief   Processes blocks through the bus master of the unit.
 * @details The unit writes 32 bytes at a time: with an odd number of blocks
 *          it writes 16 bytes after the end of the output, and it ignores the
 *          bit 4 of the output address. The caller avoids both.
 *
 * @param[in,out] op    operation context
 * @param[in] n         number of blocks, even, up to @p ECDC_MAX_BLOCKS
 * @param[in] in        input buffer
 * @param[out] out      output buffer, aligned to 32 bytes
 * @return              The operation status.
 * @retval false        if the blocks have been processed.
 * @retval true         on timeout.
 */
static bool ecdc_transfer(cry_operation_t *op, uint32_t n, const uint8_t *in,
                          uint8_t *out) {
  hal_crypto_driver_c *cryp = op->driver;
  ECDC_TypeDef *ecdc = cryp->ecdc;
  uint32_t ctrl = op->ctrl | ECDC_CTRL_WRSRAM_EN;
  bool expired;
  unsigned i;

  if (op->ctr) {
    /* The unit takes the counter when it is enabled, a write while it is
       enabled has no effect.*/
    ctrl |= ECDC_CTRL_CIPHER_MOD;
    ecdc->CTRL = ctrl;
    for (i = 0U; i < 4U; i++) {
      ecdc->IV[i] = op->counter[i];
    }
  }

  ecdc_barrier();
  ecdc->DST_ADDR = (uint32_t)out;
  ecdc->SRC_ADDR = (uint32_t)in;

  /* The write of the length starts the unit.*/
  if ((n * ECDC_BLOCK_SIZE) >= (uint32_t)CH32_CRY_ECDC_IRQ_THRESHOLD) {
    ecdc->CTRL = ctrl | ECDC_CTRL_NORMAL_EN | ECDC_CTRL_IE_WRSRAM;
    chSysLock();
    ecdc->SRAM_LEN = n;
    expired = chThdSuspendTimeoutS(&cryp->thread, ECDC_IRQ_TIMEOUT) != MSG_OK;
    chSysUnlock();
  }
  else {
    ecdc->CTRL = ctrl | ECDC_CTRL_NORMAL_EN;
    ecdc->SRAM_LEN = n;
    expired = ecdc_wait(ecdc, ECDC_INT_FG_WRSRAM);
  }
  ecdc_barrier();

  if (op->ctr) {
    ecdc_advance_counter(op, n);
  }

  return expired;
}
#endif

/**
 * @brief   Processes whole blocks.
 *
 * @param[in,out] op    operation context
 * @param[in] n         number of blocks
 * @param[in] in        input buffer
 * @param[out] out      output buffer
 * @return              The operation status.
 * @retval false        if the blocks have been processed.
 * @retval true         on timeout.
 */
static bool ecdc_process(cry_operation_t *op, size_t n, const uint8_t *in,
                         uint8_t *out) {

  while (n > 0U) {
    uint32_t win[4], wout[4];
    size_t done = 1U;
    unsigned i;

#if CH32_CRY_ECDC_DMA_THRESHOLD > 0
    /* If the output is aligned to 16 bytes only then the first block goes
       through the registers, and so does the last one of an odd number.*/
    if (((n * ECDC_BLOCK_SIZE) >= (size_t)CH32_CRY_ECDC_DMA_THRESHOLD) &&
        (n >= 2U) && (((uint32_t)out & 31U) == 0U)) {
      done = (n > ECDC_MAX_BLOCKS) ? ECDC_MAX_BLOCKS : (n & ~(size_t)1U);
      if (ecdc_transfer(op, (uint32_t)done, in, out)) {
        return true;
      }
    }
    else
#endif
    {
      for (i = 0U; i < 4U; i++) {
        win[i] = ecdc_get_word(&in[i * 4U]);
      }
      if (op->ctr) {
        if (ecdc_keystream(op, wout)) {
          return true;
        }
        for (i = 0U; i < 4U; i++) {
          wout[i] ^= win[i];
        }
      }
      else if (ecdc_block(op, win, wout)) {
        return true;
      }
      for (i = 0U; i < 4U; i++) {
        ecdc_put_word(&out[i * 4U], wout[i]);
      }
    }
    n   -= done;
    in  += done * ECDC_BLOCK_SIZE;
    out += done * ECDC_BLOCK_SIZE;
  }

  return false;
}

/**
 * @brief   Codebook mode fragment, whole blocks are output and the rest is
 *          kept for the next fragment.
 *
 * @param[in,out] op    operation context
 * @param[in] size      input length, in bytes
 * @param[in] in        input buffer
 * @param[out] out      output buffer
 * @param[out] out_length output length, in bytes
 * @return              The operation status.
 * @retval false        if the fragment has been processed.
 * @retval true         on timeout.
 */
static bool ecdc_update_ecb(cry_operation_t *op, size_t size,
                            const uint8_t *in, uint8_t *out,
                            size_t *out_length) {
  size_t n;

  if (op->partial_size > 0U) {
    n = ECDC_BLOCK_SIZE - op->partial_size;
    if (n > size) {
      n = size;
    }
    memcpy(&op->partial[op->partial_size], in, n);
    op->partial_size += n;
    in               += n;
    size             -= n;
    if (op->partial_size < ECDC_BLOCK_SIZE) {
      return false;
    }
    if (ecdc_process(op, 1U, op->partial, out)) {
      return true;
    }
    op->partial_size = 0U;
    out         += ECDC_BLOCK_SIZE;
    *out_length += ECDC_BLOCK_SIZE;
  }

  n = size / ECDC_BLOCK_SIZE;
  if (ecdc_process(op, n, in, out)) {
    return true;
  }
  n           *= ECDC_BLOCK_SIZE;
  *out_length += n;

  op->partial_size = size - n;
  memcpy(op->partial, &in[n], op->partial_size);

  return false;
}

/**
 * @brief   Counter mode fragment, all the bytes are output.
 *
 * @param[in,out] op    operation context
 * @param[in] size      input length, in bytes
 * @param[in] in        input buffer
 * @param[out] out      output buffer
 * @return              The operation status.
 * @retval false        if the fragment has been processed.
 * @retval true         on timeout.
 */
static bool ecdc_update_ctr(cry_operation_t *op, size_t size,
                            const uint8_t *in, uint8_t *out) {
  uint32_t ks[4];
  size_t n;
  unsigned i;

  /* Rest of the last keystream block.*/
  while ((op->partial_size > 0U) && (size > 0U)) {
    *out++ = *in++ ^ op->partial[ECDC_BLOCK_SIZE - op->partial_size];
    op->partial_size--;
    size--;
  }

  n = size / ECDC_BLOCK_SIZE;
  if (ecdc_process(op, n, in, out)) {
    return true;
  }
  in   += n * ECDC_BLOCK_SIZE;
  out  += n * ECDC_BLOCK_SIZE;
  size -= n * ECDC_BLOCK_SIZE;

  if (size > 0U) {
    if (ecdc_keystream(op, ks)) {
      return true;
    }
    for (i = 0U; i < 4U; i++) {
      ecdc_put_word(&op->partial[i * 4U], ks[i]);
    }
    op->partial_size = ECDC_BLOCK_SIZE - size;
    for (i = 0U; i < size; i++) {
      out[i] = in[i] ^ op->partial[i];
    }
  }

  return false;
}

/*===========================================================================*/
/* Driver interrupt handlers.                                                */
/*===========================================================================*/

#if CH32_CRY_USE_ECDC1 || defined(__DOXYGEN__)
/**
 * @brief   ECDC1 interrupt handler.
 *
 * @isr
 */
CH_IRQ_HANDLER(CH32_ECDC_HANDLER) {

  CH_IRQ_PROLOGUE();

  CRYD1.ecdc->INT_FG = ECDC_INT_FG_WRSRAM;

  chSysLockFromISR();
  chThdResumeI(&CRYD1.thread, MSG_OK);
  chSysUnlockFromISR();

  CH_IRQ_EPILOGUE();
}
#endif

/*===========================================================================*/
/* Driver exported functions.                                                */
/*===========================================================================*/

/**
 * @brief   Low level crypto driver initialization.
 *
 * @notapi
 */
void cry_lld_init(void) {

#if CH32_CRY_USE_ECDC1
  cryObjectInit(&CRYD1);
  CRYD1.ecdc = ECDC;
#endif
}

/**
 * @brief   Initializes the LLD driver fields.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 *
 * @notapi
 */
void cry_lld_object_init(hal_crypto_driver_c *cryp) {

  cryp->ecdc        = NULL;
  cryp->unit_free   = true;
  cryp->tkey_loaded = false;
  cryp->tkey_klen   = 0U;
  memset(cryp->tkey, 0, sizeof (cryp->tkey));
  cryp->thread      = NULL;
  cryp->generation  = 0U;
}

/**
 * @brief   Configures and activates the crypto peripheral.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_start(hal_crypto_driver_c *cryp) {

#if CH32_CRY_USE_ECDC1
  if (&CRYD1 == cryp) {
    rccEnableECDC(true);
    rccResetECDC();
    pficEnableVector(CH32_ECDC_NUMBER, CH32_IRQ_ECDC_PRIORITY);
  }
#endif

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Deactivates the crypto peripheral.
 * @details Erases the transient key and invalidates all the open contexts.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 *
 * @notapi
 */
void cry_lld_stop(hal_crypto_driver_c *cryp) {

#if CH32_CRY_USE_ECDC1
  if (&CRYD1 == cryp) {
    pficDisableVector(CH32_ECDC_NUMBER);

    /* The reset erases the keys in the unit.*/
    rccResetECDC();
    rccDisableECDC();
  }
#endif

  cryp->unit_free   = true;
  cryp->tkey_loaded = false;
  cryp->tkey_klen   = 0U;
  memset(cryp->tkey, 0, sizeof (cryp->tkey));
  cryp->generation++;
}

/**
 * @brief   Selects a configuration.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] config    requested configuration
 * @return              The selected configuration, or NULL.
 *
 * @notapi
 */
const hal_crypto_config_t *cry_lld_setcfg(hal_crypto_driver_c *cryp,
                                          const hal_crypto_config_t *config) {

  return cryp->unit_free ? config : NULL;
}

/**
 * @brief   Selects a configuration by index.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] cfgnum    configuration index
 * @return              The selected configuration, or NULL.
 *
 * @notapi
 */
const hal_crypto_config_t *cry_lld_selcfg(hal_crypto_driver_c *cryp,
                                          unsigned cfgnum) {

  return (cryp->unit_free && (cfgnum == 0U)) ? &cry_default_config : NULL;
}

/**
 * @brief   Queries algorithm capabilities.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] algorithm explicit algorithm selector
 * @param[out] caps     algorithm capabilities, cleared by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_get_capabilities(hal_crypto_driver_c *cryp,
                               cry_algorithm_t algorithm,
                               cry_capabilities_t *caps) {

  (void)cryp;

  if ((algorithm != CRY_ALG_AES_ECB) && (algorithm != CRY_ALG_AES_CTR)) {
    return CRY_ERR_UNSUPPORTED;
  }

  caps->flags        = CRY_CAP_STREAM;
  caps->min_key_bits = 128U;
  caps->max_key_bits = 256U;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Loads the transient key.
 * @details Only raw AES keys can be loaded, into the transient key.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[in] key       key identifier
 * @param[in] params    mathematical key parameters
 * @param[in] format    key material encoding
 * @param[in] size      encoded key length, in bytes
 * @param[in] data      encoded key material
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_key_load(hal_crypto_driver_c *cryp, crykey_t key,
                       const cry_key_params_t *params,
                       cry_key_format_t format, size_t size,
                       const uint8_t *data) {
  uint32_t k[8] = {0U};
  size_t i, words;
  msg_t msg = HAL_RET_SUCCESS;

  if ((key != CRY_KEY_TRANSIENT) || (params->type != CRY_KEY_AES) ||
      (format != CRY_KEY_FORMAT_RAW)) {
    return CRY_ERR_UNSUPPORTED;
  }
  if (size != (params->bits / 8U)) {
    return CRY_ERR_ARGUMENT;
  }

  /* 4, 6 or 8 words, the HLD checks the size.*/
  words = size / 4U;
  for (i = 0U; i < words; i++) {
    k[(8U - words) + i] = ecdc_get_word(&data[i * 4U]);
  }

  chSysLock();
  if (!cryp->unit_free) {
    msg = CRY_ERR_BUSY;
  }
  else {
    memcpy(cryp->tkey, k, sizeof (cryp->tkey));
    cryp->tkey_klen   = ((uint32_t)words - 4U) / 2U;
    cryp->tkey_loaded = true;
  }
  chSysUnlock();

  memset(k, 0, sizeof (k));

  return msg;
}

/**
 * @brief   Begins a hash stream, not supported.
 *
 * @param[in] cryp       pointer to the @p hal_crypto_driver_c object
 * @param[out] op        operation context
 * @param[in] algorithm  algorithm
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_hash_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                         cry_algorithm_t algorithm) {

  (void)algorithm;

  cry_op_init(cryp, op, CRY_CLASS_HASH);

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Begins a cipher stream.
 * @details AES-ECB and AES-CTR are supported. The stream holds the unit and
 *          the transient key.
 *
 * @param[in] cryp      pointer to the @p hal_crypto_driver_c object
 * @param[out] op       operation context, initialized by this call
 * @param[in] key       key identifier
 * @param[in] algorithm cipher algorithm
 * @param[in] direction encryption or decryption
 * @param[in] params    cipher parameters
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_cipher_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                           crykey_t key, cry_algorithm_t algorithm,
                           cry_direction_t direction,
                           const cry_cipher_params_t *params) {
  ECDC_TypeDef *ecdc = cryp->ecdc;
  msg_t msg = HAL_RET_SUCCESS;
  unsigned i;

  cry_op_init(cryp, op, CRY_CLASS_CIPHER);

  if ((algorithm != CRY_ALG_AES_ECB) && (algorithm != CRY_ALG_AES_CTR)) {
    return CRY_ERR_UNSUPPORTED;
  }

  chSysLock();
  if ((key != CRY_KEY_TRANSIENT) || !cryp->tkey_loaded) {
    msg = CRY_ERR_KEY;
  }
  else if (!cryp->unit_free) {
    msg = CRY_ERR_BUSY;
  }
  else {
    cryp->unit_free = false;
    op->held        = true;
  }
  chSysUnlock();

  if (msg != HAL_RET_SUCCESS) {
    return msg;
  }

  op->ctr  = algorithm == CRY_ALG_AES_CTR;
  op->ctrl = ECDC_CLOCK_BITS | ECDC_CTRL_ALGRM_MOD |
             (cryp->tkey_klen << ECDC_CTRL_KLEN_Pos);

  /* Expansion of the key, the same for both the directions.*/
  ecdc->CTRL   = op->ctrl;
  ecdc->INT_FG = ECDC_INT_FG_KEYEX;
  for (i = 0U; i < 8U; i++) {
    ecdc->KEY[i] = cryp->tkey[i];
  }
  ecdc->CTRL = op->ctrl | ECDC_CTRL_KEYEX_EN;
  if (ecdc_wait(ecdc, ECDC_INT_FG_KEYEX)) {
    return CRY_ERR_FAILURE;
  }
  ecdc->CTRL = op->ctrl;

  /* The flag is set before the last words of the expanded key are written, a
     block started at once gets a wrong result.*/
  chSysPolledDelayX(ECDC_KEYEX_DELAY);

  if (op->ctr) {
    /* The counter is encrypted in both the directions.*/
    for (i = 0U; i < 4U; i++) {
      op->counter[i] = ecdc_get_word(&params->iv[i * 4U]);
    }
  }
  else if (direction == CRY_DECRYPT) {
    op->ctrl |= ECDC_CTRL_MODE_SEL;
  }

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Begins a MAC stream, not supported.
 *
 * @param[in] cryp       pointer to the @p hal_crypto_driver_c object
 * @param[out] op        operation context
 * @param[in] key        key identifier
 * @param[in] algorithm  algorithm
 * @param[in] verify     true for verification, false for generation
 * @param[in] tag_size   tag size, in bytes
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                        crykey_t key, cry_algorithm_t algorithm,
                        bool verify, size_t tag_size) {

  (void)key;
  (void)algorithm;
  (void)verify;
  (void)tag_size;

  cry_op_init(cryp, op, CRY_CLASS_MAC);

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Begins an AEAD stream, not supported.
 *
 * @param[in] cryp       pointer to the @p hal_crypto_driver_c object
 * @param[out] op        operation context
 * @param[in] key        key identifier
 * @param[in] algorithm  algorithm
 * @param[in] direction  encryption or decryption
 * @param[in] params     parameters
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_begin(hal_crypto_driver_c *cryp, cry_operation_t *op,
                         crykey_t key, cry_algorithm_t algorithm,
                         cry_direction_t direction,
                         const cry_aead_params_t *params) {

  (void)key;
  (void)algorithm;
  (void)direction;
  (void)params;

  cry_op_init(cryp, op, CRY_CLASS_AEAD);

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Adds bytes to a hash stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] size       input length, in bytes
 * @param[in] in         input buffer
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_hash_update(cry_operation_t *op, size_t size,
                          const uint8_t *in) {

  (void)op;
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Adds bytes to a MAC stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] size       input length, in bytes
 * @param[in] in         input buffer
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_update(cry_operation_t *op, size_t size,
                         const uint8_t *in) {

  (void)op;
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Processes a cipher payload fragment.
 * @details In codebook mode only whole blocks are output, the rest is kept
 *          for the next fragment. In counter mode all the bytes are output.
 *
 * @param[in,out] op    active cipher context
 * @param[in] size      input length, in bytes
 * @param[in] in        input buffer
 * @param[in] out_size  output buffer capacity, in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length, preset to zero by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_cipher_update(cry_operation_t *op, size_t size,
                            const uint8_t *in, size_t out_size,
                            uint8_t *out, size_t *out_length) {
  size_t length;
  bool expired;

  chDbgAssert(op->cl == CRY_CLASS_CIPHER, "wrong operation class");

  length = op->ctr ? size :
           ((op->partial_size + size) & ~(size_t)(ECDC_BLOCK_SIZE - 1U));
  if (out_size < length) {
    return CRY_ERR_BUFFER;
  }

  if (size == 0U) {
    return HAL_RET_SUCCESS;
  }

  if (op->ctr) {
    expired     = ecdc_update_ctr(op, size, in, out);
    *out_length = size;
  }
  else {
    expired = ecdc_update_ecb(op, size, in, out, out_length);
  }

  return expired ? CRY_ERR_FAILURE : HAL_RET_SUCCESS;
}

/**
 * @brief   Processes an AEAD payload fragment, not supported.
 *
 * @param[in] op         operation context
 * @param[in] size       input length, in bytes
 * @param[in] in         input buffer
 * @param[in] out_size   output buffer capacity, in bytes
 * @param[out] out       output buffer
 * @param[out] out_length output length
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_update(cry_operation_t *op, size_t size,
                          const uint8_t *in, size_t out_size, uint8_t *out,
                          size_t *out_length) {

  (void)op;
  (void)size;
  (void)in;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Processes associated data of an AEAD stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] size       input length, in bytes
 * @param[in] in         input buffer
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_update_aad(cry_operation_t *op, size_t size,
                              const uint8_t *in) {

  (void)op;
  (void)size;
  (void)in;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes a hash stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] out_size   output buffer capacity, in bytes
 * @param[out] out       output buffer
 * @param[out] out_length output length
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_hash_final(cry_operation_t *op, size_t out_size, uint8_t *out,
                         size_t *out_length) {

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes a cipher stream.
 * @details There is no output. In codebook mode an incomplete block is a
 *          programming error.
 *
 * @param[in,out] op    active cipher context
 * @param[in] out_size  output buffer capacity, in bytes
 * @param[out] out      output buffer
 * @param[out] out_length actual output length, preset to zero by the HLD
 * @return              The operation status.
 *
 * @notapi
 */
msg_t cry_lld_cipher_final(cry_operation_t *op, size_t out_size,
                           uint8_t *out, size_t *out_length) {

  chDbgAssert(op->cl == CRY_CLASS_CIPHER, "wrong operation class");
  chDbgAssert(op->ctr || (op->partial_size == 0U), "partial block");

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;

  return HAL_RET_SUCCESS;
}

/**
 * @brief   Finalizes a MAC generation stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] out_size   output buffer capacity, in bytes
 * @param[out] out       output buffer
 * @param[out] out_length output length
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_final(cry_operation_t *op, size_t out_size, uint8_t *out,
                        size_t *out_length) {

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes a MAC verification stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] tag_size   tag size, in bytes
 * @param[in] tag        tag
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_mac_verify(cry_operation_t *op, size_t tag_size,
                         const uint8_t *tag) {

  (void)op;
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes an AEAD encryption stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] out_size   output buffer capacity, in bytes
 * @param[out] out       output buffer
 * @param[out] out_length output length
 * @param[in] tag_size   tag size, in bytes
 * @param[out] tag       tag
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_final(cry_operation_t *op, size_t out_size, uint8_t *out,
                         size_t *out_length, size_t tag_size, uint8_t *tag) {

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Finalizes an AEAD decryption stream, not supported.
 *
 * @param[in] op         operation context
 * @param[in] out_size   output buffer capacity, in bytes
 * @param[out] out       output buffer
 * @param[out] out_length output length
 * @param[in] tag_size   tag size, in bytes
 * @param[in] tag        tag
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_aead_verify(cry_operation_t *op, size_t out_size,
                          uint8_t *out, size_t *out_length, size_t tag_size,
                          const uint8_t *tag) {

  (void)op;
  (void)out_size;
  (void)out;
  (void)out_length;
  (void)tag_size;
  (void)tag;

  return CRY_ERR_UNSUPPORTED;
}

/**
 * @brief   Aborts a stream, releases its resources and erases the context.
 * @details Valid on idle and on invalidated contexts too.
 *
 * @param[in,out] op    operation context
 *
 * @notapi
 */
void cry_lld_abort(cry_operation_t *op) {
  hal_crypto_driver_c *cryp = cry_lld_operation_driver(op);

  if ((cryp != NULL) && op->held) {
    /* Stops a transfer that did not end and erases the expanded key.*/
#if CH32_CRY_USE_ECDC1
    if (&CRYD1 == cryp) {
      rccResetECDC();
    }
#endif

    chSysLock();
    cryp->unit_free = true;
    chSysUnlock();
  }

  memset(op, 0, sizeof (*op));
}

/**
 * @brief   Executes a single-call operation, not supported.
 *
 * @param[in] cryp       pointer to the @p hal_crypto_driver_c object
 * @param[in] key        key identifier
 * @param[in] algorithm  algorithm
 * @param[in] job        operation parameters and buffers
 * @return              CRY_ERR_UNSUPPORTED.
 *
 * @notapi
 */
msg_t cry_lld_execute(hal_crypto_driver_c *cryp, crykey_t key,
                      cry_algorithm_t algorithm, const cry_job_t *job) {

  (void)cryp;
  (void)key;
  (void)algorithm;
  (void)job;

  return CRY_ERR_UNSUPPORTED;
}

#endif /* HAL_USE_CRY == TRUE */

/** @} */
