#include "timer.h"
#include "interrupt.h"
#include "io.h"
#include "scheduler.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_INPUT_HZ 1193182U

static volatile uint32_t timer_ticks = 0;

void timer_init(uint32_t frequency) {
    uint32_t divisor;

    if (frequency == 0)
        return;

    divisor = PIT_INPUT_HZ / frequency;
    if (divisor == 0)
        divisor = 1;
    if (divisor > 65535U)
        divisor = 65535U;

    timer_ticks = 0;

    /* Channel 0, low/high byte, mode 3 square wave, binary counting. */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFFU));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFFU));

    irq_unmask(0);
    interrupts_mark_pit_ready();
}

uint32_t timer_get_ticks(void) {
    return timer_ticks;
}

/* Called by irq0_stub. Keep the handler and scheduler tick non-blocking. */
void timer_irq_handler(void) {
    ++timer_ticks;

    /* EOI must precede scheduler_tick(), which may switch process stacks. */
    pic_send_eoi(0);
    scheduler_tick();
}
