# 🍚 kacchiOS

A minimal 32-bit x86 bare-metal operating system for learning OS fundamentals.

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-x86-lightgrey.svg)]()

## 📖 Overview

kacchiOS boots through GRUB/QEMU, initializes a small kernel heap and process
manager, runs a priority round-robin scheduler driven by the PIT, and exposes a
serial console. It is intentionally small and heavily commented so each
subsystem can be studied on its own.

### Implemented components

| Component | Files | Responsibility |
|-----------|-------|----------------|
| Boot / Multiboot | `boot.S`, `link.ld` | Multiboot header, 16 KB kernel stack, flat GDT, BSS clear, `kmain()` entry |
| Kernel / console loop | `kernel.c` | Subsystem init, boot-time tests, `yield()` dispatch, line editing and command dispatch |
| Serial driver | `serial.c`, `serial.h` | COM1 (16550) setup, polled `serial_putc`/`serial_puts`/`serial_getc` |
| String utilities | `string.c`, `string.h` | `strlen`, `strcmp`, `strcpy`, `memset` |
| Memory manager | `memory.c`, `memory.h` | 64 KB static pool, first-fit `kmalloc`, `kfree`, block split and coalesce |
| Stack manager | `stack.c`, `stack.h` | `stack_alloc`/`stack_free` on top of the kernel heap |
| Process manager | `process.c`, `process.h` | PCBs, doubly linked process list, PIDs, create/terminate, deferred reaping, bootstrap entry |
| Context switch | `context.S` | Saves/restores callee-saved registers and ESP; `ret` into the next context |
| Scheduler | `scheduler.c`, `scheduler.h` | Priority round-robin, per-process quantum, priority aging, registration/removal, priority getter for inspection |
| Interrupts / PIC | `interrupt.c`, `interrupt.h`, `interrupt_stubs.S` | 256-entry IDT, PIC remap/mask, IRQ0 stub, interrupt readiness handoff |
| Timer | `timer.c`, `timer.h` | PIT channel 0 at 100 Hz, tick counter, EOI then `scheduler_tick()` |
| Shell commands | `shell.c`, `shell.h` | `help`, `ps`, `ticks` built on public APIs only |
| Self-tests | `tests.c`, `tests.h` | Boot-time memory, stack, process and scheduler checks |

## 🚀 Quick start

Clone the repository:

```bash
git clone https://github.com/Askeleid/kacchiOS.git
cd kacchiOS
```

### Prerequisites

Windows (the setup used for this repository):

- MinGW.org GCC with `gcc`, `ld`, `objcopy` and `mingw32-make` on `PATH`
- QEMU for Windows (`qemu-system-i386.exe`), e.g. installed under `D:\QEMU`

Linux/macOS equivalents:

```bash
# Ubuntu/Debian
sudo apt-get install build-essential gcc-multilib qemu-system-x86

# Arch Linux
sudo pacman -S base-devel gcc-multilib qemu

# macOS (cross compiler)
brew install qemu i686-elf-gcc
```

### Build

```bash
# Windows
mingw32-make -B        # clean rebuild of kernel.elf

# Linux/macOS (GNU make)
make clean && make
```

The build compiles 32-bit freestanding C objects, links them as a PE image
with `link.ld`, then converts the result to `kernel.elf` with `objcopy`. The
Multiboot header is placed in the first 8 KiB of the image.

Compiler flags deliberately disable SSE/MMX and stack protection because the
kernel does not set up the CPU state those features require.

### Run in QEMU

```bash
# From the repository root (after a successful build)
make run
# equivalent to:
qemu-system-i386 -kernel kernel.elf -m 64M -serial stdio -display none
```

` -serial stdio` connects COM1 to your terminal; the OS has no VGA text output.

To capture interrupt delivery for debugging:

```bash
qemu-system-i386 -kernel kernel.elf -m 64M -serial stdio -display none \
  -d int -D qemu-int.log 2> serial.log
```

### Makefile targets

| Command | Description |
|---------|-------------|
| `make` / `make all` | Build `kernel.elf` |
| `make run` | Build and boot in QEMU with serial output on stdio |
| `make clean` | Remove objects and generated images |

## ⌨️ Shell commands

At the `kacchiOS>` prompt:

| Command | Output |
|---------|--------|
| `help` | List available commands |
| `ps` | Table of live processes: PID, state, base/effective priority, current-process marker |
| `ticks` | Current PIT tick count |
| anything else | Echoed back as `You typed: ...` |

`ps` uses only public APIs: it enumerates PIDs with `process_get()` (there is
no list-iterator API yet) and reads priority with `scheduler_get_priority()`.
PIDs that belonged to terminated processes are skipped, so the table can show
gaps. Backspace erases the last typed character; Enter submits the line.

## 🧪 Testing

Boot-time self-tests print to COM1 before the shell starts. They are invoked
from `kmain()` immediately after `memory_init()`, `process_init()` and
`scheduler_init()`, while interrupts are still disabled, and they run in this
order:

1. **Memory manager** — zero/oversized rejection, alignment, disjoint blocks,
   independent contents, split/reuse after free, double-free and bogus-pointer
   safety, pool exhaustion, and coalescing.
2. **Stack manager** — zero-size rejection, distinct/aligned stacks, full-range
   writability, and reuse after free.
3. **Process manager and scheduler** — PID uniqueness, initial `READY` state,
   separate stacks and contexts, entry-point storage, `process_get()` lookup,
   registration count, NULL-entry rejection, duplicate/terminated registration
   rejection, priority getter, aging boost and its cap, `schedule()` selection,
   termination cleanup, and PID/memory reuse.

Every allocation and process created by the tests is released again. The suite
resets the PID counter and scheduler cursor at the end so the existing
boot-time tests in `kernel.c` still observe PIDs 1 and 2.

### Verification status

| Area | Status | Evidence |
|------|--------|----------|
| Build | ✅ Verified | `mingw32-make -B` completes with no warnings or errors |
| Self-tests (logic) | ✅ Verified | All 45 checks pass in a host harness that stubs serial I/O and uses `SCHED_HOST_TEST` |
| Shell command dispatch | ✅ Verified | `help`, `ps`, `ticks` and unknown-input handling exercised in the same harness |
| QEMU boot / serial output | ⏳ Not re-run here | No `qemu-system-i386.exe` was available in this environment |
| Repeated timer preemption and context switches | ⏳ Not verified | Needs a controlled QEMU run |
| Priority aging under real IRQs | ⏳ Not verified | Aging is verified with direct `scheduler_tick()` calls, not timer IRQs |
| Termination/reaping while a process is running | ⏳ Not verified | Needs a controlled QEMU run |

Implemented means the code path exists; verified means a test or run actually
exercised it. The table above intentionally separates the two.

### Reporting bugs

If a test exposes a problem in another subsystem, report it rather than
editing that subsystem's source. New tests and shell features live in
`tests.c` and `shell.c`; the scheduler priority getter is the only addition to
an existing subsystem and is read-only.

## 📁 Project structure

```
kacchiOS/
├── boot.S               # Multiboot header, GDT, stack, BSS setup
├── context.S            # context_switch() assembly
├── interrupt_stubs.S    # ISR/IRQ stubs
├── kernel.c             # kmain(), boot tests, console loop
├── kernel.elf           # Generated bootable image (build artifact)
├── link.ld              # Linker script
├── Makefile             # Build and run targets
├── types.h / io.h       # Types and port I/O helpers
├── serial.c / .h        # COM1 driver
├── string.c / .h        # String/memory helpers
├── memory.c / .h        # Kernel heap
├── stack.c / .h         # Stack allocation
├── process.c / .h       # PCBs, process list, lifecycle
├── scheduler.c / .h     # Priority round-robin scheduler
├── interrupt.c / .h     # IDT, PIC, interrupt helpers
├── timer.c / .h         # PIT and tick handling
├── shell.c / .h         # Console commands
├── tests.c / .h         # Task 4 self-tests
├── Project progress.md  # Team progress and verification notes
└── Readme.md            # This file
```

## 📚 Learning resources

- [XINU OS](https://xinu.cs.purdue.edu/) — educational OS similar to kacchiOS
- [OSDev Wiki](https://wiki.osdev.org/) — comprehensive OS development guide
- [The Little OS Book](https://littleosbook.github.io/) — practical OS development
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/) — OS concepts textbook

## 🤝 Contributing

1. Keep code simple and educational; comment non-obvious logic.
2. Follow the existing style (4-space indent, public APIs over internals).
3. Build with `mingw32-make -B` and, when QEMU is available, boot-test changes.
4. Keep commits focused; do not merge your own pull request.

## 📄 License

MIT — see [LICENSE](LICENSE).
