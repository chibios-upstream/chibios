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

#include "ch.h"
#include "hal.h"
#include "sb.h"

#include "oop_chprintf.h"
#include "oop_nullstreams.h"
#include "hal_posix_tty_sio.h"

#include "startup_defs.h"
#include "bin_romfs.h"
#include "portab.h"

#if defined(PORTAB_MMC_SPI)
#include "hal_mmc_spi.h"
#endif

/* SD card hot-plug, it requires a card detect line, without one the card
   is only checked at startup.*/
#if defined(PORTAB_MMC_SPI) && defined(PORTAB_LINE_SDCD)
#define SDMON_ENABLED                       TRUE
#else
#define SDMON_ENABLED                       FALSE
#endif

/* Card detect polling interval and insertion debounce time.*/
#define SDMON_POLL_MS                       10
#define SDMON_DEBOUNCE_MS                   100

/* Main loop wait, the card detect line is polled at each iteration.*/
#if SDMON_ENABLED == TRUE
#define MAIN_LOOP_WAIT                      TIME_MS2I(SDMON_POLL_MS)
#else
#define MAIN_LOOP_WAIT                      TIME_MS2I(500)
#endif

/* Sandbox objects, SB1 runs a shell loaded from /bin, SB2 runs the FreeRTOS
   client.*/
sb_class_t sbx1, sbx2;

/*===========================================================================*/
/* VIO-related.                                                              */
/*===========================================================================*/

/* SB2 owns the LED.*/
static vio_gpio_units_t gpio_units2 = {
  .n            = 1U,
  .units = {
    [0] = {
      .permissions  = VIO_GPIO_PERM_WRITE,
      .port         = PORTAB_LED1_PORT,
      .mask         = 1U,
      .offset       = PORTAB_LED1_PAD
    }
  }
};

/* SB2 owns the FreeRTOS serial port, if the target defines one.*/
#if defined(PORTAB_SIO_SB2)
static vio_uart_units_t uart_units2 = {
  .n            = 1U,
  .units = {
    [0] = {
      .siop     = &PORTAB_SIO_SB2,
      .vrqsb    = &sbx2,
      .vrqn     = 8
    }
  }
};

static sio_configurations_t uart_configs2 = {
  .cfgsnum      = 1U,
  .cfgs = {
    [0]         = SIO_DEFAULT_CONFIGURATION
  }
};
#else
static vio_uart_units_t uart_units2 = {
  .n            = 0U
};

static sio_configurations_t uart_configs2 = {
  .cfgsnum      = 0U
};
#endif

static vio_conf_t vio_config2 = {
  .gpios        = &gpio_units2,
  .uarts        = &uart_units2,
  .uartconfs    = &uart_configs2
};

/*===========================================================================*/
/* VFS-related.                                                              */
/*===========================================================================*/

#if defined(PORTAB_MMC_SPI)
/* Optional SD card, the FatFS bindings refer to the driver as MMCD1.*/
CC_ALIGN_DATA(32) static uint8_t mmc_buffer[MMC_SPI_BUFFER_SIZE];
MMCSPIDriver MMCD1;

static const MMCSPIConfig mmc_config = {
  .spip               = &PORTAB_MMC_SPI,
  .lscfg              = &portab_mmc_ls_spicfg,
  .hscfg              = &portab_mmc_hs_spicfg,
  .is_inserted        = portab_mmc_is_inserted,
  .is_write_protected = portab_mmc_is_write_protected,
  .arg                = NULL
};

/* FatFS file system on the SD card, it is the SB1 root, its content is
   visible while the card volume is mounted.*/
static vfs_fatfs_driver_c fatfs_driver;

/* Card volume state.*/
static bool sd_mounted;
#endif

#if SDMON_ENABLED == TRUE
/* Card detect state, insertion is reported after the debounce time.*/
static bool sd_present;
static bool sd_debouncing;
static systime_t sd_since;
#endif

/* Read-only /bin, the shell is loaded from it.*/
static vfs_rom_driver_c bin_driver;

/* Private SB1 root, /bin and /dev are mounted over the SD card root, only
   they are visible while no card is mounted.*/
static vfs_root_c sb1_root;
static vfs_streams_driver_c dev_driver;

/* POSIX TTY over the console SIO, and /dev/null.*/
static hal_posix_tty_sio_c ttyS0;
static null_stream_c nullstream;

static const drv_streams_element_t streams[] = {
  DRV_STREAMS_ELEMENT_TTY("ttyS0",
                          VFS_MODE_S_IRUSR | VFS_MODE_S_IWUSR,
                          (tty_i *)oopGetIf(&ttyS0, tty)),
  DRV_STREAMS_ELEMENT_FIFO("null",
                           VFS_MODE_S_IRUSR | VFS_MODE_S_IWUSR,
                           (sequential_stream_i *)oopGetIf(&nullstream, stm)),
  DRV_STREAMS_ELEMENT_END()
};

/* Host messages share the console with SB1.*/
static sequential_stream_i *console;

/*===========================================================================*/
/* SB-related.                                                               */
/*===========================================================================*/

/* Privileged stacks for sandboxes.*/
static SB_STACK(sbx1stk);
static SB_STACK(sbx2stk);

/* Arguments and environments for SB1, commands not in /bin can be put in
   /usr/bin on the SD card.*/
static const char *sbx1_argv[] = {
  "msh",
  NULL
};

static const char *sbx1_envp[] = {
  "PATH=/bin:/usr/bin",
  "PROMPT=sb1> ",
  "HOME=/",
  NULL
};

/* Arguments and environments for SB2.*/
static const char *sbx2_argv[] = {
  "freertos",
  NULL
};

static const char *sbx2_envp[] = {
  NULL
};

/*===========================================================================*/
/* Main and generic code.                                                    */
/*===========================================================================*/

#if defined(PORTAB_MMC_SPI)
/*
 * Connects the SD card and mounts its volume.
 */
static bool sd_connect(void) {
  msg_t ret;

  if (mmcSpiConnect(&MMCD1) != HAL_SUCCESS) {
    return false;
  }

  ret = ffdrvMount("0:", true);
  if (CH_RET_IS_ERROR(ret)) {
    (void)mmcSpiDisconnect(&MMCD1);
    return false;
  }

  return true;
}
#endif

/*
 * SD card initialization, the card is mounted if inserted.
 */
static bool sd_start(void) {
#if defined(PORTAB_MMC_SPI)

  mmcSpiObjectInit(&MMCD1, mmc_buffer);
  if (drvStart(&MMCD1, &mmc_config) != HAL_RET_SUCCESS) {
    chSysHalt("MMC");
  }
  ffdrvObjectInit(&fatfs_driver);

#if SDMON_ENABLED == TRUE
  sd_present = mmcSpiIsCardInserted(&MMCD1);
  sd_debouncing = false;
  sd_mounted = sd_present && sd_connect();
#else
  sd_mounted = sd_connect();
#endif

  return sd_mounted;
#else

  return false;
#endif
}

#if SDMON_ENABLED == TRUE
/*
 * Card detect monitor, called periodically from the main thread. On removal
 * the volume is unmounted and only /bin and /dev remain visible in SB1, on
 * insertion the card is connected and its volume mounted again. Operations
 * in progress on the volume complete before the unmount.
 */
static void sd_monitor(void) {

  if (!mmcSpiIsCardInserted(&MMCD1)) {
    sd_debouncing = false;
    if (sd_present) {
      sd_present = false;
      if (sd_mounted) {
        (void)ffdrvUnmount("0:");
        (void)mmcSpiDisconnect(&MMCD1);
        sd_mounted = false;
      }
      chprintf(console, "\nSD card removed\n");
    }
    return;
  }

  if (sd_present) {
    return;
  }

  /* The card is reported as inserted after the debounce time.*/
  if (!sd_debouncing) {
    sd_debouncing = true;
    sd_since = chVTGetSystemTimeX();
    return;
  }
  if (chTimeDiffX(sd_since, chVTGetSystemTimeX()) <
      TIME_MS2I(SDMON_DEBOUNCE_MS)) {
    return;
  }

  /* A failed mount is retried only after the card is removed and
     inserted again.*/
  sd_debouncing = false;
  sd_present = true;
  sd_mounted = sd_connect();
  chprintf(console, "\nSD card inserted, %s\n",
           sd_mounted ? "mounted" : "mount failed");
}
#endif

/*
 * SB1 root initialization, on the SD card if available.
 */
static void init_root(void) {
  msg_t ret;

#if defined(PORTAB_MMC_SPI)
  vfsrootObjectInit(&sb1_root, (vfs_fs_c *)&fatfs_driver, "/");
#else
  vfsrootObjectInit(&sb1_root, NULL, NULL);
#endif

  ret = ovldrvRegisterDriver(&sb1_root, (vfs_fs_c *)&bin_driver, "bin");
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("VFS /bin");
  }
  ret = ovldrvRegisterDriver(&sb1_root, (vfs_fs_c *)&dev_driver, "dev");
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("VFS /dev");
  }
}

/*
 * Reports a sandbox termination on the console.
 */
static void host_message(const char *name, msg_t msg) {

  chprintf(console, "\n%s terminated: 0x%08x\n", name, msg);
}

/*
 * Loads and starts the shell in SB1, its standard input, output and error
 * are the console TTY.
 */
static void start_sb1(void) {
  vfs_node_c *np;
  msg_t ret;

  /* Restoring the terminal defaults and discarding any state left by the
     previous run, the pending host messages are sent first.*/
  (void)ttyDrain(oopGetIf(&ttyS0, tty));
  ret = pttyReset(&ttyS0);
  if (ret != HAL_RET_SUCCESS) {
    chSysHalt("TTY reset");
  }

  ret = vfsRootOpen(sbGetRoot(&sbx1), "/dev/ttyS0", VO_RDWR, &np);
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("VFS");
  }
  ret = sbRegisterDescriptor(&sbx1, STDIN_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx1 descriptor");
  }
  ret = sbRegisterDescriptor(&sbx1, STDOUT_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx1 descriptor");
  }
  ret = sbRegisterDescriptor(&sbx1, STDERR_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx1 descriptor");
  }
  vfsNodeClose(np);

  /* Loading the shell into the SB1 region, a failed start releases the
     descriptors registered above.*/
  ret = sbExecStatic(&sbx1, NORMALPRIO-10, sbx1stk,
                     "/bin/msh.elf", sbx1_argv, sbx1_envp);
  if (CH_RET_IS_ERROR(ret)) {
    chprintf(console, "SB1 launch failed (0x%08x)\n", ret);
  }
}

/*
 * Starts the FreeRTOS client in SB2, its standard input, output and error
 * are a null stream.
 */
static void start_sb2(void) {
  thread_t *utp;
  msg_t ret;
  vfs_node_c *np;

  ret = vfsFSOpen((vfs_fs_c *)&dev_driver, "/null", VO_RDWR, &np);
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("VFS");
  }
  ret = sbRegisterDescriptor(&sbx2, STDIN_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx2 descriptor");
  }
  ret = sbRegisterDescriptor(&sbx2, STDOUT_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx2 descriptor");
  }
  ret = sbRegisterDescriptor(&sbx2, STDERR_FILENO, (vfs_node_c *)roAddRef(np));
  if (CH_RET_IS_ERROR(ret)) {
    chSysHalt("sbx2 descriptor");
  }
  vfsNodeClose(np);

  /* Starting sandboxed thread 2.*/
  utp = sbStart(&sbx2, NORMALPRIO-20, sbx2stk, sbx2_argv, sbx2_envp);
  if (utp == NULL) {
    chSysHalt("sbx2 failed");
  }
}

/*
 * Restarts a terminated sandbox, a sandbox that failed to start is just
 * started again.
 */
static void check_sandbox(sb_class_t *sbp, const char *name,
                          void (*start)(void)) {

  if (sbIsThreadRunningX(sbp)) {
    return;
  }

  if (sbGetStateX(sbp) != SB_STATE_STOPPED) {
    msg_t msg = sbSync(sbp);

    if (!sbFinalize(sbp)) {
      chSysHalt("finalize");
    }
    host_message(name, msg);

    /* Letting the console drain before the next start.*/
    chThdSleepMilliseconds(500);
  }

  start();
}

/*
 * Application entry point.
 */
int main(void) {
  event_listener_t el1;
  msg_t ret;
  bool sd;

  /*
   * System initializations.
   * - HAL initialization, this also initializes the configured device drivers
   *   and performs the board-specific initializations.
   * - Kernel initialization, the main() function becomes a thread and the
   *   RTOS is active.
   * - Virtual File System initialization.
   * - SandBox manager initialization.
   */
  halInit();
  chSysInit();
  portab_setup();
  vfsInit();
  sbHostInit();

  /* Bus and usage faults have their own handlers, a sandbox terminated by
     a fault reports its exception number in the exit code.*/
  SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk | SCB_SHCSR_USGFAULTENA_Msk;

  /*
   * The console TTY owns the SIO driver, including its callback and RX/TX
   * queues, the host messages go through it too.
   */
  pttyObjectInit(&ttyS0, &PORTAB_SIO_CONSOLE);
  ret = drvStart(&ttyS0, &portab_console_config);
  if (ret != HAL_RET_SUCCESS) {
    chSysHalt("TTY");
  }
  console = (sequential_stream_i *)oopGetIf(&ttyS0, tty);
  nullstmObjectInit(&nullstream);

  /*
   * File systems, the SD card is optional, with a card detect line it is
   * monitored by the main loop.
   */
  romdrvObjectInit(&bin_driver, &bin_romfs);
  stmdrvObjectInit(&dev_driver, &streams[0]);
  sd = sd_start();
  init_root();
  chprintf(console, "\nSB1 root: %s\n",
           sd ? "SD card, with /bin and /dev" : "/bin and /dev only");

  /*
   * Sandbox objects initialization, regions are assigned explicitly.
   */
  sbObjectInit(&sbx1);
  sbSetRegion(&sbx1, 0, STARTUP_RAM1_BASE, STARTUP_RAM1_SIZE,
              SB_REG_IS_CODE_AND_DATA);
  sbSetRoot(&sbx1, &sb1_root);

  sbObjectInit(&sbx2);
  sbSetRegion(&sbx2, 0, STARTUP_FLASH2_BASE, STARTUP_FLASH2_SIZE,
              SB_REG_IS_CODE);
  sbSetRegion(&sbx2, 1, STARTUP_RAM2_BASE, STARTUP_RAM2_SIZE,
              SB_REG_IS_DATA);
  sbSetVirtualIO(&sbx2, &vio_config2);

  /*
   * Listening to sandbox events.
   */
  chEvtRegister(&sb.termination_es, &el1, (eventid_t)0);

  /*
   * Normal main() thread activity, sandboxes are started and restarted on
   * termination, the SD card is mounted and unmounted on insertion and
   * removal.
   */
  while (true) {
    check_sandbox(&sbx1, "SB1", start_sb1);
    check_sandbox(&sbx2, "SB2", start_sb2);
#if SDMON_ENABLED == TRUE
    sd_monitor();
#endif

    /* Waiting for a sandbox event or timeout.*/
    (void)chEvtWaitAnyTimeout(ALL_EVENTS, MAIN_LOOP_WAIT);
  }
}
