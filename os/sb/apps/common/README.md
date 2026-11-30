# Sandbox command applications

The applications under `os/sb/apps` are small user-space commands for the
ChibiOS sandbox environment. They are distinct from the complete sandbox
firmware examples under `demos/various/SB-CLIENT-*`.

The maintained command set currently includes:

- `cat`, `chedit`, `cmp`, `cp`, `head`, `hexdump`, `ls`, `stat`, and `wc`
  for files.
- `sleep` and `systime` for sandbox timing.
- `msh` as the minimal command loader and interactive shell.
- `sbsh` as the enhanced shell with scripts, quoting, redirection, and
  serialized pipelines.
- `hello` and `crash` for demonstrations: `hello` prints its arguments,
  `crash [null|sys|undef]` faults on purpose, through a NULL pointer, a
  write to an NVIC register or an undefined instruction, terminating its
  sandbox.

## Text and terminal output

Commands emit LF (`\n`) line endings on stdout and stderr, including when
redirected to files or plain streams. On a serial console, the TTY supplies
CRLF translation through `OPOST | ONLCR`; a plain serial stream requires
equivalent terminal-side handling. Applications do not select output line
endings based on `isatty()`.

Commands that copy file or standard-input data, such as `cat`, `cp`, and
`head`, preserve the payload bytes. CRLF input handling is unchanged.
Explicit cursor-control CR characters in the shell editors and CRLF screen
positioning in `chedit`'s raw-mode renderer are not text line endings and
remain unchanged. Raw-mode applications must arrange their required terminal
settings separately.

Interactive `msh` and `sbsh` save terminal attributes before each prompt,
disable canonical input and echo while their own line editors run, and restore
the saved attributes before executing commands or leaving the reader. They
preserve output processing, signals and flow control, and do not flush queued
input. Commands inherit the pre-editing mode (normally canonical), not forced
defaults; changes made by commands persist. Plain streams require no termios
operations. Shell input uses a fixed command buffer, not canonical records.
At the prompt Ctrl-D exits an empty line; it does not submit a nonempty line.
Inside commands with canonical input, Ctrl-D retains the TTY's EOF semantics.

## Command execution model

A relocatable command is linked at address zero using `ram_sandbox.ld`. The
sandbox ELF loader relocates it into the memory supplied by its caller. The
startup code passes `argc`, `argv`, and `envp` to:

```c
int main(int argc, char *argv[], char *envp[]);
```

`msh` and `sbsh` load external commands into unused memory and call them
through the support code in `elfexec/`. The loaded command remains in the same
sandbox: it shares the sandbox VFS root, descriptors, current directory, and
environment. It is not a separately isolated process.

`sbsh` keeps parsing and glob expansion in fixed-size storage. Glob matches
are copied into a bounded scratch arena directly below the loaded command,
without advancing the shell heap break. This avoids accumulating heap
fragmentation or permanently reducing the space available to later commands.

## `msh` arguments

`msh` splits a command line at spaces and tabs; an argument starting with a
double quote extends to the next double quote, which is removed. Unquoted
arguments not starting with `-` are expanded when the last element of their
path contains `*` or `?`: the matches are sorted bytewise and a pattern
without matches is passed unchanged. Quoted arguments are never expanded.
`msh` has no single quotes, escapes, redirections or pipelines, `sbsh`
provides them.

## `sbsh` syntax

`sbsh` can run interactively, execute one command list, or read a script:

```sh
sbsh
sbsh -c 'echo hello >message'
sbsh startup.sbsh
```

Scripts execute one bounded line at a time and accept LF or CRLF endings.
Commands on a line can be separated with `;`. Single quotes, double quotes,
backslash escapes, comments beginning at a token boundary, `<`, `>`, `>>`,
and `|` are supported.

Until separately spawned sandbox processes and real pipes are available,
`sbsh` implements `|` by running each stage sequentially through temporary
files. A pipeline is therefore non-streaming and should be kept small.
Temporary files are created with exclusive access under `$TMPDIR` (or `/tmp`)
and removed as each stage completes. Stateful builtins such as `cd` and
`exit` are rejected in pipelines.

Commands use the newlib adapters from `os/sb/user` for the supported POSIX
operations. Host-side POSIX calls are currently synchronous, so a blocking
VFS operation blocks the whole sandbox.

## `ls` and `stat` output

`ls [-adFlrsSt] [--] [path]...` sorts names bytewise; `-t` sorts newest
first, `-S` largest first and `-r` reverses the order. File operands are
listed first, then each directory, with headers when there are several
operands. `-l` prints the type and permissions, the link count, the size,
the modification time and the name; `-s` prints the allocated size in KiB;
directory listings with `-l` or `-s` start with their `total`. `-F` marks
directories with `/`, FIFOs with `|` and executable files with `*`. A failed
operand or entry makes the exit status 1, an invalid option 2.

`stat path...` prints the path, the type, the mode with its permission
string, the link count, the size, the allocated 512-byte blocks, the
preferred I/O block size and the modification time.

Times are UTC, as stored by the VFS. The VFS has no owners or groups and
reports zero for the information a file system does not provide: a zero
modification time is printed as `-` (ROMFS, LittleFS and devices store no
time).

## Shared make fragments

- `make/app-arm.mk`: common ARMv7-M sandbox application build.
- `make/app-posix-x86.mk`: native 32-bit POSIX build used for command testing.
- `make/cmdutil.mk`: common error, numeric parsing, and reliable-write helpers.
- `make/elfexec.mk`: adds the relocatable ELF call/return support.
- `make/multi.mk`: front-end for application directories with multiple build
  profiles under `make/`.
- `manifest.mk`: deployable command images and their sandbox paths.
- `stage.mk`: builds and copies the manifest into a sandbox VFS root.

## Aggregate builds

Run the top-level makefile from `os/sb/apps`:

```sh
make            # Build both target families.
make sb         # Copy relocatable sandbox images to build/sb.
make posix      # Copy native test programs to build/posix.
make check      # Build and run the native behavioral tests.
make clean      # Clean applications and remove the aggregate build directory.
```

The `msh` application is sandbox-only and is not part of the POSIX target.
`sbsh` has a native profile for parser and executor tests; native external
commands are spawned only by that test build.
Each application keeps its object and dependency trees locally under its own
`build/` and `.dep/` directories. The aggregate `build/sb` and `build/posix`
directories contain only the final executables for easy deployment.

Each target makefile defines its identity and profile before including a
shared fragment. The ARM fragment accepts these application variables:

- `PROJECT`, `CHIBIOS`, `CONFDIR`, `BUILDDIR`, and `DEPDIR`.
- `SBAPP_OPT`, `SBAPP_LDOPT`, and `SBAPP_LDSCRIPT`.
- `SBAPP_PROCESS_STACKSIZE` and `SBAPP_EXCEPTIONS_STACKSIZE`.
- `SBAPP_CSRC`, `SBAPP_CPPSRC`, `SBAPP_ASMSRC`, and `SBAPP_ASMXSRC`.
- `SBAPP_UDEFS`, `SBAPP_UADEFS`, `SBAPP_UINCDIR`, `SBAPP_ULIBDIR`, and
  `SBAPP_ULIBS`.

Normal make command-line overrides such as `USE_OPT=...` and
`BUILDDIR=...` remain supported.

## Adding a command

1. Add a directory containing `main.c`.
2. Add `make/<command>-rambox-deploy.make` based on an existing command.
3. Include `../common/make/app-arm.mk` from the target makefile.
4. Include `../common/make/multi.mk` from the application `Makefile`.
5. Add the deployable image and destination to `manifest.mk`.
6. Add a native POSIX profile when the command does not require sandbox-only
   APIs.

Native profiles can set `SBAPP_TESTS` to a list of shell tests. Each test
receives the built executable path:

```sh
make -f make/ls-posix-x86-debug.make check
```

Relocatable commands installed for `msh` use the `.elf` suffix. The default
shell path is `/bin`.

From `os/sb/apps`, build and stage the maintained command set with:

```sh
make stage STAGE_ROOT=/path/to/sandbox-root
```

`STAGE_ROOT` is mandatory; the staging makefile never defaults to the host
root directory. Direct use of `common/stage.mk` remains supported.
