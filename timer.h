#ifndef TIMER_H
#define TIMER_H

#include "types.h"

#define TIMER_DEFAULT_HZ 100U

/* Configure PIT channel 0 and unmask IRQ0. Does not execute STI. */
void timer_init(uint32_t frequency);
uint32_t timer_get_ticks(void);
void timer_irq_handler(void);

#endif
