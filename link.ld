/* link.ld - Multiboot header must be in the first 8 KiB of the image. */
OUTPUT_FORMAT(pe-i386)
ENTRY(start)

SECTIONS {
    . = 1M;

    .multiboot : {
        KEEP(*(.multiboot))
    }

    .text : {
        *(.text*)
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        __bss_start = .;
        *(COMMON)
        *(.bss*)
        __bss_end = .;
    }

    /DISCARD/ : {
        *(.eh_frame*)
    }

    . = ALIGN(4096);
    __kernel_end = .;
}
