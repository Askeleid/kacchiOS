#include "interrupt.h"
#include "io.h"

#define IDT_ENTRIES 256
#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1
#define PIC_EOI      0x20

#define KERNEL_CODE_SELECTOR 0x08
#define INTERRUPT_GATE       0x8E

typedef struct {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} idt_entry_t;

typedef struct {
    uint16_t limit;
    uint16_t base_low;
    uint16_t base_high;
} idtr_t;

typedef char idt_entry_must_be_8_bytes[
    (sizeof(idt_entry_t) == 8) ? 1 : -1
];

typedef char idtr_t_must_be_6_bytes[
    (sizeof(idtr_t) == 6) ? 1 : -1
];

static idt_entry_t idt[IDT_ENTRIES];
static volatile uint8_t idt_pic_initialized = 0;
static volatile uint8_t pit_initialized = 0;

extern void irq0_stub(void);
extern void interrupt_unhandled_stub(void);

static void idt_set_gate(uint32_t vector, uint32_t handler) {
    idt[vector].offset_low = (uint16_t)(handler & 0xFFFFU);
    idt[vector].selector = KERNEL_CODE_SELECTOR;
    idt[vector].zero = 0;
    idt[vector].type_attr = INTERRUPT_GATE;
    idt[vector].offset_high = (uint16_t)((handler >> 16) & 0xFFFFU);
}

static void io_wait(void) {
    outb(0x80, 0);
}

static void pic_remap_and_mask(void) {
    outb(PIC1_COMMAND, 0x11);
    io_wait();
    outb(PIC2_COMMAND, 0x11);
    io_wait();

    outb(PIC1_DATA, 0x20); /* Master IRQs -> vectors 32-39. */
    io_wait();
    outb(PIC2_DATA, 0x28); /* Slave IRQs -> vectors 40-47. */
    io_wait();

    outb(PIC1_DATA, 0x04); /* Slave PIC is connected to master IRQ2. */
    io_wait();
    outb(PIC2_DATA, 0x02);
    io_wait();

    outb(PIC1_DATA, 0x01); /* 8086 mode. */
    io_wait();
    outb(PIC2_DATA, 0x01);
    io_wait();

    /* Drivers explicitly unmask their IRQ after installing handlers. */
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

void interrupts_init(void) {
    uint32_t vector;
    uint32_t idt_base;
    idtr_t idtr;

    interrupts_disable();
    idt_pic_initialized = 0;
    pit_initialized = 0;

    for (vector = 0; vector < IDT_ENTRIES; ++vector) {
        idt_set_gate(vector, (uint32_t)interrupt_unhandled_stub);
    }

    /* IRQ0 is remapped to vector 32. */
    idt_set_gate(32, (uint32_t)irq0_stub);

    idt_base = (uint32_t)&idt[0];

    idtr.limit = (uint16_t)(sizeof(idt) - 1U);
    idtr.base_low = (uint16_t)(idt_base & 0xFFFFU);
    idtr.base_high = (uint16_t)(idt_base >> 16);

    __asm__ volatile ("lidt %0" : : "m"(idtr) : "memory");

    pic_remap_and_mask();
    idt_pic_initialized = 1;
}

int interrupts_ready(void) {
    return idt_pic_initialized && pit_initialized;
}

void interrupts_mark_pit_ready(void) {
    /* timer_init() calls this after programming the PIT and unmasking IRQ0. */
    pit_initialized = 1;
}

void irq_unmask(uint8_t irq) {
    uint16_t port;
    uint8_t bit;
    uint8_t value;

    if (irq >= 16) {
        return;
    }

    if (irq < 8) {
        port = PIC1_DATA;
        bit = irq;
    } else {
        port = PIC2_DATA;
        bit = (uint8_t)(irq - 8);
    }

    value = inb(port);
    outb(port, (uint8_t)(value & (uint8_t)~(1U << bit)));

    /* A slave IRQ also needs the master cascade line (IRQ2). */
    if (irq >= 8) {
        value = inb(PIC1_DATA);
        outb(PIC1_DATA, (uint8_t)(value & (uint8_t)~(1U << 2)));
    }
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, PIC_EOI);
    }

    outb(PIC1_COMMAND, PIC_EOI);
}

void interrupts_enable(void) {
    __asm__ volatile ("sti" : : : "memory");
}

void interrupts_disable(void) {
    __asm__ volatile ("cli" : : : "memory");
}