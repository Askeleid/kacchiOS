# kacchiOS - Project Progress

## 1. Project Overview

kacchiOS is a small operating system developed in C and Assembly.

The project is being built from scratch and tested using QEMU.

The main goals are:
- Memory management
- Process management
- CPU scheduling
- Context switching
- Timer interrupts and preemptive multitasking

## 2. Development Environment

- Language: C and Assembly
- Compiler: GCC
- Build tools: GNU make (`mingw32-make` in the reported Windows setup)
- Emulator: QEMU, installed at `D:\QEMU`
- Architecture: 32-bit x86
- Compiler used for the latest reported build: MinGW.org GCC 6.3.0

## 3. Completed Work

### Bootloader and Kernel Setup

- Created the Multiboot header.
- Added the kernel entry point in `boot.S`.
- Set up a 16 KB kernel stack.
- Added BSS initialization.
- Created the main kernel function in `kernel.c`.
- Added a basic serial interface for kernel output.
- Created a simple command prompt.

### Serial Driver

- Created `serial.c` and `serial.h`.
- Initialized the COM1 serial port.
- Added functions for printing text and reading input.

### Memory Manager

- Created `memory.c` and `memory.h`.
- Added a fixed 64 KB memory pool.
- Implemented `kmalloc()` for memory allocation.
- Implemented `kfree()` for memory deallocation.
- Added memory block splitting.
- Added memory block merging (coalescing).
- Added basic protection against invalid pointers and double freeing.
- Previously tested allocation, deallocation, alignment, and merging in QEMU.

### Stack Manager

- Created `stack.c` and `stack.h`.
- Implemented `stack_alloc()` and `stack_free()`.
- Both functions use the memory manager.
- Previously tested stack allocation and deallocation in QEMU.
- Process creation uses separately allocated stacks.

### Process Manager

- Created `process.c` and `process.h`.
- Defined the Process Control Block (PCB).
- Added process states:
  - READY
  - CURRENT
  - TERMINATED
- Implemented a doubly linked list for storing processes.
- Implemented:
  - `process_init()`
  - `process_insert()`
  - `process_remove()`
  - `process_get()`
  - `process_is_empty()`
- Implemented `process_create()`:
  - Allocates a PCB and a separate stack.
  - Assigns a PID.
  - Sets the initial process state and entry point.
  - Initializes the process's initial CPU context.
  - Inserts the process into the process list.
  - Registers the process with the scheduler.
- Implemented `process_terminate()`:
  - Removes the process from the scheduler and process list.
  - Releases resources for processes that are not currently running.
  - Defers cleanup when the currently running process terminates, avoiding freeing its active stack.
- Added `process_reap()` for deferred cleanup.
- Added `process_bootstrap()` as the entry point for newly created processes.
- Tested process lookup and removal from the head, middle, and tail of the list.
- Tested process allocation, PID assignment, initial state, separate stack allocation, entry-point assignment, process-list insertion, initial CPU context construction, and termination cleanup.

### CPU Context and Context Switching

- Defined `cpu_context_t` to store the saved stack pointer.
- Created `context.S`.
- Implemented `context_switch()` in Assembly:
  - Saves the current process's callee-saved registers.
  - Saves the current stack pointer.
  - Restores the next process's stack pointer and registers.
  - Transfers execution using `ret`.
- Added initial stack construction for newly created processes.
- Adjusted the initial stack alignment for the expected 32-bit GCC calling convention.
- Added `context.o` to the kernel build.

**Current limitation:** QEMU output showed both task messages, so process code ran. Repeated context switches and returning to the boot context have not been checked separately.

### Scheduler

- Added the scheduler implementation through PR #4.
- Implemented priority-based Round Robin scheduling.
- Added configurable time quantum.
- Added priority aging to reduce starvation.
- Added scheduler operations for registering and removing processes.
- Added scheduler state inspection functions.
- Integrated process creation and termination with scheduler registration and removal.
- Added `scheduler_tick()` as the timer-driven scheduling entry point.
- Reviewed and updated scheduler registration/removal synchronization so entries are initialized before being published.

**Current limitation:** Timer IRQs and task messages were observed in QEMU. A controlled check of repeated preemption, scheduling behavior, and priority aging is still needed.

## 4. Issues Faced and Solutions

### GCC Generated SSE Instructions

**Problem:**
- The kernel restarted when initializing local process structures with `{0}`.
- GCC generated SSE instructions such as `pxor` and `movups`.
- The kernel had not configured the required CPU state for SSE.
- Since there was no exception handler, the CPU eventually triple-faulted and reset.

**Solution:**
- Updated the compiler flags to prevent SSE and MMX instruction generation.
- Added:
  - `-mno-sse`
  - `-mno-sse2`
  - `-mno-mmx`
  - `-msoft-float`
- Rebuilt the kernel and tested it in QEMU.
- Structure initialization with `{0}` now works.

### Memory Manager Issues

- Fixed the return type of `memory_init()`.
- Added memory block splitting and merging.
- Added basic checks for invalid pointers and double freeing.
- Previously recorded memory-manager tests pass.

### Build Configuration

- Updated the Makefile to use the correct compiler flags.
- Verified that the actual GCC commands contain the new flags.
- Added the Assembly context-switching object to the build.

### Process and Context-Switching Issues

- Fixed process-list test flow after discovering that the process-list test was being called twice.
- Investigated a kernel reset caused by compiler-generated SSE instructions and resolved it through compiler flags.
- Added deferred cleanup for a terminating process so its active stack is not freed before switching away from it.
- Reviewed the initial process stack layout and alignment.

### IDT Descriptor Layout

- On the first QEMU run, the log showed one timer IRQ followed by a general protection fault and double fault.
- The IDTR descriptor did not have the required six-byte layout, so the CPU loaded an incorrect IDT base.
- Changed the IDTR to use three 16-bit fields and added a compile-time size check.
- Rebuilt and ran QEMU again. The latest interrupt log had no matches for `check_exception` or `triple fault`.

## 5. Current Project Status

### Implemented

- Kernel boot and basic output
- Serial driver
- Memory allocation and deallocation
- Stack allocation and deallocation
- Process Control Block
- Doubly linked process list
- Process creation and initial context construction
- Process termination and deferred resource cleanup
- Assembly context-switching routine
- Priority-based Round Robin scheduler implementation
- Configurable scheduling quantum
- Priority aging
- Process-manager and scheduler integration
- IDT setup and IRQ0 interrupt stub
- PIC remapping and IRQ0 unmasking
- PIT configured for 100 Hz
- Timer tick counter and scheduler callback

### Still requiring verification

- Repeated timer-driven preemption and context switches in a controlled run
- Process termination and deferred cleanup during real execution
- Priority aging under timer ticks
- Multiboot header location in the latest rebuilt image

## 6. Next Steps

1. Check repeated timer-driven switches and preemption.
2. Test process termination and deferred cleanup during execution.
3. Test priority aging under timer ticks.
4. Recheck the ELF32 file and confirm the Multiboot header is within the first 8 KiB.
5. Record actual results here after each check.

## 7. Testing

The current Task 3 working copy was built and run in QEMU.

### Latest reported checks

- `mingw32-make -B` completed successfully with MinGW.org GCC 6.3.0.
- QEMU booted the kernel, the process tests passed, task messages appeared, and the `kacchiOS>` prompt was reached.
- QEMU interrupt logging recorded 3,592 deliveries of timer vector `0x20`.
- Searching the log for `check_exception` or `triple fault` returned 0 matches.
- The run confirms repeated timer IRQ delivery. Repeated preemption, process cleanup during execution, and priority aging still need separate verification.

### Previously recorded tests

These results were recorded earlier and were not all repeated during the latest QEMU run:

- Memory allocation and deallocation
- Memory alignment
- Memory block splitting and merging
- Invalid pointer handling
- Double-free protection
- Stack allocation and deallocation
- Process lookup
- Process-list insertion and removal
- Process allocation and PID assignment
- Initial process state
- Separate process stack allocation
- Entry-point assignment
- Process-list insertion during process creation
- NULL entry-point rejection
- Initial CPU context construction
- Process removal during termination
- Memory reuse after process termination

### Not yet verified end to end

- Repeated switching between real process contexts
- Returning to the boot context after all processes terminate
- Timer-driven preemption under a controlled test
- Priority aging under actual timer ticks
- Process termination and deferred cleanup while processes are running

## 8. Task 3 Interrupt and Timer Integration (December 5, 2026)

- Added a 256-entry IDT with 32-bit interrupt gates, remapped and masked the legacy PIC, and installed an IRQ0 stub.
- Added flat kernel GDT descriptors in `boot.S` for the IDT code/data selectors `0x08` and `0x10`.
- Configured PIT channel 0 for 100 Hz, added a tick counter, and unmasked IRQ0.
- Added `interrupts_ready()`, which reports ready after IDT/PIC and PIT setup. Initialization leaves CPU interrupts disabled.
- The timer handler increments the tick count, sends the PIC EOI, and calls `scheduler_tick()`.
- Updated `process_bootstrap()` to enable interrupts only when `interrupts_ready()` is true.
- Updated `kmain()` to initialize interrupts and the timer, dispatch READY processes with `yield()`, and provide the `ticks` command.
- Corrected the IDTR layout using three 16-bit fields and a compile-time six-byte size check.
- Built the current working copy successfully with `mingw32-make -B`.
- In QEMU, the process tests passed, task messages appeared, and the kernel reached the `kacchiOS>` prompt.
- The QEMU interrupt log recorded 3,592 timer vector `0x20` deliveries and had no matches for `check_exception` or `triple fault`.
- A previous build of this working copy was checked as ELF32 with the Multiboot magic at byte 5452, within the first 8 KiB. That check was before the final IDTR rebuild, so it should be repeated.
- Repeated preemption, process cleanup during execution, and priority aging still need verification.

## 9. Task 4: Testing, Process Inspection and Documentation (December 5, 2026)

### Implemented

- Added `shell.c`/`shell.h` with `help`, `ps` and `ticks` commands. Command dispatch in `kernel.c` now calls `shell_execute()`; unrecognized input is still echoed.
- `ps` shows PID, process state, base/effective priority and a current-process marker. It uses `process_get()` to enumerate PIDs (no list-iterator API exists) and the new read-only `scheduler_get_priority()` getter. Scheduler/process internals are not accessed directly.
- Added `scheduler_get_priority(process_t *, uint8_t *base, uint8_t *effective)` to `scheduler.h`/`scheduler.c` after coordinating with the team. It is a read-only snapshot and returns -1 for unregistered processes.
- Added `tests.c`/`tests.h` with 44 self-checks covering memory allocation/alignment/splitting/coalescing/double-free, stack allocation and reuse, process creation/PIDs/states/contexts/entry points, scheduler registration rules, priority aging, `schedule()`, termination cleanup and PID reuse.
- Tests run from `kmain()` right after subsystem init and before interrupts are enabled. They release every allocation and process they create, then reset the PID counter and scheduler cursor so the existing `kernel.c` tests still see PIDs 1 and 2.
- Rewrote `Readme.md` with the current structure, component responsibilities, build/QEMU instructions, shell commands and an explicit implemented-vs-verified status table.
- Added `shell.o` and `tests.o` to the Makefile.

### Verified

- `mingw32-make -B` builds `kernel.elf` with no compiler warnings.
- All 44 self-checks pass in a host harness that stubs serial output and compiles the scheduler with `SCHED_HOST_TEST`.
- `ps` formatting was exercised with two live processes, including aged priority values.
- `help`, `ps`, `ticks` and unknown-input dispatch were exercised in the same harness.

### Not verified / follow-up

- No QEMU binary was available in this environment, so boot/serial output and timer-driven preemption were not re-run for this change.
- Priority aging was verified via direct `scheduler_tick()` calls, not real IRQ0 delivery.
- Termination/reaping while a process is actually running still needs a controlled QEMU run.
- No bugs in other subsystems were found by these tests. Requested API for future work: a process-list iterator so `ps` can avoid scanning the PID space.