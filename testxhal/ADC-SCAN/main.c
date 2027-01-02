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

/*
 * Test of the ADC driver without wires. The pads listed below must not be
 * connected to anything that is stronger than their internal pulls.
 */

#include <string.h>

#include "ch.h"
#include "hal.h"
#include "oop_chprintf.h"

/*===========================================================================*/
/* Test parameters.                                                          */
/*===========================================================================*/

#define TEST_SIO                SIOD0

#if defined(CH587W)
/* Settings for the pads and the supply.*/
#define CFG_PADS                (ADC_CFG_CLK_DIV6 | CH5_ADC_BUF_EN)

/* Settings of the fastest conversions.*/
#define CFG_FAST                (ADC_CFG_CLK_DIV4 | CH5_ADC_BUF_EN)

/* Settings of the temperature sensor.*/
#define CFG_SENSOR              (ADC_CFG_CLK_DIV6 | ADC_CFG_SENSOR)

/* Setting of the register CONVERT in all the groups.*/
#define TEST_CONVERT            ADC_CONVERT_TIME_128

/* The supply in mV with the gain 1/2, the reference voltage is 1.2 V.*/
#define SUPPLY(v)               ((((v) - 1024U) * 1200U) / 1024U)

/* Values of the temperature sensor for 100 degrees.*/
#define SENSOR_SLOPE            126

/* A pad with its pull-up reads above the first value, one with its pull-down
   below the second one.*/
#define LEVEL_HIGH              3500U
#define LEVEL_LOW               1400U

/* Clock of the PLL.*/
#define PLL_CLOCK                                                           \
  (CH5_HCLK == 78000000U ? 624000000U : 480000000U)

/* Clocks of the ADC from the slowest to the fastest.*/
static const struct {
  uint8_t                       cfg;
  uint32_t                      clock;
} clocks[] = {
  {ADC_CFG_CLK_DIV6, PLL_CLOCK / 6U},
  {ADC_CFG_CLK_DIV5, PLL_CLOCK / 5U},
  {ADC_CFG_CLK_DIV4, PLL_CLOCK / 4U}
};
#define NUM_CLOCKS              (sizeof clocks / sizeof clocks[0])
#define CLOCK_PADS              clocks[0].clock
#define CLOCK_FAST              clocks[NUM_CLOCKS - 1U].clock

/* Clock cycles in two conversions.*/
#define CONVERSION2             282U

/* Gains, as value of the sensor relative to the one with its settings, in
   eighths.*/
static const struct {
  uint8_t                       cfg;
  uint8_t                       gain8;
} gains[] = {
  {ADC_CFG_GAIN_1_2, 4U},
  {ADC_CFG_GAIN_1,   8U}
};

static const struct {
  ioportid_t                    port;
  uint8_t                       pad;
  uint8_t                       channel;
} pads[] = {
  {GPIOA, 4U,  ADC_CHANNEL_IN0},
  {GPIOA, 5U,  ADC_CHANNEL_IN1},
  {GPIOA, 12U, ADC_CHANNEL_IN2},
  {GPIOA, 13U, ADC_CHANNEL_IN3},
  {GPIOA, 14U, ADC_CHANNEL_IN4},
  {GPIOA, 3U,  ADC_CHANNEL_IN6},
  {GPIOA, 2U,  ADC_CHANNEL_IN7},
  {GPIOA, 1U,  ADC_CHANNEL_IN8},
  {GPIOA, 0U,  ADC_CHANNEL_IN9},
  {GPIOA, 6U,  ADC_CHANNEL_IN10},
  {GPIOA, 7U,  ADC_CHANNEL_IN11},
  {GPIOA, 8U,  ADC_CHANNEL_IN12},
  {GPIOA, 9U,  ADC_CHANNEL_IN13},
  {GPIOC, 0U,  ADC_CHANNEL_IN14},
  {GPIOC, 1U,  ADC_CHANNEL_IN15},
  {GPIOC, 2U,  ADC_CHANNEL_IN16},
  {GPIOC, 3U,  ADC_CHANNEL_IN17},
  {GPIOC, 4U,  ADC_CHANNEL_IN18}
};
#define NUM_PADS                (sizeof pads / sizeof pads[0])

/* An interval is the time between two samples.*/
#define INTERVAL_ROWS           FALSE

/* Number of channels in the queue.*/
#define QUEUE_SIZE(cfg2)        ((((cfg2) >> CH5_ADC_SCAN_NUM_POS) & 15U) +  \
                                 (((cfg2) & CH5_ADC_SCAN_NUM_H) != 0U ?     \
                                  17U : 1U))

#else /* CH592 */
/* Settings for the pads and the supply.*/
#define CFG_PADS                (ADC_CFG_CLK_3M2 | CH5_ADC_BUF_EN)

/* Settings of the fastest conversions.*/
#define CFG_FAST                (ADC_CFG_CLK_8M | CH5_ADC_BUF_EN)

/* Settings of the temperature sensor.*/
#define CFG_SENSOR              (ADC_CFG_CLK_3M2 | ADC_CFG_SENSOR)

/* Setting of the register CONVERT in all the groups.*/
#define TEST_CONVERT            0U

/* The supply in mV with the gain 1/4, the reference voltage is 1.05 V.*/
#define SUPPLY(v)               ((((v) - 1536U) * 1050U) / 512U)

/* Values of the temperature sensor for 100 degrees.*/
#define SENSOR_SLOPE            283

/* A pad with its pull-up reads above the first value, one with its pull-down
   below the second one.*/
#define LEVEL_HIGH              2800U
#define LEVEL_LOW               2100U

/* Clocks of the ADC from the slowest to the fastest.*/
static const struct {
  uint8_t                       cfg;
  uint32_t                      clock;
} clocks[] = {
  {ADC_CFG_CLK_3M2,  3200000U},
  {ADC_CFG_CLK_4M,   4000000U},
  {ADC_CFG_CLK_5M33, 5333333U},
  {ADC_CFG_CLK_8M,   8000000U}
};
#define NUM_CLOCKS              (sizeof clocks / sizeof clocks[0])
#define CLOCK_PADS              clocks[0].clock
#define CLOCK_FAST              clocks[NUM_CLOCKS - 1U].clock

/* Clock cycles in two conversions.*/
#define CONVERSION2             36U

/* Gains, as value of the sensor relative to the one with its settings, in
   eighths.*/
static const struct {
  uint8_t                       cfg;
  uint8_t                       gain8;
} gains[] = {
  {ADC_CFG_GAIN_1_4, 1U},
  {ADC_CFG_GAIN_1_2, 2U},
  {ADC_CFG_GAIN_1,   4U},
  {ADC_CFG_GAIN_2,   8U}
};

static const struct {
  ioportid_t                    port;
  uint8_t                       pad;
  uint8_t                       channel;
} pads[] = {
  {GPIOA, 4U,  ADC_CHANNEL_IN0},
  {GPIOA, 5U,  ADC_CHANNEL_IN1},
  {GPIOA, 12U, ADC_CHANNEL_IN2},
  {GPIOA, 13U, ADC_CHANNEL_IN3},
  {GPIOA, 14U, ADC_CHANNEL_IN4},
  {GPIOA, 8U,  ADC_CHANNEL_IN12},
  {GPIOA, 9U,  ADC_CHANNEL_IN13}
};
#define NUM_PADS                (sizeof pads / sizeof pads[0])

/* An interval is the time between two sequences.*/
#define INTERVAL_ROWS           TRUE

/* Number of channels in the queue.*/
#define QUEUE_SIZE(cfg2)        ((((cfg2) >> CH5_ADC_SCAN_NUM_POS) & 15U) + 1U)
#endif

/* Cycles of HCLK in a conversion without pauses.*/
#define CYCLES(clock)           ((uint32_t)(((uint64_t)CH5_HCLK *           \
                                             CONVERSION2) / (2U * (clock))))

/* Interrupts and callbacks are late by up to this number of cycles, the code
   is in flash, which is slow, and the kernel checks are enabled.*/
#define LATENCY                 12000U

/* Not a 12 bits value.*/
#define MARK                    0xA55AU
#define GUARD                   4U
#define BUFFER_SIZE             600U

#define CHECK(c)                check((c), __LINE__)

/*===========================================================================*/
/* Test code.                                                                */
/*===========================================================================*/

static hal_buffered_sio_c bsio1;
static uint8_t bsio1_ib[16];
static uint8_t bsio1_ob[128];
static BaseSequentialStream *chp;
static unsigned failures, checks;

static adcsample_t area[BUFFER_SIZE + (2U * GUARD)];
static adcsample_t * const buf = &area[GUARD];

/* One conversion group, changed by the tests. The second one is valid too, but
   it does not belong to the configuration.*/
static adc_conversion_groups_t groups = {
  .grpsnum      = 1U,
  .grps         = {
    {
      .num_channels = 1U,
      .channels     = {ADC_CHANNEL_VBAT}
    },
    {
      .num_channels = 1U,
      .channels     = {ADC_CHANNEL_VBAT}
    }
  }
};

static hal_adc_config_t config = {
  .grps         = &groups,
  .sensor       = true
};

static bool check(bool ok, unsigned line) {

  checks++;
  if (!ok) {
    failures++;
    chprintf(chp, "FAILED line %u\r\n", line);
    chThdSleepMilliseconds(20);
  }
  return ok;
}

CC_FORCE_INLINE static inline uint32_t counter(void) {

  return (uint32_t)HAL_LLD_GET_CNT_VALUE();
}

static void set_group(uint8_t cfg, uint16_t interval, size_t n,
                      const uint8_t *channels) {
  adc_conversion_group_t *grpp = &groups.grps[0];

  grpp->cfg          = cfg;
  grpp->convert      = TEST_CONVERT;
  grpp->interval     = interval;
  grpp->num_channels = (adc_channels_num_t)n;
  memset(grpp->channels, 0xFF, sizeof grpp->channels);
  memcpy(grpp->channels, channels, n);
}

static void set_channel(uint8_t cfg, uint16_t interval, uint8_t channel) {

  set_group(cfg, interval, 1U, &channel);
}

static void clear_buffer(void) {
  size_t i;

  for (i = 0U; i < (BUFFER_SIZE + (2U * GUARD)); i++) {
    area[i] = MARK;
  }
}

/* The first n samples are written, nothing else is.*/
static bool is_filled(size_t n) {
  size_t i;

  for (i = 0U; i < (BUFFER_SIZE + (2U * GUARD)); i++) {
    bool inside = (i >= GUARD) && (i < (n + GUARD));

    if (inside ? (area[i] > 4095U) : (area[i] != MARK)) {
      return false;
    }
  }

  return true;
}

static bool is_near(unsigned a, unsigned b, unsigned tolerance) {

  return (a <= (b + tolerance)) && (b <= (a + tolerance));
}

/* Average of 32 conversions after some that are ignored.*/
static unsigned average(void) {
  unsigned i, sum = 0U;

  if (adcConvert(&ADCD1, 0U, buf, 40U) != MSG_OK) {
    return 0U;
  }
  for (i = 8U; i < 40U; i++) {
    sum += buf[i];
  }

  return sum / 32U;
}

static void set_pad(size_t i, bool high) {

  palSetPadMode(pads[i].port, pads[i].pad,
                high ? PAL_MODE_INPUT_PULLUP : PAL_MODE_INPUT_PULLDOWN);
}

static void set_pads(size_t high) {
  size_t i;

  for (i = 0U; i < NUM_PADS; i++) {
    set_pad(i, i == high);
  }
  chThdSleepMilliseconds(1);
}

/*
 * Requests that must be refused.
 */
static void test_errors(void) {
  static const adcsample_t flash_buffer[2] = {1U, 2U};
  static hal_adc_config_t no_groups = {.sensor = false};
  adcsample_t *end = (adcsample_t *)(0x20000000U + CH5_ADC_SRAM_SIZE);

  (void)drvStart(&ADCD1, NULL);
  CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, 1U) ==
        HAL_RET_CONFIG_ERROR);
  CHECK(drvSetCfgX(&ADCD1, &no_groups) == HAL_RET_SUCCESS);
  CHECK(adcConvert(&ADCD1, 0U, buf, 1U) == HAL_RET_CONFIG_ERROR);
  CHECK(drvSelectCfgX(&ADCD1, 1U) == NULL);
  CHECK(drvSetCfgX(&ADCD1, &config) == HAL_RET_SUCCESS);

  set_channel(CFG_FAST, 0U, ADC_CHANNEL_VBAT);
  CHECK(adcConvert(&ADCD1, 1U, buf, 1U) == HAL_RET_CONFIG_ERROR);
  groups.grps[0].num_channels = 0U;
  CHECK(adcConvert(&ADCD1, 0U, buf, 1U) == HAL_RET_CONFIG_ERROR);
  groups.grps[0].num_channels = CH5_ADC_MAX_CHANNELS + 1U;
  CHECK(adcConvert(&ADCD1, 0U, buf, 1U) == HAL_RET_CONFIG_ERROR);
  groups.grps[0].num_channels = 1U;
  groups.grps[0].interval     = 257U;
  CHECK(adcConvert(&ADCD1, 0U, buf, 1U) == HAL_RET_CONFIG_ERROR);
  groups.grps[0].interval     = 0U;

  clear_buffer();
  CHECK(adcConvert(&ADCD1, 0U, (adcsample_t *)flash_buffer, 2U) ==
        HAL_RET_INV_ARG);
  CHECK(adcConvert(&ADCD1, 0U, end, 1U) == HAL_RET_INV_ARG);
  CHECK(adcConvert(&ADCD1, 0U, end - 1, 2U) == HAL_RET_INV_ARG);
  CHECK(adcConvert(&ADCD1, 0U, buf, CH5_ADC_SRAM_SIZE / 2U) ==
        HAL_RET_INV_ARG);
  CHECK(adcConvert(&ADCD1, 0U, buf, 0x80000002U) == HAL_RET_INV_ARG);
  CHECK(is_filled(0U));
  CHECK(drvGetStateX(&ADCD1) == HAL_DRV_STATE_READY);
  CHECK(adcConvert(&ADCD1, 0U, buf, 1U) == MSG_OK);
  CHECK(is_filled(1U));
}

/*
 * The internal channels, all the clocks and gains.
 */
static void test_internal(void) {
  uint32_t calibration = CH5_ADC_CALIBRATION;
  unsigned sensor, supply, offset, i, v;
  int temperature;

  set_channel(CFG_PADS, 0U, ADC_CHANNEL_VBAT);
  supply = average();
  chprintf(chp, "Supply %u, %u mV\r\n", supply, SUPPLY(supply));
  CHECK((SUPPLY(supply) > 3000U) && (SUPPLY(supply) < 3600U));

  set_channel(CFG_SENSOR, 0U, ADC_CHANNEL_SENSOR);
  sensor = average();
  temperature = (int)(calibration >> 16) +
                ((((int)sensor - (int)(calibration & 0xFFFFU)) * 100) /
                 SENSOR_SLOPE);
  chprintf(chp, "Sensor %u, %d C\r\n", sensor, temperature);
  CHECK((temperature > 5) && (temperature < 75));

  /* The groups can be changed between two conversions, the first sample is
     already close.*/
  for (i = 0U; i < 20U; i++) {
    set_channel(CFG_PADS, 0U, ADC_CHANNEL_VBAT);
    CHECK((adcConvert(&ADCD1, 0U, buf, 1U) == MSG_OK) &&
          is_near(buf[0], supply, 40U));
    set_channel(CFG_SENSOR, 0U, ADC_CHANNEL_SENSOR);
    CHECK((adcConvert(&ADCD1, 0U, buf, 1U) == MSG_OK) &&
          is_near(buf[0], sensor, 40U));
  }

  for (i = 0U; i < NUM_CLOCKS; i++) {
    set_channel(clocks[i].cfg | CH5_ADC_BUF_EN, 0U, ADC_CHANNEL_VBAT);
    v = average();
    CHECK(is_near(v, supply, 12U));
    set_channel(clocks[i].cfg | ADC_CFG_SENSOR, 0U, ADC_CHANNEL_SENSOR);
    CHECK(is_near(average(), sensor, 12U));
  }

  /* The signal of the sensor is proportional to the gain.*/
  for (i = 0U; i < (sizeof gains / sizeof gains[0]); i++) {
    set_channel(CH5_ADC_DIFF_EN | gains[i].cfg, 0U, ADC_CHANNEL_SENSOR);
    v = average();
    chprintf(chp, "Gain %u/8, %u\r\n", gains[i].gain8, v);
    CHECK(is_near(v, 2048U + (((sensor - 2048U) * gains[i].gain8) / 8U),
                  60U));
  }

  /* The offset, as the inverted value.*/
  set_channel(CFG_PADS | ADC_CFG_GAIN_1 | CH5_ADC_OFFSET_TEST, 0U,
              ADC_CHANNEL_IN0);
  offset = average();
  chprintf(chp, "Offset test %u\r\n", offset);
  CHECK(is_near(offset, 2048U, 40U));

  /* The switch of the sensor, also of a driver that is ready.*/
  config.sensor = false;
  (void)drvSetCfgX(&ADCD1, &config);
  set_channel(CFG_SENSOR, 0U, ADC_CHANNEL_SENSOR);
  CHECK(!is_near(average(), sensor, 200U));
  config.sensor = true;
  (void)drvSetCfgX(&ADCD1, &config);
  chThdSleepMilliseconds(1);
  CHECK(is_near(average(), sensor, 20U));

  /* The start of the driver does it too.*/
  drvStop(&ADCD1);
  CHECK((ADC1->CFG == 0U) && (ADC1->TEM_SENSOR == 0U));
  CHECK(drvStart(&ADCD1, &config) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(1);
  CHECK(is_near(average(), sensor, 20U));
}

/*
 * Each pad belongs to its channel, in sequences of all the lengths.
 */
static void test_channels(void) {
  uint8_t channels[CH5_ADC_MAX_CHANNELS];
  size_t n, i, j, high, map[CH5_ADC_MAX_CHANNELS];

  for (high = 0U; high <= NUM_PADS; high++) {
    set_pads(high);
    for (n = 1U; n <= CH5_ADC_MAX_CHANNELS; n++) {
      bool ok = true;

      /* Another sequence each time, a channel can be there more than once.*/
      for (i = 0U; i < n; i++) {
        map[i]      = ((i * 3U) + n + high) % NUM_PADS;
        channels[i] = pads[map[i]].channel;
      }
      set_group(CFG_PADS, 0U, n, channels);
      clear_buffer();
      CHECK(adcConvert(&ADCD1, 0U, buf, 4U) == MSG_OK);
      CHECK(is_filled(n * 4U));
      for (j = 0U; j < (4U * n); j++) {
        adcsample_t v = buf[j];

        if ((map[j % n] == high) ? (v < LEVEL_HIGH) : (v > LEVEL_LOW)) {
          ok = false;
        }
      }
      CHECK(ok);
    }
  }

  /* Differential inputs, IN0 and IN2.*/
  set_channel((CFG_PADS ^ CH5_ADC_BUF_EN) | CH5_ADC_DIFF_EN, 0U,
              ADC_CHANNEL_IN0);
  set_pads(0U);
  CHECK(average() > 2600U);
  set_pads(2U);
  CHECK(average() < 1500U);
  set_pads(NUM_PADS);
  CHECK(is_near(average(), 2048U, 40U));
}

/* Callback data.*/
static volatile unsigned callbacks, half_events, full_events, bad_events;
static volatile unsigned complete_events, restarts;
static volatile uint32_t last_time;
static size_t cb_size, cb_half;
static uint32_t cb_sample;
static size_t cb_row;
static bool cb_fast;

static void linear_callback(void *ip) {

  last_time = counter();
  callbacks++;
  if (drvGetStateX(ip) == HAL_DRV_STATE_COMPLETE) {
    complete_events++;
  }
  if (restarts > 0U) {
    restarts--;
    chSysLockFromISR();
    (void)adcStartConversionLinearI(ip, 0U, buf, cb_size);
    chSysUnlockFromISR();
  }
}

/*
 * Linear conversions, sizes and times.
 */
static void test_linear(void) {
  static const uint16_t sizes[] = {1U, 2U, 4U, 16U, 100U, 300U, 600U};
  static const uint16_t intervals[] = {256U, 200U, 129U, 64U};
  static const uint8_t two[] = {ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT};
  static const uint8_t twelve[12] = {
    ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT,
    ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT,
    ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT, ADC_CHANNEL_VBAT
  };
  uint32_t start, time, expected;
  unsigned i;

  for (i = 0U; i < (sizeof sizes / sizeof sizes[0]); i++) {
    set_channel(CFG_FAST, 0U, ADC_CHANNEL_VBAT);
    clear_buffer();
    CHECK(adcConvert(&ADCD1, 0U, buf, sizes[i]) == MSG_OK);
    chThdSleepMilliseconds(1);
    CHECK(is_filled(sizes[i]));
    CHECK(drvGetStateX(&ADCD1) == HAL_DRV_STATE_READY);
    CHECK(adcGetAndClearEventsX(&ADCD1, ~0U) ==
          ADC_EVENT_COMPLETE);
    if (sizes[i] > 1U) {
      set_group(CFG_FAST, 0U, 2U, two);
      clear_buffer();
      CHECK(adcConvert(&ADCD1, 0U, buf, sizes[i] / 2U) == MSG_OK);
      chThdSleepMilliseconds(1);
      CHECK(is_filled(sizes[i]));
    }
  }

  drvSetCallbackX(&ADCD1, linear_callback);
  for (i = 0U; i < NUM_CLOCKS; i++) {
    set_channel(clocks[i].cfg | CH5_ADC_BUF_EN, 0U, ADC_CHANNEL_VBAT);
    callbacks       = 0U;
    complete_events = 0U;
    start = counter();
    CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, 600U) ==
          HAL_RET_SUCCESS);
    chThdSleepMilliseconds(10);
    CHECK((callbacks == 1U) && (complete_events == 1U));
    expected = CYCLES(clocks[i].clock) * 600U;
    time     = last_time - start;
    chprintf(chp, "Clock %u, %u cycles, expected %u\r\n", clocks[i].clock,
             time, expected);
    chThdSleepMilliseconds(20);
    CHECK((time > (expected - (expected / 50U))) &&
          (time < (expected + (expected / 50U) + LATENCY)));
  }
  for (i = 0U; i < (sizeof intervals / sizeof intervals[0]); i++) {
    set_channel(CFG_FAST, intervals[i], ADC_CHANNEL_VBAT);
    callbacks = 0U;
    clear_buffer();
    start = counter();
    CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, 100U) ==
          HAL_RET_SUCCESS);
    chThdSleepMilliseconds(CH5_HCLK < 20000000U ? 80 : 20);
    CHECK(callbacks == 1U);
    CHECK(is_filled(100U));
    expected = intervals[i] * 16U * 100U;
    time     = last_time - start;
    CHECK((time > (expected - (2U * 16U * intervals[i]))) &&
          (time < (expected + (16U * intervals[i]) + LATENCY)));
  }

  /* The interval with more than one channel.*/
  set_group(CFG_FAST, 256U, 12U, twelve);
  callbacks = 0U;
  clear_buffer();
  start = counter();
  CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, 50U) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(80);
  expected = 256U * 16U * (INTERVAL_ROWS == TRUE ? 50U : 600U);
  time     = last_time - start;
  CHECK((callbacks == 1U) && is_filled(600U));
  if (CYCLES(CLOCK_FAST) * 12U < (256U * 16U)) {
    CHECK((time > (expected - (2U * 16U * 256U))) &&
          (time < (expected + (16U * 256U) + LATENCY)));
  }

  /* Restarted by the callback.*/
  set_channel(CFG_FAST, 0U, ADC_CHANNEL_VBAT);
  callbacks = 0U;
  cb_size   = 20U;
  restarts  = 9U;
  clear_buffer();
  CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, cb_size) ==
        HAL_RET_SUCCESS);
  chThdSleepMilliseconds(20);
  CHECK((callbacks == 10U) && is_filled(cb_size));
  CHECK(drvGetStateX(&ADCD1) == HAL_DRV_STATE_READY);
  drvSetCallbackX(&ADCD1, NULL);
}

/* The half that an event is about has been written since the last one. The
   other one has just been started.*/
static void circular_callback(void *ip) {
  hal_adc_driver_c *adcp = ip;
  bool full = drvGetStateX(ip) == HAL_DRV_STATE_FULL;
  size_t i, n = cb_half, done, late, step;
  adcsample_t *p = buf;

  /* Samples in the other half.*/
  done = ((uint32_t)adcp->adc->DMA_NOW - ((uint32_t)buf & 0xFFFFU)) / 2U;

  callbacks++;
  if (full) {
    full_events++;
    p = &buf[cb_half];
    n = cb_size - cb_half;
  }
  else {
    half_events++;
    done -= cb_half;
  }
  if (cb_fast) {
    return;
  }
  if ((cb_half > 0U) && (half_events != (full_events + (full ? 0U : 1U)))) {
    bad_events++;
  }
  /* Some of the samples up to the last one, all of them would take too long.*/
  step = (n / 24U) + 1U;
  for (i = (n - 1U) % step; i < n; i += step) {
    if (p[i] > 4095U) {
      bad_events++;
    }
    p[i] = MARK;
  }
  late = ((LATENCY / cb_sample) + 1U) * cb_row;
  if (!full && (cb_row == 1U)) {
    late += CH5_ADC_MAX_CHANNELS - 1U;
  }
  if ((late < n) && (done > late)) {
    bad_events++;
  }
}

/* Number of channels in the queue for a circular buffer.*/
static size_t queue_size(size_t n, size_t depth, bool rows) {
  size_t repeat = rows ? 1U : CH5_ADC_MAX_CHANNELS / n;

#if defined(CH587W)
  /* The halves are converted one by one, without a pause with an interval.*/
  if ((n > 1U) && (depth > 1U)) {
    repeat = 1U;
  }
#endif

  /* As many samples between two interrupts as possible.*/
  if (repeat > (depth / 2U)) {
    repeat = depth / 2U;
  }

  return depth == 1U ? n : n * repeat;
}

/* The queue of short buffers without pauses. The conversion is stopped at once,
   its interrupts would take all the CPU time.*/
static void short_buffers(size_t n) {
  uint8_t channels[CH5_ADC_MAX_CHANNELS];
  size_t i, depth, size;
  msg_t msg;

  for (i = 0U; i < n; i++) {
    channels[i] = pads[i % NUM_PADS].channel;
  }
  set_group(CFG_PADS, 0U, n, channels);
  for (depth = 2U; depth <= 30U; depth += 2U) {
    chSysLock();
    msg  = adcStartConversionCircularI(&ADCD1, 0U, buf, depth);
    size = QUEUE_SIZE(ADC1->SCAN_CFG2);
    adcStopConversionI(&ADCD1);
    chSysUnlock();
    CHECK((msg == HAL_RET_SUCCESS) && (size == queue_size(n, depth, false)));
  }
}

static void circular(uint8_t cfg, uint32_t sample, uint16_t interval, size_t n,
                     size_t depth, unsigned rounds) {
  uint8_t channels[CH5_ADC_MAX_CHANNELS];
  bool rows = (interval != 0U) && (INTERVAL_ROWS == TRUE);
  size_t i;

  for (i = 0U; i < n; i++) {
    channels[i] = pads[i % NUM_PADS].channel;
  }
  set_group(cfg, interval, n, channels);
  clear_buffer();
  half_events = 0U;
  full_events = 0U;
  bad_events  = 0U;
  cb_size     = n * depth;
  cb_half     = depth == 1U ? 0U : cb_size / 2U;
  cb_row      = rows ? n : 1U;
  cb_sample   = interval == 0U ? sample : interval * 16U;

  /* The events are only checked if there is enough time for it.*/
  cb_fast     = (depth == 1U) ||
                (((cb_half / cb_row) * cb_sample) < (2U * LATENCY));
  CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, depth) ==
        HAL_RET_SUCCESS);
  CHECK(QUEUE_SIZE(ADC1->SCAN_CFG2) == queue_size(n, depth, rows));

  for (i = 0U; (i < 2000U) && (full_events < rounds) && (bad_events == 0U);
       i++) {
    chThdSleepMilliseconds(1);
  }
  adcStopConversion(&ADCD1);
  CHECK(full_events >= rounds);
  CHECK(drvGetStateX(&ADCD1) == HAL_DRV_STATE_READY);
  for (i = 0U; i < GUARD; i++) {
    CHECK((area[i] == MARK) && (buf[cb_size + i] == MARK));
  }
  if (!CHECK(bad_events == 0U)) {
    chprintf(chp, "%u channels, depth %u, interval %u: ", n, depth, interval);
    chprintf(chp, "bad %u half %u full %u\r\n", bad_events, half_events,
             full_events);
    chThdSleepMilliseconds(20);
  }
}

static uint8_t order_ok;

/* The order of the channels is the same after each turn of the buffer.*/
static void order_callback(void *ip) {
  size_t i;

  if (drvGetStateX(ip) == HAL_DRV_STATE_FULL) {
    full_events++;
    for (i = cb_half; i < cb_size; i += 7U) {
      if (((i % 5U) == 3U) ? (buf[i] < LEVEL_HIGH) : (buf[i] > LEVEL_LOW)) {
        order_ok = 0U;
      }
    }
  }
}

static volatile uint32_t first_time;

static void time_callback(void *ip) {

  if (drvGetStateX(ip) == HAL_DRV_STATE_FULL) {
    last_time = counter();
    if (full_events == 0U) {
      first_time = last_time;
    }
    full_events++;
  }
}

/* No samples are lost between the turns of a buffer.*/
static void continuous(uint8_t cfg, uint32_t sample, uint16_t interval,
                       size_t n, size_t depth, unsigned turns) {
  uint8_t channels[CH5_ADC_MAX_CHANNELS];
  uint32_t time, expected, period;
  bool rows = (interval != 0U) && (INTERVAL_ROWS == TRUE);
  size_t i;

  for (i = 0U; i < n; i++) {
    channels[i] = pads[i % NUM_PADS].channel;
  }
  set_group(cfg, interval, n, channels);
  period      = (interval == 0U ? sample : interval * 16U) *
                (rows ? depth : n * depth);
  full_events = 0U;
  CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, depth) ==
        HAL_RET_SUCCESS);
  /* One sleep, a thread that runs again and again would delay the
     interrupts.*/
  chThdSleepMilliseconds(((period * (turns + 2U)) / (CH5_HCLK / 1000U)) + 2U);
  adcStopConversion(&ADCD1);
  time     = last_time - first_time;
  expected = (full_events - 1U) * period;
  chprintf(chp, "%u channels, interval %u: %u cycles, expected %u\r\n", n,
           interval, time, expected);
  chThdSleepMilliseconds(20);
  CHECK(full_events > turns);
  /* In the long test some interrupts can be later than one interval, which
     costs about one sample each. A delay in every half is not accepted.*/
  CHECK(is_near(time, expected, turns > 20U ? (2U * LATENCY) : LATENCY));
}

/* Interrupts that are late, also over the end of a half. Each sample is still
   in the place of its channel, only the one of pad 3 is high.*/
static void late_interrupts(const uint8_t *channels) {
  uint32_t start;
  unsigned i, j, wrong = 0U;

  set_pads(3U);
  set_group(CFG_PADS, 128U, 5U, channels);
  CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, 6U) == HAL_RET_SUCCESS);
  for (i = 0U; i < 48U; i++) {
    chSysLock();
    start = counter();
    while ((counter() - start) < ((i % 24U) * 1536U)) {
    }
    chSysUnlock();
    chThdSleepMilliseconds(CH5_HCLK < 20000000U ? 10 : 2);
    for (j = 0U; j < 30U; j++) {
      if ((buf[j] > 4095U) ||
          ((j % 5U) == 3U ? (buf[j] < LEVEL_HIGH) : (buf[j] > LEVEL_LOW))) {
        wrong++;
      }
    }
  }
  adcStopConversion(&ADCD1);
  chprintf(chp, "Late interrupts, %u samples in a wrong place\r\n", wrong);
  CHECK(wrong == 0U);
}

/* Loops of a thread in 30 ms.*/
static unsigned spin(void) {
  systime_t start = chVTGetSystemTime();
  unsigned n = 0U;

  while (chTimeDiffX(start, chVTGetSystemTimeX()) < TIME_MS2I(30)) {
    n++;
  }

  return n;
}

/*
 * Circular conversions.
 */
static void test_circular(void) {
  static const uint8_t lengths[] = {1U, 2U, 3U, 5U, 7U, CH5_ADC_MAX_CHANNELS};
  static const uint16_t depths[] = {1U, 2U, 4U, 6U, 10U, 14U, 24U, 26U, 48U};
  uint8_t channels[5];
  size_t i, j, idle;

  set_pads(NUM_PADS);
  drvSetCallbackX(&ADCD1, circular_callback);
  for (i = 0U; i < sizeof lengths; i++) {
    short_buffers(lengths[i]);
    for (j = 0U; j < (sizeof depths / sizeof depths[0]); j++) {
      if (((size_t)lengths[i] * depths[j]) <= BUFFER_SIZE) {
        circular(CFG_FAST, 0U, 256U, lengths[i], depths[j], 4U);
      }
    }
  }

  /* Without pauses, if the interrupts are fast enough for it.*/
  for (i = 0U; i < NUM_CLOCKS; i++) {
    if ((CYCLES(clocks[i].clock) * 300U) > (2U * LATENCY)) {
      circular(clocks[i].cfg | CH5_ADC_BUF_EN, CYCLES(clocks[i].clock), 0U,
               1U, 600U, 30U);
      circular(clocks[i].cfg | CH5_ADC_BUF_EN, CYCLES(clocks[i].clock), 0U,
               12U, 50U, 30U);
      circular(clocks[i].cfg | CH5_ADC_BUF_EN, CYCLES(clocks[i].clock), 0U,
               7U, 84U, 30U);
      circular(clocks[i].cfg | CH5_ADC_BUF_EN, CYCLES(clocks[i].clock), 0U,
               1U, 514U, 30U);
    }
    else {
      chprintf(chp, "Clock %u is too fast for circular buffers\r\n",
               clocks[i].clock);
    }
  }

  drvSetCallbackX(&ADCD1, time_callback);
  continuous(CFG_FAST, 0U, 128U, 1U, 200U, 20U);
  continuous(CFG_FAST, 0U, 256U, 3U, 16U, 160U);
  continuous(CFG_FAST, 0U, 200U, 1U, 4U, 20U);
  if ((CYCLES(CLOCK_FAST) * 300U) > LATENCY) {
    continuous(CFG_FAST, CYCLES(CLOCK_FAST), 0U, 1U, BUFFER_SIZE, 20U);
  }

  /* The load of the interrupts, as the part of the time that a thread does not
     have.*/
  drvSetCallbackX(&ADCD1, NULL);
  idle = spin();
  for (i = 0U; i < NUM_CLOCKS; i++) {
    set_channel(clocks[i].cfg | CH5_ADC_BUF_EN, 0U, ADC_CHANNEL_VBAT);
    (void)adcStartConversionCircular(&ADCD1, 0U, buf, BUFFER_SIZE);
    j = spin();
    adcStopConversion(&ADCD1);
    chprintf(chp, "Clock %u, circular, load %u%%\r\n", clocks[i].clock,
             100U - ((j * 100U) / idle));
    chThdSleepMilliseconds(20);
  }

  /* The scan does not lose its place.*/
  drvSetCallbackX(&ADCD1, order_callback);
  for (i = 0U; i < 5U; i++) {
    channels[i] = pads[i].channel;
  }
  for (i = 0U; i < 2U; i++) {
    if ((i == 0U) && ((CYCLES(CLOCK_PADS) * 300U) < (2U * LATENCY))) {
      continue;
    }
    set_pads(3U);
    set_group(CFG_PADS, i == 0U ? 0U : 64U, 5U, channels);
    clear_buffer();
    full_events = 0U;
    order_ok    = 1U;
    cb_size     = BUFFER_SIZE;
    cb_half     = BUFFER_SIZE / 2U;
    CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, BUFFER_SIZE / 5U) ==
          HAL_RET_SUCCESS);
    chThdSleepMilliseconds(CH5_HCLK < 20000000U ? 800 : 200);
    adcStopConversion(&ADCD1);
    CHECK((full_events > 1U) && (order_ok == 1U));
  }
  drvSetCallbackX(&ADCD1, NULL);
  late_interrupts(channels);
}

static void stop_callback(virtual_timer_t *vtp, void *p) {

  (void)vtp;
  (void)p;
  chSysLockFromISR();
  adcStopConversionI(&ADCD1);
  chSysUnlockFromISR();
}

/*
 * Stops at all the moments of a conversion and waiting threads.
 */
static void test_stop(void) {
  static const uint16_t intervals[] = {0U, 64U};
  static const uint8_t cfgs[] = {CFG_PADS, CFG_FAST};
  virtual_timer_t vt;
  uint32_t start, wait;
  unsigned i, j, old = 0U, changed = 0U, lost = 0U, flags = 0U;

  set_pads(NUM_PADS);
  for (i = 0U; i < 4U; i++) {
    for (wait = 0U; wait < 1200U; wait += 3U) {
      size_t depth = (wait & 1U) == 0U ? BUFFER_SIZE : 2U;

      set_channel(cfgs[i / 2U], intervals[i & 1U],
                  ADC_CHANNEL_VBAT);
      if ((wait & 2U) == 0U) {
        (void)adcStartConversionCircular(&ADCD1, 0U, buf, BUFFER_SIZE);
      }
      else {
        (void)adcStartConversionLinear(&ADCD1, 0U, buf, depth);
      }
      start = counter();
      while ((counter() - start) < wait) {
      }
      adcStopConversion(&ADCD1);
      if ((ADC1->DMA_IF & CH5_ADC_IF_DMA_END) != 0U) {
        flags++;
      }

      /* Nothing of it appears in the next one, a pad that is low.*/
      set_channel(CFG_PADS, 0U, pads[0].channel);
      for (j = 0U; j < 12U; j++) {
        buf[j] = MARK;
      }
      if (adcConvert(&ADCD1, 0U, &buf[4], 4U) != MSG_OK) {
        lost++;
      }
      for (j = 0U; j < 4U; j++) {
        if (buf[4U + j] > LEVEL_LOW) {
          old++;
        }
        if ((buf[j] != MARK) || (buf[8U + j] != MARK)) {
          changed++;
        }
      }
    }
  }
  chprintf(chp, "Stops: %u old samples, %u outside, %u failed, %u flags\r\n",
           old, changed, lost, flags);
  CHECK(flags == 0U);
  CHECK(old == 0U);
  CHECK(changed == 0U);
  CHECK(lost == 0U);

  /* The memory does not change after a stop.*/
  for (i = 0U; i < 20U; i++) {
    set_channel(CFG_FAST, 0U, ADC_CHANNEL_VBAT);
    (void)adcStartConversionCircular(&ADCD1, 0U, buf, BUFFER_SIZE);
    chThdSleepMilliseconds(1);
    adcStopConversion(&ADCD1);
    clear_buffer();
    chThdSleepMilliseconds(1);
    CHECK(is_filled(0U));
  }

  /* Threads waiting for the events of a slow circular conversion.*/
  set_channel(CFG_FAST, 256U, ADC_CHANNEL_VBAT);
  clear_buffer();
  CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, 40U) == HAL_RET_SUCCESS);
  CHECK(adcSynchronizeState(&ADCD1, HAL_DRV_STATE_HALF, TIME_S2I(1)) ==
        MSG_OK);
  CHECK((buf[19] <= 4095U) && (buf[39] == MARK));
  CHECK(adcSynchronizeState(&ADCD1, HAL_DRV_STATE_FULL, TIME_S2I(1)) ==
        MSG_OK);
  CHECK(is_filled(40U));
  CHECK(adcGetEventsX(&ADCD1) == (ADC_EVENT_HALF | ADC_EVENT_FULL));
  adcStopConversion(&ADCD1);
  CHECK(adcStartConversionLinear(&ADCD1, 0U, buf, BUFFER_SIZE) ==
        HAL_RET_SUCCESS);
  CHECK(adcSynchronizeState(&ADCD1, HAL_DRV_STATE_COMPLETE, TIME_MS2I(5)) ==
        MSG_TIMEOUT);
  chVTObjectInit(&vt);
  chVTSet(&vt, TIME_MS2I(5), stop_callback, NULL);
  CHECK(adcSynchronizeState(&ADCD1, HAL_DRV_STATE_COMPLETE, TIME_S2I(1)) ==
        MSG_RESET);

  /* Stopping the driver.*/
  CHECK(adcStartConversionCircular(&ADCD1, 0U, buf, 40U) == HAL_RET_SUCCESS);
  chThdSleepMilliseconds(3);
  drvStop(&ADCD1);
  clear_buffer();
  chThdSleepMilliseconds(5);
  CHECK(is_filled(0U));
  CHECK((ADC1->CFG == 0U) && (ADC1->TEM_SENSOR == 0U));
  CHECK(drvStart(&ADCD1, &config) == HAL_RET_SUCCESS);
  CHECK(adcConvert(&ADCD1, 0U, buf, 8U) == MSG_OK);
  CHECK(is_filled(8U) && (SUPPLY(buf[7]) > 3000U));
}

/*
 * Application entry point.
 */
int main(void) {
  static const struct {
    const char                  *name;
    void                        (*function)(void);
  } tests[] = {
    {"Errors", test_errors}, {"Internal channels", test_internal},
    {"Pads", test_channels}, {"Linear", test_linear},
    {"Circular", test_circular}, {"Stop", test_stop}
  };
  unsigned i;

  halInit();
  chSysInit();

  bsioObjectInit(&bsio1, &TEST_SIO, bsio1_ib, sizeof bsio1_ib,
                 bsio1_ob, sizeof bsio1_ob);
  (void)drvStart(&bsio1, NULL);
  chp = (BaseSequentialStream *)&bsio1.chn;
  chThdSleepMilliseconds(500);
  chprintf(chp, "\r\n=== ADC test, " PLATFORM_NAME ", HCLK %u\r\n", CH5_HCLK);

  for (i = 0U; i < (sizeof tests / sizeof tests[0]); i++) {
    chprintf(chp, "%s\r\n", tests[i].name);
    chThdSleepMilliseconds(20);
    tests[i].function();
  }
  drvStop(&ADCD1);

  chprintf(chp, "%u checks, %u failures\r\n", checks, failures);
  chprintf(chp, "=== ADC test %s\r\n", failures == 0U ? "PASS" : "FAIL");

  while (true) {
    chThdSleepMilliseconds(500);
  }
}
