#ifndef ARENA_H
#define ARENA_H

#ifdef C_ARENA_IMPLEMENTATION
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct arena_block arena_block;
struct arena_block {
    size_t pos;
    size_t cap;
    arena_block *next;
    arena_block *prev;
};

typedef struct {
    size_t align;
    size_t block_size;
    arena_block *first;
    arena_block *current;
} t_arena;

static arena_block *new_block_(size_t cap);
static bool is_power_of_two_(size_t x);

t_arena *arena_alloc(size_t cap) {
    assert(cap > 0 && "cap must be > 0");

    arena_block *block = new_block_(cap);
    if (!block) {
        return NULL;
    }

    t_arena *arena = malloc(sizeof(*arena));
    if (!arena) {
        free(block);
        return NULL;
    }

    arena->first = block;
    arena->current = block;
    arena->align = 0;
    arena->block_size = cap;

    return arena;
}

void arena_release(t_arena *arena) {
    assert(arena && "arena can not be NULL");

    arena_block *block = arena->first;
    while (block) {
        arena_block *next = block->next;
        free(block);
        block = next;
    }

    free(arena);
}

void arena_set_auto_align(t_arena *arena, size_t align) {
    assert(arena && "arena can not be NULL");

    if (!align) {
        arena->align = 0;
        return;
    }

    assert(is_power_of_two_(align) && "align must be a power of 2");
    arena->align = align;
    if (align > arena->block_size) {
        arena->block_size = align;
    }
}

void *arena_push_no_zero(t_arena *arena, size_t size) {
    assert(arena && "arena can not be NULL");
    assert(size > 0 && "size must be > 0");

    size_t align_pos = arena->current->pos;
    if (arena->align) {
        align_pos = (align_pos + arena->align - 1) & ~(arena->align - 1);
    }

    if (align_pos > arena->current->cap ||
        size > arena->current->cap - align_pos) {
        size_t cap = arena->block_size;
        if (size > cap) {
            cap = size;
        }

        arena_block *block = new_block_(cap);
        if (!block) {
            return NULL;
        }

        block->prev = arena->current;
        arena->current->next = block;
        arena->current = block;
        align_pos = 0;
    }

    unsigned char *base = (unsigned char *)(arena->current + 1);
    void *ptr = base + align_pos;
    arena->current->pos = align_pos + size;
    return ptr;
}

void *arena_push(t_arena *arena, size_t size) {
    assert(arena && "arena can not be NULL");
    assert(size > 0 && "size must be > 0");

    void *ptr = arena_push_no_zero(arena, size);
    if (!ptr) {
        return NULL;
    }

    memset(ptr, 0, size);
    return ptr;
}

void arena_clear(t_arena *arena) {
    assert(arena && "arena can not be NULL");

    arena_block *block = arena->first->next;
    while (block) {
        arena_block *next = block->next;
        free(block);
        block = next;
    }

    arena->first->next = NULL;
    arena->first->prev = NULL;
    arena->first->pos = 0;
    arena->current = arena->first;
}

static bool is_power_of_two_(size_t x) {
    return (x & (x - 1)) == 0;
}

static arena_block *new_block_(size_t cap) {
    assert(cap > 0 && "cap must be > 0");

    if (cap > SIZE_MAX - sizeof(arena_block)) {
        return NULL;
    }

    arena_block *block = malloc(sizeof(*block) + cap);
    if (!block) {
        return NULL;
    }

    block->next = NULL;
    block->prev = NULL;
    block->pos = 0;
    block->cap = cap;

    return block;
}
#endif // !C_ARENA_IMPLEMENTATION

#endif // !ARENA_H
