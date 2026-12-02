#include "process.h"
#include "memory.h"
#include "stack.h"

static process_t *process_head = NULL;
static process_t *process_tail = NULL;

static uint32_t next_pid = 0;

/**
 * Initialize the process manager.
 */
void process_init(void) {
    process_head = NULL;
    process_tail = NULL;
    next_pid = 1;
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

void process_bootstrap(void (*entry_point)(void)) {
    entry_point();
    process_halt();
}

static void process_context_init(process_t *process) {
    uint32_t *raw_top;
    uint32_t *stack_top;
    uint32_t *stack;

    raw_top = (uint32_t *)((uint8_t *)process->stack
                           + DEFAULT_STACK_SIZE);

    /* Align stack top to 16 bytes, with the required entry alignment. */
    stack_top = (uint32_t *)((uint32_t)raw_top & ~0xF);
    stack_top += 1;

    if ((uint32_t)stack_top > (uint32_t)raw_top)
        stack_top -= 4;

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
    if (process == NULL)
        return;

    process->state = PROCESS_TERMINATED;

    process_remove(process);

    stack_free(process->stack);

    kfree(process);
}


