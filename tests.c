/*
 * tests.c - Task 4 self-tests for memory, process and scheduler behaviour.
 *
 * These tests deliberately use only public APIs. They run before interrupts
 * are enabled and before the kernel creates its own processes, so a timer
 * tick cannot preempt a test half-way through. Every allocation and process
 * created here is released again before tests_run_all() returns.
 */
#include "tests.h"
#include "serial.h"
#include "string.h"
#include "memory.h"
#include "stack.h"
#include "process.h"
#include "scheduler.h"

#define MEM_BLOCK_SIZE  64U
#define MEM_BLOCK_COUNT 8
#define MEM_LARGE_SIZE  2048U
#define MEM_LARGE_MAX   128

static int tests_passed = 0;
static int tests_failed = 0;

static void test_check(int condition, const char *name) {
    if (condition) {
        serial_puts("[PASS] ");
        tests_passed++;
    } else {
        serial_puts("[FAIL] ");
        tests_failed++;
    }
    serial_puts(name);
    serial_putc('\n');
}

static void test_memory_manager(void) {
    void *blocks[MEM_BLOCK_COUNT];
    void *large[MEM_LARGE_MAX];
    void *probe;
    int aligned = 1;
    int distinct = 1;
    int intact = 1;
    int usable = 1;
    int allocated = 0;

    serial_puts("\n[Task 4] Memory manager tests\n");

    test_check(kmalloc(0) == NULL, "kmalloc(0) is rejected");
    test_check(kmalloc(0xFFFFFFFFU) == NULL, "oversized request is rejected");

    for (int i = 0; i < MEM_BLOCK_COUNT; i++) {
        blocks[i] = kmalloc(MEM_BLOCK_SIZE);
        if (blocks[i] == NULL) usable = 0;
    }
    test_check(usable, "eight 64-byte allocations succeed");
    if (!usable) {
        for (int i = 0; i < MEM_BLOCK_COUNT; i++)
            if (blocks[i] != NULL) kfree(blocks[i]);
        return;
    }

    for (int i = 0; i < MEM_BLOCK_COUNT; i++) {
        if (((uint32_t)blocks[i] & 3U) != 0) aligned = 0;
        for (int j = 0; j < i; j++)
            if (blocks[i] == blocks[j]) distinct = 0;
    }
    test_check(aligned, "returned pointers are 4-byte aligned");
    test_check(distinct, "returned blocks do not overlap");

    for (int i = 0; i < MEM_BLOCK_COUNT; i++)
        memset(blocks[i], (int)(0xA0U + (uint32_t)i), MEM_BLOCK_SIZE);
    for (int i = 0; i < MEM_BLOCK_COUNT; i++) {
        uint8_t *bytes = (uint8_t *)blocks[i];
        for (uint32_t j = 0; j < MEM_BLOCK_SIZE; j++)
            if (bytes[j] != (uint8_t)(0xA0U + (uint32_t)i)) intact = 0;
    }
    test_check(intact, "each block keeps its own contents");

    /* Free one block and verify kmalloc returns that exact address, rather
     * than merely succeeding from a free region at the tail of the pool. */
    kfree(blocks[0]);
    probe = kmalloc(MEM_BLOCK_SIZE);
    test_check(probe == blocks[0], "kmalloc reuses the freed address");
    kfree(probe);

    /* Release the rest of the stride; a larger request must still fit. */
    for (int i = 2; i < MEM_BLOCK_COUNT; i += 2)
        kfree(blocks[i]);
    probe = kmalloc(MEM_BLOCK_SIZE * 3U);
    test_check(probe != NULL && probe != blocks[1] && probe != blocks[3] &&
               probe != blocks[5] && probe != blocks[7],
               "larger request fits after a stride is freed");
    kfree(probe);

    for (int i = 1; i < MEM_BLOCK_COUNT; i += 2)
        kfree(blocks[i]);

    /* Double-free and a bogus pointer must not damage the free list. */
    kfree(blocks[0]);
    kfree((void *)0xDEADBEEFU);
    probe = kmalloc(MEM_BLOCK_SIZE);
    test_check(probe != NULL, "double/invalid free leaves the pool usable");
    kfree(probe);

    /* Fill the pool, confirm exhaustion is handled, then release it all. */
    for (int i = 0; i < MEM_LARGE_MAX; i++) {
        large[i] = kmalloc(MEM_LARGE_SIZE);
        if (large[i] == NULL) break;
        allocated++;
    }
    test_check(allocated > 0, "large allocations succeed");
    test_check(allocated < MEM_LARGE_MAX, "exhausted pool returns NULL");
    for (int i = 0; i < allocated; i++)
        kfree(large[i]);

    probe = kmalloc(MEM_LARGE_SIZE);
    test_check(probe != NULL, "coalesced pool can satisfy a large request");
    kfree(probe);
}

static void test_stack_manager(void) {
    void *s1;
    void *s2;
    void *s3;
    int aligned;

    serial_puts("\n[Task 4] Stack manager tests\n");

    test_check(stack_alloc(0) == NULL, "stack_alloc(0) is rejected");

    s1 = stack_alloc(DEFAULT_STACK_SIZE);
    s2 = stack_alloc(DEFAULT_STACK_SIZE);
    test_check(s1 != NULL && s2 != NULL, "two stacks are allocated");
    if (s1 == NULL || s2 == NULL) {
        if (s1 != NULL) stack_free(s1);
        if (s2 != NULL) stack_free(s2);
        return;
    }

    aligned = (((uint32_t)s1 & 3U) == 0) && (((uint32_t)s2 & 3U) == 0);
    test_check(s1 != s2, "stacks occupy separate memory");
    test_check(aligned, "stacks are aligned");

    memset(s1, 0x5A, DEFAULT_STACK_SIZE);
    memset(s2, 0x35, DEFAULT_STACK_SIZE);
    test_check(((uint8_t *)s1)[0] == 0x5A && ((uint8_t *)s2)[0] == 0x35 &&
               ((uint8_t *)s1)[DEFAULT_STACK_SIZE - 1] == 0x5A,
               "stacks are fully writable");

    stack_free(s1);
    stack_free(s2);
    s3 = stack_alloc(DEFAULT_STACK_SIZE);
    test_check(s3 != NULL, "freed stacks are reusable");
    if (s3 != NULL) stack_free(s3);
}

static void test_task_alpha(void) {
    /* Never scheduled: both test processes are terminated before yield(). */
}

static void test_task_beta(void) {
    /* Never scheduled: both test processes are terminated before yield(). */
}

static void test_process_and_scheduler(void) {
    process_t *p1;
    process_t *p2;
    process_t *p3;
    process_t *chosen;
    process_t rejected;
    uint32_t pid1;
    uint32_t pid2;
    uint8_t base = 0;
    uint8_t effective = 0;

    serial_puts("\n[Task 4] Process and scheduler tests\n");

    test_check(process_is_empty() == 1, "process list starts empty");
    test_check(scheduler_count() == 0, "scheduler table starts empty");
    test_check(scheduler_current() == NULL, "no process is current at boot");

    p1 = process_create(test_task_alpha);
    p2 = process_create(test_task_beta);
    test_check(p1 != NULL && p2 != NULL, "process_create succeeds");
    if (p1 == NULL || p2 == NULL) {
        if (p1 != NULL) process_terminate(p1);
        if (p2 != NULL) process_terminate(p2);
        return;
    }

    test_check(p1->pid != p2->pid, "PIDs are unique");
    test_check(p1->state == PROCESS_READY && p2->state == PROCESS_READY,
               "new processes start READY");
    test_check(p1->stack != NULL && p2->stack != NULL && p1->stack != p2->stack,
               "each process gets its own stack");
    test_check(p1->context.esp != 0 && p2->context.esp != 0,
               "initial CPU contexts are built");
    test_check(p1->entry_point == test_task_alpha &&
               p2->entry_point == test_task_beta,
               "entry points are stored in the PCB");
    test_check(process_get(p1->pid) == p1 && process_get(p2->pid) == p2,
               "process_get finds both PCBs");
    test_check(process_is_empty() == 0, "process list is non-empty");
    test_check(scheduler_count() == 2, "both processes are registered");

    test_check(process_create(NULL) == NULL, "NULL entry point is rejected");
    test_check(scheduler_count() == 2, "failed creation is not registered");

    test_check(scheduler_get_priority(p1, &base, &effective) == 0 &&
               base == PRIORITY_DEFAULT && effective == PRIORITY_DEFAULT,
               "priority getter reports the default priority");
    test_check(scheduler_add(p1, PRIORITY_DEFAULT) == -1,
               "duplicate scheduler_add is rejected");
    test_check(scheduler_get_priority(NULL, NULL, NULL) == -1,
               "priority getter rejects an unregistered pointer");

    rejected.pid = 0;
    rejected.state = PROCESS_TERMINATED;
    rejected.stack = NULL;
    rejected.entry_point = NULL;
    rejected.context.esp = 0;
    rejected.prev = NULL;
    rejected.next = NULL;
    test_check(scheduler_add(&rejected, PRIORITY_DEFAULT) == -1,
               "a TERMINATED PCB cannot be registered");

    /* Keep the quantum large so scheduler_tick() cannot preempt this test.
     * AGING_THRESHOLD ticks are needed per boost; two rounds reach the cap. */
    scheduler_set_quantum(1000);
    for (int i = 0; i < AGING_THRESHOLD * 2; i++)
        scheduler_tick();
    scheduler_get_priority(p1, &base, &effective);
    test_check(effective > PRIORITY_DEFAULT,
               "priority aging boosts waiting processes");
    test_check(effective <= PRIORITY_MAX,
               "effective priority never exceeds PRIORITY_MAX");
    scheduler_set_quantum(DEFAULT_QUANTUM);

    chosen = schedule();
    test_check(chosen == p1 || chosen == p2,
               "schedule() returns a runnable process");

    pid1 = p1->pid;
    pid2 = p2->pid;
    process_terminate(p1);
    process_terminate(p2);
    test_check(process_get(pid1) == NULL && process_get(pid2) == NULL,
               "termination unlinks both PCBs");
    test_check(scheduler_count() == 0,
               "termination deregisters both processes");
    test_check(process_is_empty() == 1,
               "process list is empty after termination");

    /* A rejected creation must not have consumed a PID. */
    p3 = process_create(test_task_alpha);
    test_check(p3 != NULL && p3->pid == pid2 + 1U,
               "PCB/stack memory and PID space are reused");
    if (p3 != NULL) process_terminate(p3);
    test_check(process_is_empty() == 1 && scheduler_count() == 0,
               "no test processes are left behind");
}

void tests_run_all(void) {
    serial_puts("\n=== Task 4 self-tests ===\n");

    test_memory_manager();
    test_stack_manager();
    test_process_and_scheduler();

    test_check(process_is_empty() == 1 && scheduler_count() == 0,
               "tests leave the process subsystem clean");

    /* All test processes are gone. Reset the PID counter and scheduler
     * cursor so the kernel's existing boot-time tests still see PIDs 1/2. */
    process_init();
    scheduler_init();

    if (tests_failed == 0)
        serial_puts("\n[Task 4] All checks passed.\n");
    else
        serial_puts("\n[Task 4] SOME CHECKS FAILED.\n");

    serial_puts("=== End Task 4 self-tests ===\n\n");
}
