/* kernel.c - Main kernel with null process */
#include "types.h"
#include "serial.h"
#include "string.h"
#include "memory.h"
#include "stack.h"
#include "process.h"
#include "scheduler.h"
#include "interrupt.h"
#include "timer.h"

#define MAX_INPUT 128

static void serial_write_u32(uint32_t value) {
    char digits[10];
    uint32_t count = 0;

    if (value == 0) {
        serial_putc('0');
        return;
    }
    while (value != 0 && count < sizeof(digits)) {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }
    while (count != 0)
        serial_putc(digits[--count]);
}

 void test_process_list(void) {
            process_t a={0}, b={0}, c={0};

            a.pid = 1;
            b.pid = 2;
            c.pid = 3;

            process_insert(&a);
            process_insert(&b);
            process_insert(&c);

            /* Test lookup */
            if (process_get(2) == &b)
                serial_puts("Process lookup: SUCCESS\n");

            /* Test middle-node removal */
            process_remove(&b);

            if (a.next == &c && c.prev == &a)
                serial_puts("Middle removal: SUCCESS\n");

           /* Test head removal */
            process_remove(&a);

            if (process_get(1) == NULL && c.prev == NULL)
                serial_puts("Head removal: SUCCESS\n");

            /* Test tail removal */
            process_remove(&c);

            if (process_is_empty())
                serial_puts("Tail removal: SUCCESS\n");
        }

void task_one(void) {
    serial_puts("Task 1 is running\n");
}

void task_two(void) {
    serial_puts("Task 2 is running\n");
}

void test_process_creation(void) {
    serial_puts("\nTesting process creation...\n");

    process_t *p1 = process_create(task_one);
    process_t *p2 = process_create(task_two);

    if (p1 != NULL && p2 != NULL)
        serial_puts("Process allocation: SUCCESS\n");
    else
        serial_puts("Process allocation: FAILED\n");

    if (p1 != NULL && p1->pid == 1 &&
        p2 != NULL && p2->pid == 2)
        serial_puts("PID assignment: SUCCESS\n");

    if (p1 != NULL && p1->state == PROCESS_READY &&
        p2 != NULL && p2->state == PROCESS_READY)
        serial_puts("Initial process state: SUCCESS\n");

    if (p1 != NULL && p2 != NULL &&
        p1->stack != NULL && p2->stack != NULL &&
        p1->stack != p2->stack)
        serial_puts("Separate stack allocation: SUCCESS\n");

    if (p1 != NULL && p2 != NULL &&
        p1->entry_point == task_one &&
        p2->entry_point == task_two)
        serial_puts("Entry point assignment: SUCCESS\n");

    if (process_get(1) == p1 && process_get(2) == p2)
        serial_puts("Process list insertion: SUCCESS\n");

    if (process_is_empty() == 0)
        serial_puts("Process list status: SUCCESS\n");

    if (process_create(NULL) == NULL)
        serial_puts("NULL entry point rejection: SUCCESS\n");

    if (p1 != NULL && p2 != NULL &&
        p1->context.esp != 0 &&
        p2->context.esp != 0)
        serial_puts("Initial CPU context: SUCCESS\n");
}

void test_process_termination(void) {
    serial_puts("\nTesting process termination...\n");

    process_t *p1 = process_create(task_one);

    if (p1 == NULL) {
        serial_puts("Process creation: FAILED\n");
        return;
    }

    uint32_t pid = p1->pid;

    process_terminate(p1);

    if (process_get(pid) == NULL)
        serial_puts("Process removal: SUCCESS\n");

    if (process_is_empty())
        serial_puts("Empty process list: SUCCESS\n");

    process_t *p2 = process_create(task_two);

    if (p2 != NULL)
        serial_puts("Memory reuse after termination: SUCCESS\n");
}

void kmain(void) {
    char input[MAX_INPUT];
    int pos = 0;

    serial_init();
    serial_puts("DEBUG 1: Serial initialized\n");

    memory_init();
    serial_puts("DEBUG 2: Memory initialized\n");

    process_init();
    scheduler_init();

    /* Keep IF clear until process_bootstrap observes readiness. */
    interrupts_init();
    timer_init(TIMER_DEFAULT_HZ);
    serial_puts("DEBUG: IDT, PIC, and 100 Hz PIT initialized\n");
    serial_puts("DEBUG 3: Process manager initialized\n");

    serial_puts("DEBUG 4: Before process list test\n");

    
    test_process_list();
    test_process_creation();
    test_process_termination();

    serial_puts("DEBUG 5: After process tests\n");

    /* Save the boot context and run the READY processes. */
    yield();

    /* The scheduler returned to the boot/shell context; allow timer ticks here. */
    interrupts_enable();

            
        /* Print welcome message */
        serial_puts("\n");
        serial_puts("========================================\n");
        serial_puts("    kacchiOS - Minimal Baremetal OS\n");
        serial_puts("========================================\n");
        serial_puts("Hello from kacchiOS!\n");
        serial_puts("Running null process...\n\n");

        
        /* Main loop - the "null process" */
        while (1) {
            serial_puts("kacchiOS> ");
            pos = 0;
            
            /* Read input line */
            while (1) {
                char c = serial_getc();
                
                /* Handle Enter key */
                if (c == '\r' || c == '\n') {
                    input[pos] = '\0';
                    serial_puts("\n");
                    break;
                }
                /* Handle Backspace */
                else if ((c == '\b' || c == 0x7F) && pos > 0) {
                    pos--;
                    serial_puts("\b \b");  /* Erase character on screen */
                }
                /* Handle normal characters */
                else if (c >= 32 && c < 127 && pos < MAX_INPUT - 1) {
                    input[pos++] = c;
                    serial_putc(c);  /* Echo character */
                }
            }
            
            if (strcmp(input, "ticks") == 0) {
                serial_puts("Timer ticks: ");
                serial_write_u32(timer_get_ticks());
                serial_puts("\n");
            } else if (pos > 0) {
                serial_puts("You typed: ");
                serial_puts(input);
                serial_puts("\n");
            }
        }
        
        /* Should never reach here */
        for (;;) {
            __asm__ volatile ("hlt");
        }
}
