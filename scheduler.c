#include "scheduler.h"

#define MAX_SCHED 32
#ifndef NULL
#define NULL ((void *)0)
#endif

typedef struct {
    int       used;
    process_t *proc;
    uint8_t   base_prio;
    uint8_t   eff_prio;
    uint32_t  wait_ticks;
} entry_t;

static entry_t       table[MAX_SCHED];
static entry_t      *current = NULL;
static int           last_index = -1;
static uint32_t      quantum = DEFAULT_QUANTUM;
static uint32_t      quantum_left = DEFAULT_QUANTUM;
static cpu_context_t boot_context;

void scheduler_init(void) {
    for (int i = 0; i < MAX_SCHED; i++) table[i].used = 0;
    current = NULL;
    last_index = -1;
    quantum = quantum_left = DEFAULT_QUANTUM;
}

void scheduler_set_quantum(uint32_t ticks) {
    if (ticks) quantum = ticks;
}

void scheduler_add(process_t *p, uint8_t priority) {
    if (priority > PRIORITY_MAX) priority = PRIORITY_MAX;
    for (int i = 0; i < MAX_SCHED; i++) {
        if (!table[i].used) {
            table[i].used = 1;
            table[i].proc = p;
            table[i].base_prio = table[i].eff_prio = priority;
            table[i].wait_ticks = 0;
            p->state = PROCESS_READY;
            return;
        }
    }
}

void scheduler_remove(process_t *p) {
    for (int i = 0; i < MAX_SCHED; i++) {
        if (table[i].used && table[i].proc == p) {
            if (current == &table[i]) current = NULL;
            table[i].used = 0;
            return;
        }
    }
}

/* Pick the next process: highest priority, round robin among equals. */
process_t *schedule(void) {
    int top = -1;
    for (int i = 0; i < MAX_SCHED; i++)
        if (table[i].used && table[i].eff_prio > top) top = table[i].eff_prio;
    if (top < 0) return NULL;

    for (int n = 1; n <= MAX_SCHED; n++) {
        int i = (last_index + n) % MAX_SCHED;
        if (table[i].used && table[i].eff_prio == top) {
            last_index = i;
            return table[i].proc;
        }
    }
    return NULL;
}

void yield(void) {
    process_t *np = schedule();
    if (!np) return;

    entry_t *next = NULL;
    for (int i = 0; i < MAX_SCHED; i++)
        if (table[i].used && table[i].proc == np) next = &table[i];

    quantum_left = quantum;
    if (next == current) return;

    cpu_context_t *old_ctx = &boot_context;
    if (current) {
        current->proc->state = PROCESS_READY;
        old_ctx = &current->proc->context;
    }
    next->proc->state = PROCESS_CURRENT;
    next->wait_ticks = 0;
    next->eff_prio = next->base_prio;   /* aging boost ends once it runs */
    current = next;

    context_switch(old_ctx, &next->proc->context);
}

/* Called on every timer tick: aging + quantum expiry. */
void scheduler_tick(void) {
    for (int i = 0; i < MAX_SCHED; i++) {
        if (!table[i].used || &table[i] == current) continue;
        if (++table[i].wait_ticks >= AGING_THRESHOLD) {
            table[i].wait_ticks = 0;
            if (table[i].eff_prio < PRIORITY_MAX) table[i].eff_prio++;
        }
    }
    if (current && --quantum_left == 0)
        yield();
}