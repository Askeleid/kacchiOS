# kacchiOS - Project Progress

## 1. Project Overview

kacchiOS is a small operating system developed in C and Assembly.

The project is being built from scratch and tested using QEMU.

The main goals are:
- Memory management
- Process management
- CPU scheduling
- Context switching

## 2. Development Environment

- Language: C and Assembly
- Compiler: GCC
- Build tools: MSYS2
- Emulator: QEMU
- Architecture: 32-bit x86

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

Note: These functions reserve and release memory for stacks. Processes are not yet executing on these stacks.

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
- Tested process lookup and removal from the head, middle, and tail of the list.

## 4. Issues Faced and Solutions

### GCC Generated SSE Instructions
Problem:
- The kernel restarted when initializing local process structures with `{0}`.
- GCC generated SSE instructions such as `pxor` and `movups`.
- The kernel had not configured the required CPU state for SSE.
- Since there was no exception handler, the CPU eventually triple-faulted and reset.

Solution:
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
- All current tests pass.

### Build Configuration
- Updated the Makefile to use the correct compiler flags.
- Verified that the actual GCC commands contain the new flags.

## 5. Current Project Status

Completed:
- Kernel boot and basic output
- Serial driver
- Memory allocation and deallocation
- Stack allocation and deallocation
- Process Control Block
- Doubly linked process list

Not completed:
- Actual process creation
- Process termination
- Execution on separate process stacks
- CPU context switching
- Scheduler
- Timer interrupts
- Preemptive multitasking

## 6. Next Steps

1. Implement process creation.
2. Implement process termination and resource cleanup.
3. Understand CPU context and register saving.
4. Implement cooperative context switching.
5. Implement a basic scheduler.
6. Explore timer interrupts and preemptive scheduling.

## 7. Testing

The kernel is tested using QEMU.

Current successful tests include:
- Memory allocation and deallocation
- Memory alignment
- Memory block merging
- Invalid pointer handling
- Double-free protection
- Stack allocation and deallocation
- Process lookup
- Process list insertion and removal

