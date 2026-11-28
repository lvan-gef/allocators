#ifndef STACK_H
#define STACK_H

#ifdef C_STACK_IMPLEMENTATION
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t align;
    size_t pos;
    size_t cap;
    unsigned char *buffer;
} t_stack;

static bool is_power_of_two_(size_t x);

void stack_init(t_stack *stack, unsigned char *buffer, size_t cap) {
    assert(stack && "stack can not be NULL");
    assert(buffer && "buffer can not be NULL");
    assert(cap > 0 && "cap must be > 0");

    stack->buffer = buffer;
    stack->align = 0;
    stack->pos = 0;
    stack->cap = cap;
}

void stack_set_auto_align(t_stack *stack, size_t align) {
    assert(stack && "stack can not be NULL");

    if (!align) {
        stack->align = 0;
        return;
    }

    assert(is_power_of_two_(align) && "align must be a power of 2");
    stack->align = align;
}

void *stack_push_no_zero(t_stack *stack, size_t size) {
    assert(stack && "stack can not be NULL");
    assert(size > 0 && "size must be > 0");

    size_t align_pos = stack->pos;
    if (stack->align) {
        uintptr_t addr = (uintptr_t)(stack->buffer + stack->pos);
        size_t pad = (size_t)(-addr & (stack->align - 1));
        align_pos = stack->pos + pad;
    }

    if (align_pos > stack->cap || size > stack->cap - align_pos) {
        return NULL;
    }

    void *ptr = stack->buffer + align_pos;
    stack->pos = align_pos + size;
    return ptr;
}

void *stack_push(t_stack *stack, size_t size) {
    assert(stack && "stack can not be NULL");
    assert(size > 0 && "size must be > 0");

    void *ptr = stack_push_no_zero(stack, size);
    if (!ptr) {
        return NULL;
    }

    memset(ptr, 0, size);
    return ptr;
}

size_t stack_get_pos(t_stack *stack) {
    assert(stack && "stack can not be NULL");

    return stack->pos;
}

void stack_pop_to(t_stack *stack, size_t pos) {
    assert(stack && "stack can not be NULL");
    assert(pos <= stack->pos && "pos must be <= current pos");

    stack->pos = pos;
}

void stack_clear(t_stack *stack) {
    assert(stack && "stack can not be NULL");

    stack->pos = 0;
}

static bool is_power_of_two_(size_t x) {
    return (x & (x - 1)) == 0;
}
#endif // !C_STACK_IMPLEMENTATION

#endif // !STACK_H
