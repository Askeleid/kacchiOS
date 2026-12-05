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
- Build tools: MSYS2
- Emulator: QEMU
- Architecture: 32-bit x86
- Build environment: MSYS2 UCRT64
- Testing environment: QEMU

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
- Tested allocation, deallocation, alignment, and merging in QEMU.

### Stack Manager
- Created `stack.c` and `stack.h`.
- Implemented `stack_alloc()` and `stack_free()`.
- Both functions use the memory manager.
- Tested stack allocation and deallocation in QEMU.
- Process creation now uses separately allocated stacks.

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

**Current limitation:** The initial CPU context is constructed and tested, but real execution and repeated switching between process stacks have not yet been fully verified in QEMU.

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

**Current limitation:** The scheduler still needs to be tested with the real Assembly context switch and timer interrupt subsystem. The scheduler PR's merge and integration status should be confirmed separately.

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
- Current memory-manager tests pass.

### Build Configuration
- Updated the Makefile to use the correct compiler flags.
- Verified that the actual GCC commands contain the new flags.
- Added the Assembly context-switching object to the build.

### Process and Context-Switching Issues
- Fixed process-list test flow after discovering that the process-list test was being called twice.
- Investigated a kernel reset caused by compiler-generated SSE instructions and resolved it through compiler flags.
- Added deferred cleanup for a terminating process so its active stack is not freed before switching away from it.
- Reviewed the initial process stack layout and alignment.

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

### Still requiring integration or verification
- Running a newly created process on its allocated stack
- Repeated real context switches in QEMU
- Interrupt-state handling for newly started processes
- IDT setup
- PIC initialization and IRQ handling
- PIT timer initialization
- Timer ISR integration with `scheduler_tick()`
- End-to-end preemptive multitasking
- Final integration testing of process creation, scheduling, yielding, and termination

## 6. Next Steps

1. Confirm the scheduler PR's merge status and ensure the latest local fixes are included.
2. Coordinate with Member 3 on the interrupt subsystem and its readiness interface.
3. Implement and test IDT, PIC, and PIT initialization.
4. Connect the timer ISR to `scheduler_tick()` after PIC EOI.
5. Handle interrupt enabling for newly started processes once the interrupt subsystem is ready.
6. Test actual context switching between process stacks in QEMU.
7. Test process termination and deferred cleanup during real execution.
8. Verify timer-driven preemption and priority aging.
9. Perform end-to-end integration testing.

## 7. Testing

The kernel is tested using QEMU.

### Tests that have passed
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
- Starting a process through `context_switch()`
- Switching repeatedly between real process contexts
- Returning to the boot context after all processes terminate
- Timer interrupt-driven preemption
- Priority aging under actual timer ticks
