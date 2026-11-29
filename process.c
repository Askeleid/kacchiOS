#include "process.h"

static process_t *process_head = NULL;
static process_t *process_tail = NULL;

static uint32_t next_pid = 0;

/**
 * Initialize the process manager.
 */
void process_init(void) {
    process_head = NULL;
    process_tail = NULL;
    next_pid = 0;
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

int process_is_empty(void) {
    return process_head == NULL;
}