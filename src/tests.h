#ifndef TESTS_H
#define TESTS_H

#include "types.h"

/*
 * Run the Task 4 self-tests and print results to COM1.
 *
 * Must be called after memory_init(), process_init() and scheduler_init(),
 * before any processes are created and before interrupts are enabled. The
 * tests allocate and release everything they create, so the kernel can
 * continue its normal boot sequence afterwards.
 */
void tests_run_all(void);

#endif
