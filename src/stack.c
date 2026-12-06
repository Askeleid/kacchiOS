
#include "stack.h"
#include "memory.h"

void *stack_alloc(uint32_t size) {
    if (size == 0)
        return NULL;

    return kmalloc(size);
}

void stack_free(void *stack) {
    if (stack == NULL)
        return;

    kfree(stack);
}
