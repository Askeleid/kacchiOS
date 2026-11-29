#ifndef STACK_H
#define STACK_H

#include "types.h"

#define DEFAULT_STACK_SIZE (4096)

void *stack_alloc(uint32_t size);
void stack_free(void *stack);

#endif