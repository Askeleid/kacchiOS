#include "scheduler.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

/*
 * Interrupt-flag helpers. yield() and scheduler_tick() touch the same state
 * and tick runs from the timer ISR, so yield() must not be interrupted
 * half-way. Host tests build with SCHED_HOST_TEST, where cli/hlt are not
 * available.
 */
#ifdef SCHED_HOST_TEST
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
static void halt_forever(void) { }
#else
static inline uint32_t irq_save(void) {
    uint32_t f;
    __asm__ volatile ("pushf\n\tpop %0\n\tcli" : "=r"(f) : : "memory");
    return f;
}
static inline void irq_restore(uint32_t f) {
    __asm__ volatile ("push %0\n\tpopf" : : "r"(f) : "memory", "cc");
}
static void halt_forever(void) {
    for (;;) __asm__ volatile ("cli; hlt");
}
#endif

typedef struct {
    int       used;
    process_t *proc;
    uint8_t   base_prio;
    uint8_t   eff_prio;      /* base priority plus any aging boost */
    uint32_t  wait_ticks;
} entry_t;

static entry_t       table[SCHED_MAX_PROCESSES];
static entry_t      *current = NULL;
static int           last_index = -1;       /* round-robin cursor */
static uint32_t      quantum = DEFAULT_QUANTUM;
static uint32_t      quantum_left = DEFAULT_QUANTUM;
static cpu_context_t boot_context;          /* kernel's own context */
static int           boot_valid = 0;        /* boot_context holds a saved context */

/* A registered process is eligible unless it has been terminated. */
static int eligible(int i) {
    return table[i].used && table[i].proc->state != PROCESS_TERMINATED;
}

static entry_t *find_entry(process_t *p) {
    for (int i = 0; i < SCHED_MAX_PROCESSES; i++)
        if (table[i].used && table[i].proc == p) return &table[i];
    return NULL;
}

void scheduler_init(void) {
    for (int i = 0; i < SCHED_MAX_PROCESSES; i++) table[i].used = 0;
    current = NULL;
    last_index = -1;
    quantum = quantum_left = DEFAULT_QUANTUM;
    boot_valid = 0;
}

void scheduler_set_quantum(uint32_t ticks) {
    if (ticks) quantum = ticks;
}

process_t *scheduler_current(void) {
    return current ? current->proc : NULL;
}

uint32_t scheduler_count(void) {
    uint32_t n = 0;
    for (int i = 0; i < SCHED_MAX_PROCESSES; i++)
        if (table[i].used) n++;
    return n;
}

/* Read-only snapshot for process inspection; the lock keeps base/effective
 * from being torn apart by a timer tick reading the same entry. */
int scheduler_get_priority(process_t *p, uint8_t *base, uint8_t *effective) {
    uint32_t flags = irq_save();
    entry_t *e = find_entry(p);
    int found = (e != NULL);

    if (found) {
        if (base != NULL) *base = e->base_prio;
        if (effective != NULL) *effective = e->eff_prio;
    }

    irq_restore(flags);
    return found ? 0 : -1;
}

int scheduler_add(process_t *p, uint8_t priority) {
    if (p == NULL || p->state == PROCESS_TERMINATED)
        return -1;

    uint32_t flags = irq_save();

    if (find_entry(p) != NULL) {
        irq_restore(flags);
        return -1;
    }

    if (priority > PRIORITY_MAX)
        priority = PRIORITY_MAX;

    for (int i = 0; i < SCHED_MAX_PROCESSES; i++) {
        if (!table[i].used) {
            table[i].proc = p;
            table[i].base_prio = priority;
            table[i].eff_prio = priority;
            table[i].wait_ticks = 0;
            p->state = PROCESS_READY;

            /* Publish the entry only after initialization. */
            table[i].used = 1;

            irq_restore(flags);
            return 0;
        }
    }

    irq_restore(flags);
    return -1;
}

void scheduler_remove(process_t *p) {
    uint32_t flags = irq_save();

    entry_t *e = find_entry(p);

    if (e != NULL) {
        if (current == e)
            current = NULL;

        e->used = 0;
        e->proc = NULL;
    }

    irq_restore(flags);
}

/* Pick the next process: highest priority, round robin among equals. */
process_t *schedule(void) {
    int top = -1;
    for (int i = 0; i < SCHED_MAX_PROCESSES; i++)
        if (eligible(i) && table[i].eff_prio > top) top = table[i].eff_prio;
    if (top < 0) return NULL;

    for (int n = 1; n <= SCHED_MAX_PROCESSES; n++) {
        int i = (last_index + n) % SCHED_MAX_PROCESSES;
        if (eligible(i) && table[i].eff_prio == top) {
            last_index = i;
            return table[i].proc;
        }
    }
    return NULL;
}

/* Mark `next` as the running process. */
static void make_current(entry_t *next) {
    next->proc->state = PROCESS_CURRENT;
    next->wait_ticks = 0;
    next->eff_prio = next->base_prio;   /* aging boost ends once it runs */
    quantum_left = quantum;
    current = next;
}

void yield(void) {
    uint32_t flags = irq_save();

    process_t *np = schedule();
    entry_t *next = np ? find_entry(np) : NULL;

    if (next != NULL) {
        if (next == current) {
            quantum_left = quantum;             /* same process keeps running */
        } else {
            cpu_context_t *old_ctx;
            if (current != NULL) {
                if (current->proc->state != PROCESS_TERMINATED)
                    current->proc->state = PROCESS_READY;
                old_ctx = &current->proc->context;
            } else {
                old_ctx = &boot_context;        /* called from kernel context */
                boot_valid = 1;
            }
            make_current(next);
            context_switch(old_ctx, &next->proc->context);
            /* Resumed here later. If the process that switched to us exited,
             * its PCB and stack can be released now that we are off them. */
            process_reap();
        }
    }

    irq_restore(flags);
}

/*
 * Leave a terminating running process. The dead process saves its registers
 * into its own (still allocated) PCB, which is never resumed.
 */
void scheduler_exit_current(process_t *dead) {
    (void)irq_save();                   /* never restored: dead never resumes */

    scheduler_remove(dead);             /* no-op if the caller already did */
    dead->state = PROCESS_TERMINATED;

    process_t *np = schedule();
    entry_t *next = np ? find_entry(np) : NULL;
    cpu_context_t *target;

    if (next != NULL) {
        make_current(next);
        target = &next->proc->context;
    } else if (boot_valid) {
        current = NULL;                 /* nothing left: resume the kernel */
        target = &boot_context;
    } else {
        halt_forever();                 /* nowhere safe to go */
        return;
    }

    context_switch(&dead->context, target);
    halt_forever();                     /* not reached */
}

/* Called on every timer tick: aging + quantum expiry. */
void scheduler_tick(void) {
    uint32_t flags = irq_save();

    for (int i = 0; i < SCHED_MAX_PROCESSES; i++) {
        if (!table[i].used || &table[i] == current) continue;
        if (++table[i].wait_ticks >= AGING_THRESHOLD) {
            table[i].wait_ticks = 0;
            if (table[i].eff_prio < PRIORITY_MAX) table[i].eff_prio++;
        }
    }

    if (current != NULL) {
        if (quantum_left > 0) quantum_left--;
        if (quantum_left == 0) yield();
    }

    irq_restore(flags);
}