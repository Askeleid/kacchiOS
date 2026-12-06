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

Windows (verified environment):

- MSYS2 UCRT64 environment
- GCC, GNU binutils (`ld`, `as`, `objcopy`) and GNU Make
- QEMU (`qemu-system-i386`)

Ensure the MSYS2 UCRT64 `bin` directory is available on PATH.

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
| Build | ✅ Verified | Clean build using MSYS2 UCRT64 GCC and GNU binutils |
| Self-tests | ✅ Verified | All Task 4 self-tests pass during kernel boot |
| Memory manager | ✅ Verified | Allocation, alignment, reuse, exhaustion and coalescing checks pass |
| Stack manager | ✅ Verified | Allocation, separation, alignment, writability and reuse checks pass |
| Process manager and scheduler | ✅ Verified | Creation, PID assignment, registration, priority aging, scheduling and termination checks pass |
| QEMU boot | ✅ Verified | Kernel boots successfully in QEMU 11.1.3 |
| Serial console | ✅ Verified | Boot output and interactive shell available through COM1 |
| Timer initialization | ✅ Verified | IDT, PIC and 100 Hz PIT initialize successfully |
| Repeated timer preemption and context switches | ⏳ Not fully verified | Requires a controlled runtime test |
| Priority aging under real IRQs | ⏳ Not fully verified | Aging is covered by direct scheduler tests |
| Termination/reaping while a process is running | ⏳ Not fully verified | Requires a dedicated runtime test |

Implemented means the code path exists; verified means a test or run actually exercised it.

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
├── tools/               # Submission packaging helper
├── docs/                # Checklist and report PDFs
├── video/               # Demo_Video.mp4 (QEMU session capture)
├── Project progress.md  # Team progress and verification notes
└── Readme.md            # This file
```

## 📦 Submission package

Run from the repository root to assemble the course submission archive:

```bash
python tools/package_submission.py
```

This creates `Series_XX_Section_X_Group_XX_kacchiOS.zip` with the required
layout: `src/` (sources and `Makefile`), `docs/` (checklist, project report,
individual contribution), `video/Demo_Video.mp4`, and `README.md`.

Replace the `XX` placeholders in the filename with your actual series,
section and group values before uploading to Google Drive. The demo video was
rendered from a real QEMU serial capture of the boot-time self-tests and the
`help`, `ps` and `ticks` commands.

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
