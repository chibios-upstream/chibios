# RT-SB-SWITCHED-RAMBOX-FREERTOS-MULTI

Multi-target XHAL sandbox host running two static sandboxes with switched MPU
regions:

- SB1 is a rambox: the host loads the `msh` shell from `/bin` into a fixed
  RAM region using `sbExecStatic()`, code and data share the region. The
  shell loads the commands into the same region, they are not separately
  isolated. Its standard input, output and error are the console TTY,
  `/dev/ttyS0`, a POSIX TTY over the console SIO.
- SB2 runs the FreeRTOS client (`demos/various/SB-CLIENT-FREERTOS`). It owns
  the board LED through VIO GPIO unit 0 and, on targets defining one, a
  serial port through VIO UART unit 0, VRQ 8. Its standard input, output and
  error are connected to a null stream, it has no file system.

The host restarts a sandbox when it terminates and reports the exit code on
the console. Before each shell launch `pttyReset()` restores the terminal
defaults and discards any input and output left by the previous run.

A sandbox terminated by a fault has the PSR of the fault handler as exit
code, its low bits are the exception number: 3 for HardFault, 4 for
MemManage, 5 for BusFault, 6 for UsageFault. In SB1, `crash null`, `crash
sys` and `crash undef` cause the last three.

Targets: STM32G474RE Nucleo-64.

## SB1 file system

The SB1 root contains:

- `/bin`, a read-only ROMFS in the host flash with a minimal command set:
  `msh`, `ls`, `cat`, `hello` and `crash` (each with an `.elf` suffix).
- `/dev`, with `ttyS0` and `null`.

An SD card is optional. The FatFS volume on the card is the SB1 root, `/bin`
and `/dev` are mounted over it, the console reports at startup whether the
card is mounted. Without a card only `/bin` and `/dev` are visible and there
is no writable file system.

On targets with a card detect line the card can be removed and inserted
while the demo runs, the console reports each change. On removal the card
volume is unmounted and only `/bin` and `/dev` remain, files left open on
the card become invalid. On insertion the card is mounted again and its
content reappears, the shell keeps running. Targets without a card detect
line only check for the card at startup.

The shell searches `/bin` then `/usr/bin`, the other commands can be put in
`/usr/bin` on the card. With the card mounted on the build machine, this
builds and copies all the deployable commands:

```sh
make -C ../../../os/sb/apps -f common/stage.mk \
     STAGE_ROOT=/path/to/card/usr stage
```

## FreeRTOS sandbox behavior

At start the FreeRTOS client runs a self-test of the port for about 2.2
seconds, the LED is on during the test. After the test:

- LED blinking at 1 Hz: all checks passed.
- LED blinking at 5 Hz: at least one check failed.

Fatal conditions terminate the sandbox, the host reports the exit code and
restarts it, so the LED goes back to steady on while the self-test runs again:

- `0xA5nnnnnn`: `configASSERT()` failed, `nnnnnn` is the line number.
- `0xA6000000`: task stack overflow.
- `0xA7000000`: FreeRTOS heap allocation failure.

If the serial port is assigned, the FreeRTOS client prints a banner on it at
start and the self-test result at the end of the test, then it echoes back
the received data, a line feed is added after each carriage return. Receive
errors and receive buffer overflows are reported as `<errors 0xnn>`, using
the `SB_VUART_EV_xxx` error bits. Ctrl-D stops the FreeRTOS scheduler using
`vTaskEndScheduler()`, `main()` returns and the sandbox terminates with exit
code `0x00000000`, then the host restarts it. The port is handled by a mini
serial driver based on FreeRTOS stream buffers, see
`demos/various/SB-CLIENT-FREERTOS/source/vserial.c`.

## Build

From this directory:

```sh
make -j8
# Or select one target:
make -j8 -f make/stm32g474re_nucleo64.make
```

The default goal of each target makefile also builds the SB2 image, from
its own project, using the makefile matching the target's SB2 slot. The
host output is `build/<target>/ch.elf`, the SB2 image is the `sb.elf` file
under the client project's `build/<slot>/` directory. The sandbox project
always uses its own configuration and build directories, also when the
host ones are overridden on the command line.

The build also creates `build/<target>/demo.bin`, a single image with the
host from the flash base and the SB2 image at its slot base, the gap filled
with 0xFF. It is made with `objcopy` only, so it is created on any build
host.

The `/bin` image is generated in `source/bin_romfs.c` and `bin_romfs.h`,
shared by all targets. The `mkfs` target rebuilds the commands listed in
`ROMFS_APPS` in the target makefile and regenerates the image, run it after
changing the commands or the list, as a separate make invocation:

```sh
make -j8 mkfs
make -j8
```

The FPU is not used by default. `make USE_FPU=hard` builds the host with FPU
support and the SB2 image for the FPU, a host built with FPU support also
runs sandbox images not using it. Clean the host and the sandbox project
when changing this option.

The host is built with `-Og` and the kernel debug checks enabled.
`make BENCHMARK=yes` builds a release host for the sandbox benchmarks, with
`-O2` and the kernel state checker, checks and assertions disabled, under
`build/<target>-benchmark/`. The sandbox image is the same in both builds.

`make clean` cleans the host and the SB2 image, the `/bin` commands are
cleaned with `make -C ../../../os/sb/apps clean`. The SB2 image is shared
with RT-SB-SWITCHED-XSHELL-FREERTOS-MULTI, which builds the same slot, the
next build of either demo creates it again.

## Flashing and debugging

The simplest way to program the board is copying `build/<target>/demo.bin`
onto the ST-LINK USB drive: it programs the host and SB2 together, the
board restarts when the copy is complete. Programming only the host image
is not enough, the host stops at startup if SB2 is missing.

The launch configurations under `debug/` connect to an OpenOCD server
started separately on `localhost:3333`:

- `(<target>)(OpenOCD, Flash and Run)`: erases the SB2 slot, loads the SB2
  image and the host image, debugs the host.
- `(<target>)(OpenOCD, Just Run)`: debugs the host without loading.
- `(SB2)` variants: same, using the symbols of the FreeRTOS sandbox image,
  execution stops at the sandbox `main()`.

SB1 has no launch configurations: its shell and commands are loaded from
`/bin` at run time, there is no image to flash.

The SB2 image is located relative to the project location using
`${workspace_loc:/RT-SB-SWITCHED-RAMBOX-FREERTOS-MULTI}`, no paths need to
be edited. Build the target first, the configurations do not build the
sandbox project separately.

Without the IDE both images can be flashed using OpenOCD, for example on
the G474 target:

```sh
openocd -f board/st_nucleo_g4.cfg \
  -c "program build/stm32g474re_nucleo64/ch.elf verify" \
  -c "program ../../various/SB-CLIENT-FREERTOS/build/128k-08060000-16k-2001C000/sb.elf verify reset exit"
```

## STM32G474RE Nucleo-64

- Console (SB1 and host messages): ST-LINK virtual COM port, LPUART1 on
  PA2/PA3, 921600 baud, 8N1, for example `tio -b 921600 /dev/ttyACM0`.
  Disable local echo in the terminal emulator, the shell editor or the
  canonical TTY supplies echo. Full screen applications like `chedit`
  redraw the whole screen on each key, at 38400 baud a redraw takes about
  0.2s.
- Serial port (SB2): USART3 on PC10/PC11 (TX/RX, CN7 pins 1 and 2), 38400
  baud, 8N1. A separate USB-serial adapter is required.
- LED (SB2): the board's green LED on PA5.
- SD card (optional): a 3.3V SPI card module on SPI2, SCK on PB13, MISO on
  PB14, MOSI on PB15, CS on PB12, card detect on PB11 (high when a card is
  inserted), all on the CN10 connector. FAT or exFAT formatted.
- Memory map, see `ld/stm32g474re_nucleo64.ld`. The SRAM1, SRAM2 and CCM
  SRAM are used as one contiguous 128k block:

  | Region | Address      | Size  |
  |--------|--------------|-------|
  | Host   | `0x08000000` | 384k  |
  | SB2    | `0x08060000` | 128k  |
  | SB1    | `0x20000000` | 64k   |
  | Host   | `0x20010000` | 48k   |
  | SB2    | `0x2001C000` | 16k   |

  The host flash holds the host code and the `/bin` image. The SB1 region
  holds the shell, its environment and heap, and the command it loads.
- SB2 image:
  `demos/various/SB-CLIENT-FREERTOS/build/128k-08060000-16k-2001C000/sb.elf`

## Adding targets

Add `make/<target>.make` and a self-contained `cfg/<target>/` with the RT,
XHAL, MCU, sandbox, VIO, VFS and FatFS configurations plus `portab.c/h`.
Define the console SIO, its configuration and the LED port and pad in
`portab.h`, optionally the SB2 serial port SIO as `PORTAB_SIO_SB2` and the SD
card SPI driver as `PORTAB_MMC_SPI`, with its configurations and callbacks.
With an SD card, define the card detect line as `PORTAB_LINE_SDCD` and its
inserted level as `PORTAB_SDCD_INSERTED` to enable hot-plug.
Provide a linker script defining the host regions, the SB1 RAM region and the
SB2 regions, then select the SB2 image matching those regions in the target
makefile, with its flash base in `SB2_BASE` for `demo.bin`, and the `/bin`
commands fitting the host flash in `ROMFS_APPS`. Add a build configuration in
`.cproject` and the launch configurations under `debug/`. The top-level
Makefile discovers target `.make` files automatically.
