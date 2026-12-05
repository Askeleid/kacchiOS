/* 32-bit x86 interrupt entry stubs for the MinGW/PE build. */
.section .text
.code32

.global irq0_stub
.global interrupt_unhandled_stub
.extern timer_irq_handler

/* IRQ0: save interrupted state, establish kernel segments, call C, iret. */
irq0_stub:
    pusha
    push %ds
    push %es
    push %fs
    push %gs

    cld
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    /* Keep the frame pointer and align the stack for the i386 C ABI. */
    mov %esp, %ebp
    and $-16, %esp
    call timer_irq_handler
    mov %ebp, %esp

    pop %gs
    pop %fs
    pop %es
    pop %ds
    popa
    iret

/* Exceptions and unexpected IRQs halt until dedicated handlers are added. */
interrupt_unhandled_stub:
    cli
1:
    hlt
    jmp 1b
