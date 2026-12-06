#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "types.h"
#include "process.h"

#define PRIORITY_MAX      3      /* higher number = higher priority */
#define PRIORITY_DEFAULT  1
#define DEFAULT_QUANTUM   5      /* timer ticks per turn */
#define AGING_THRESHOLD   20     /* ticks waiting before a priority boost */

/* Maximum number of processes the scheduler can track at once. */
#ifndef SCHED_MAX_PROCESSES
#define SCHED_MAX_PROCESSES 32
#endif

/* Reset the scheduler. Call once at boot, after process_init(). */
void       scheduler_init(void);

/*
 * Register a READY process with the scheduler.
 * Returns 0 on success, -1 if the process cannot be accepted (NULL,
 * already terminated, already registered, or the table is full).
 * process_create() uses the return value to roll back on failure.
 */
int        scheduler_add(process_t *p, uint8_t priority);

/*
 * Forget a process. Must be called BEFORE its PCB is freed so the
 * scheduler never keeps a pointer to freed memory. No-op if p is not
 * registered.
 */
void       scheduler_remove(process_t *p);

/* Pick the next process (highest priority, round robin among equals).
 * Does not switch. Returns NULL when nothing is runnable. */
process_t *schedule(void);

/* Switch to the process chosen by schedule(). Returns when this
 * context is resumed. Does nothing if nothing else is runnable. */
void       yield(void);

/* Call from the timer ISR AFTER the PIC end-of-interrupt. Handles priority
 * aging and quantum expiry (preempting via yield()). */
void       scheduler_tick(void);

/* Set the time quantum in ticks. 0 is ignored. */
void       scheduler_set_quantum(uint32_t ticks);

/* The process currently running under the scheduler, or NULL when the
 * kernel's own boot context is running. */
process_t *scheduler_current(void);

/* Number of registered processes. */
uint32_t   scheduler_count(void);

/*
 * Read-only priority inspection, used by the `ps` shell command.
 * Returns 0 on success and writes the registered base/effective priorities
 * when the matching output pointer is non-NULL. Returns -1 when p is not
 * registered. Does not modify scheduler state.
 */
int        scheduler_get_priority(process_t *p, uint8_t *base, uint8_t *effective);

/*
 * Leave the running process for good. Used by process_terminate() when the
 * process being terminated is the one executing. Removes it from the
 * scheduler, switches to the next runnable process (or back to the kernel
 * boot context if none), and never returns to the caller.
 *
 * dead->context is only used as a scratch slot for the switch, so the PCB
 * and stack of `dead` must stay allocated until the switch is complete;
 * process_reap() frees them afterwards.
 */
void       scheduler_exit_current(process_t *dead);

#endif