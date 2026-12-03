#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "types.h"
#include "process.h"

#define PRIORITY_MAX      3      /* higher number = higher priority */
#define PRIORITY_DEFAULT  1
#define DEFAULT_QUANTUM   5      /* timer ticks per turn */
#define AGING_THRESHOLD   20     /* ticks waiting before a priority boost */

void       scheduler_init(void);
void       scheduler_add(process_t *p, uint8_t priority);
void       scheduler_remove(process_t *p);
process_t *schedule(void);
void       yield(void);
void       scheduler_tick(void);
void       scheduler_set_quantum(uint32_t ticks);

#endif