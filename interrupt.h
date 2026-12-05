#ifndef INTERRUPT_H
#define INTERRUPT_H

#include "types.h"

/* Install the IDT and remap/mask the legacy PIC. Leaves CPU interrupts off. */
void interrupts_init(void);

/* True only after IDT/PIC and PIT/IRQ0 have been configured. */
int interrupts_ready(void);

/* Internal handoff called by timer_init() after PIT and IRQ0 setup. */
void interrupts_mark_pit_ready(void);

void interrupts_enable(void);
void interrupts_disable(void);
void irq_unmask(uint8_t irq);
void pic_send_eoi(uint8_t irq);

#endif
