#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"

/* Process states */
typedef enum {
    PROCESS_READY,
    PROCESS_CURRENT,
    PROCESS_TERMINATED
} process_state_t;

/* CPU context */
typedef struct {
    uint32_t esp;
} cpu_context_t;

/* Process Control Block */
typedef struct process {
    uint32_t pid;
    process_state_t state;

    void *stack;
    void (*entry_point)(void);
    cpu_context_t context;
    struct process *prev;
    struct process *next;
} process_t;


/**
 * Initialize the process manager.
 * Resets the process list and PID counter.
 */
void process_init(void);

/**
 * Insert a process at the end of the process list.
 * @param process Pointer to the process PCB.
 */
void process_insert(process_t *process);

/**
 * Remove a process from the process list.
 * @param process Pointer to the process PCB to remove.
 */
void process_remove(process_t *process);

/**
 * Find a process by its PID.
 * @param pid Process ID to search for.
 * @return Pointer to the matching PCB, or NULL if not found.
 */
process_t *process_get(uint32_t pid);

/**
 * Check whether the process list is empty.
 * @return 1 if empty, 0 otherwise.
 */
int process_is_empty(void);


/**
 * Create a new process.
 * @param entry_point Function where the process begins execution.
 * @return Pointer to the newly created PCB, or NULL on failure.
 */
process_t *process_create(void (*entry_point)(void));

/**
 * Terminate a process and release its allocated resources.
 * @param process Pointer to the process PCB.
 */
void process_terminate(process_t *process);

void context_switch(cpu_context_t *old_context,
                    cpu_context_t *new_context);

void process_bootstrap(void (*entry_point)(void));


#endif