#include "process.h"
#include "memory.h"
#include "stack.h"
#include "scheduler.h"
#include "interrupt.h"

static process_t *process_head = NULL;
static process_t *process_tail = NULL;

static uint32_t next_pid = 0;

/* A process that terminated itself while running. Its stack is still in use
 * until the switch away completes, so it is freed later by process_reap(). */
static process_t *zombie = NULL;

/**
 * Initialize the process manager.
 */
void process_init(void) {
    process_head = NULL;
    process_tail = NULL;
    next_pid = 1;
    zombie = NULL;
}

/**
 * Insert a process at the end of the process list.
 * @param process Pointer to the process PCB.
 */
void process_insert(process_t *process) {
    if (process == NULL)
        return;

    process->next = NULL;
    process->prev = process_tail;

    if (process_tail != NULL) {
        process_tail->next = process;
    } else {
        process_head = process;
    }

    process_tail = process;
}

/**
 * Remove a process from the process list.
 * @param process Pointer to the process PCB to remove.
 */
void process_remove(process_t *process) {
    if (process == NULL)
        return;

    if (process->prev != NULL) {
        process->prev->next = process->next;
    } else {
        process_head = process->next;
    }

    if (process->next != NULL) {
        process->next->prev = process->prev;
    } else {
        process_tail = process->prev;
    }

    process->prev = NULL;
    process->next = NULL;
}

/**
 * Find a process by its PID.
 * @param pid Process ID to search for.
 * @return Pointer to the matching PCB, or NULL if not found.
 */
process_t *process_get(uint32_t pid) {
    process_t *current = process_head;

    while (current != NULL) {
        if (current->pid == pid)
            return current;

        current = current->next;
    }

    return NULL;
}

static void process_halt(void) {
    while (1) {
        __asm__ volatile ("cli; hlt");
    }
}

void process_reap(void) {
    if (zombie != NULL && zombie != scheduler_current()) {
        process_t *dead = zombie;
        zombie = NULL;
        stack_free(dead->stack);
        kfree(dead);
    }
}

void process_bootstrap(void (*entry_point)(void)) {
    process_reap();             /* free a predecessor that exited into us */
    if (interrupts_ready())
        interrupts_enable();
    entry_point();

    /* The entry function returned: terminate this process instead of
     * halting the whole machine. */
    process_t *self = scheduler_current();
    if (self != NULL)
        process_terminate(self);    /* does not return */
    process_halt();
}

static void process_context_init(process_t *process) {
    uint32_t *raw_top;
    uint32_t *stack_top;
    uint32_t *stack;

    raw_top = (uint32_t *)((uint8_t *)process->stack + DEFAULT_STACK_SIZE);

    /* Align the initial stack so process_bootstrap enters with ESP % 16 == 12. */
    uint32_t aligned_top = ((uint32_t)raw_top - 4u) & ~0xFu;
    stack_top = (uint32_t *)(aligned_top + 4u);

    stack = stack_top;

    *(--stack) = (uint32_t)process->entry_point;
    *(--stack) = (uint32_t)process_halt;
    *(--stack) = (uint32_t)process_bootstrap;

    *(--stack) = 0; /* EBP */
    *(--stack) = 0; /* EBX */
    *(--stack) = 0; /* ESI */
    *(--stack) = 0; /* EDI */

    process->context.esp = (uint32_t)stack;
}

process_t *process_create(void (*entry_point)(void)){
    if (entry_point == NULL)
        return NULL;

    process_reap();             /* reclaim memory from an exited process */

    process_t *process = kmalloc(sizeof(process_t));

    if (process == NULL)
        return NULL;

    process->stack = stack_alloc(DEFAULT_STACK_SIZE);

    if (process->stack == NULL) {
        kfree(process);
        return NULL;
    }
    process->pid = next_pid++;
    process->state = PROCESS_READY;
    process->entry_point = entry_point;

    process_context_init(process);

    process_insert(process);

    /* Register with the scheduler only once the PCB, stack and initial CPU
     * context are fully set up. Roll everything back if it is refused. */
    if (scheduler_add(process, PRIORITY_DEFAULT) != 0) {
        process_remove(process);
        next_pid--;
        stack_free(process->stack);
        kfree(process);
        return NULL;
    }

    return process;
}

int process_is_empty(void) {
    return process_head == NULL;
}

/**
 * Terminate a process and release its allocated resources.
 * @param process Pointer to the process PCB.
 */
void process_terminate(process_t *process) {
    if (process == NULL || process == zombie)
        return;

    process_reap();             /* release an earlier exited process first */

    int is_running = (process == scheduler_current());

    process->state = PROCESS_TERMINATED;

    /* The scheduler must forget the process before its PCB is freed. */
    scheduler_remove(process);

    process_remove(process);

    if (is_running) {
        /* We are executing on this process's stack: it cannot be freed yet.
         * Defer the release, then switch away for good. */
        zombie = process;
        scheduler_exit_current(process);    /* does not return */
        return;
    }

    stack_free(process->stack);

    kfree(process);
}
