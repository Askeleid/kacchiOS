.section .text
.global context_switch

/*
 * void context_switch(cpu_context_t *old_context,
 *                     cpu_context_t *new_context);
 *
 * Save the current context and restore the new one.
 */

context_switch:
    /* Save callee-saved registers on the current stack. */
    push %ebp
    push %ebx
    push %esi
    push %edi

    /* First argument: old_context */
    mov 20(%esp), %eax

    /* Save the current stack pointer. */
    mov %esp, (%eax)

    /* Second argument: new_context */
    mov 24(%esp), %eax

    /* Restore the new stack pointer. */
    mov (%eax), %esp

    /* Restore the new process's registers. */
    pop %edi
    pop %esi
    pop %ebx
    pop %ebp

    /* Resume the process. */
    ret