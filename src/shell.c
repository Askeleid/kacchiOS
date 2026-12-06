/*
 * shell.c - Serial console commands.
 *
 * Process inspection is built only on the public process/scheduler APIs:
 * process_get() enumerates PCBs and scheduler_get_priority() reads priority
 * without touching scheduler internals.
 */
#include "shell.h"
#include "serial.h"
#include "string.h"
#include "process.h"
#include "scheduler.h"
#include "timer.h"

/* Safety bound for the PID scan (PIDs are never reused during one boot). */
#define PS_PID_SCAN_LIMIT 1024U



static void shell_write_u32(uint32_t value) {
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

/* Right-align a decimal value in a fixed-width column. */
static void shell_write_field(uint32_t value, int width) {
    char digits[10];
    int count = 0;
    int pad;

    if (value == 0) {
        digits[count++] = '0';
    } else {
        while (value != 0 && count < (int)sizeof(digits)) {
            digits[count++] = (char)('0' + (value % 10U));
            value /= 10U;
        }
    }

    for (pad = count; pad < width; pad++)
        serial_putc(' ');
    while (count > 0)
        serial_putc(digits[--count]);
}

static void shell_pad_to(int used, int width) {
    while (used < width) {
        serial_putc(' ');
        used++;
    }
}

static const char *shell_state_name(process_state_t state) {
    switch (state) {
    case PROCESS_READY:      return "READY";
    case PROCESS_CURRENT:    return "CURRENT";
    case PROCESS_TERMINATED: return "TERMINATED";
    default:                 return "UNKNOWN";
    }
}

void shell_cmd_ps(void) {
    uint32_t total = scheduler_count();
    uint32_t shown = 0;
    process_t *current = scheduler_current();

    serial_puts("PID   STATE       PRIO    NOTE\n");
    serial_puts("----  ----------  ------  ----------\n");

    if (total == 0) {
        serial_puts("(no processes)\n");
        return;
    }

    /* The process list has no iteration API, so enumerate the sequential
     * PID space with process_get() and stop once every registered process
     * has been displayed. */
    for (uint32_t pid = 1; pid <= PS_PID_SCAN_LIMIT && shown < total; pid++) {
        process_t *p = process_get(pid);
        uint8_t base = 0;
        uint8_t effective = 0;
        const char *state;

        if (p == NULL)
            continue; /* PID was used by a process that has terminated. */

        state = shell_state_name(p->state);

        shell_write_field(p->pid, 4);
        serial_puts("  ");
        serial_puts(state);
        shell_pad_to((int)strlen(state), 10);
        serial_puts("  ");

        if (scheduler_get_priority(p, &base, &effective) == 0) {
            shell_write_field(base, 2);
            serial_putc('/');
            shell_write_field(effective, 2);
        } else {
            serial_puts(" n/a ");
        }

        serial_puts("  ");
        if (p == current)
            serial_puts("<- current");
        serial_putc('\n');

        shown++;
    }

    if (shown == 0)
        serial_puts("(no live PIDs found)\n");
}

void shell_cmd_ticks(void) {
    serial_puts("Timer ticks: ");
    shell_write_u32(timer_get_ticks());
    serial_putc('\n');
}

static void demo_task_one(void) {
    serial_puts("Demo process 1 is running\n");
}

static void demo_task_two(void) {
    serial_puts("Demo process 2 is running\n");
}

void shell_cmd_spawn(void) {
    process_t *first = process_create(demo_task_one);
    process_t *second = process_create(demo_task_two);

    if (first == NULL || second == NULL) {
        serial_puts("spawn failed\n");
        if (first != NULL) process_terminate(first);
        if (second != NULL) process_terminate(second);
        return;
    }

    serial_puts("spawned PIDs ");
    shell_write_u32(first->pid);
    serial_puts(" and ");
    shell_write_u32(second->pid);
    serial_putc('\n');

    /* Do not yield here: the processes stay READY so `ps` can list them.
     * `run` is what actually dispatches them. */
}

void shell_cmd_run(void) {
    if (scheduler_count() == 0) {
        serial_puts("no processes to run\n");
        return;
    }
    yield();
}

void shell_cmd_help(void) {
    serial_puts("Available commands:\n");
    serial_puts("  help   - show this list\n");
    serial_puts("  ps     - list processes (PID, state, base/effective priority)\n");
    serial_puts("  spawn  - create two READY demo processes\n");
    serial_puts("  run    - dispatch the READY processes\n");
    serial_puts("  ticks  - show the timer tick count\n");
}

int shell_execute(const char *input) {
    if (input == NULL)
        return 0;

    if (strcmp(input, "ps") == 0) {
        shell_cmd_ps();
        return 1;
    }
    if (strcmp(input, "ticks") == 0) {
        shell_cmd_ticks();
        return 1;
    }
    if (strcmp(input, "spawn") == 0) {
        shell_cmd_spawn();
        return 1;
    }
    if (strcmp(input, "run") == 0) {
        shell_cmd_run();
        return 1;
    }
    if (strcmp(input, "help") == 0) {
        shell_cmd_help();
        return 1;
    }

    return 0;
}