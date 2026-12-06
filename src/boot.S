/* boot.S - Multiboot entry point and flat 32-bit kernel GDT. */
.section .multiboot
.align 4
.long 0x1BADB002
.long 0x00000000
.long -(0x1BADB002 + 0x00000000)

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .text
.global start
.extern kmain

start:
    cli
    lgdt gdt_descriptor
    ljmp $0x08, $gdt_segments_loaded

gdt_segments_loaded:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss
    mov $stack_top, %esp
    cld

    /* Clear BSS after selecting our own flat data segments. */
    mov $__bss_start, %edi
    mov $__bss_end, %ecx
    sub %edi, %ecx
    xor %al, %al
    rep stosb

    call kmain

.halt:
    cli
    hlt
    jmp .halt

.section .rodata
.align 8
gdt:
    .long 0x00000000, 0x00000000
    .long 0x0000FFFF, 0x00CF9A00 /* Flat 32-bit code, selector 0x08. */
    .long 0x0000FFFF, 0x00CF9200 /* Flat 32-bit data, selector 0x10. */
gdt_end:

gdt_descriptor:
    .word gdt_end - gdt - 1
    .long gdt
