/* kernel.c - Main kernel with null process */
#include "types.h"
#include "serial.h"
#include "string.h"
#include "memory.h"
#include "stack.h"
#include "process.h"

#define MAX_INPUT 128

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

void kmain(void) {
    char input[MAX_INPUT];
    int pos = 0;

    serial_init();
    serial_puts("DEBUG 1: Serial initialized\n");

    memory_init();
    serial_puts("DEBUG 2: Memory initialized\n");

    process_init();
    serial_puts("DEBUG 3: Process manager initialized\n");

    serial_puts("DEBUG 4: Before process list test\n");

    test_process_list();

    serial_puts("DEBUG 5: After process list test\n");

            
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
            
            /* Echo back the input */
            if (pos > 0) {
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