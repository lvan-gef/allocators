#ifndef POOL_H
#define POOL_H

#ifdef C_POOL_IMPLEMENTATION
#include <assert.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct t_pool_free t_pool_free;
struct t_pool_free {
    t_pool_free *next;
};

typedef struct {
    size_t buffer_size;
    size_t chunk_size;
    size_t chunk_count;
    unsigned char *buffer;
    t_pool_free *head;
} t_pool;

static bool is_power_of_two_(size_t x);
static size_t align_up_(size_t chunk_size, size_t align);

void pool_free_all(t_pool *pool);

void pool_init(t_pool *pool, void *buffer, size_t buffer_size,
               size_t chunk_size, size_t align) {
    assert(pool && "pool can not be NULL");
    assert(buffer && "buffer can not be NULL");
    assert(buffer_size && "buffer_size must be > 0");
    assert(chunk_size >= sizeof(t_pool_free) &&
           "chunk_size must be >= sizeof(t_pool_free)");
    assert(align > 0 && "align must be > 0");
    assert(is_power_of_two_(align) && "align must be a power of 2");

    if (align < alignof(t_pool_free)) {
        align = alignof(t_pool_free);
    }

    assert(((uintptr_t)buffer) % align == 0 && "The buffer is not aligned");
    size_t align_chunk_size = align_up_(chunk_size, align);
    assert(buffer_size / align_chunk_size &&
           "There are no chunks after alignment");

    pool->buffer = buffer;
    pool->buffer_size = buffer_size;
    pool->chunk_size = align_chunk_size;
    pool->chunk_count = pool->buffer_size / pool->chunk_size;
    pool->head = NULL;
    pool_free_all(pool);
    assert(pool->head && "pool->head can not be NULL after setting it");
}

void *pool_alloc_no_zero(t_pool *pool) {
    assert(pool && "pool can not be NULL");
    assert(pool->buffer && "buffer can not be NULL");
    assert(pool->buffer_size && "buffer_size must be > 0");
    assert(pool->chunk_size >= sizeof(t_pool_free) &&
           "chunk_size must be >= sizeof(t_pool_free)");
    assert(pool->chunk_count && "pool->chunk_count must be > 0");

    if (!pool->head) {
        return NULL;
    }

    void *ptr = (void *)pool->head;
    pool->head = pool->head->next;
    return ptr;
}

void *pool_alloc(t_pool *pool) {
    assert(pool && "pool can not be NULL");
    assert(pool->buffer && "buffer can not be NULL");
    assert(pool->buffer_size && "buffer_size must be > 0");
    assert(pool->chunk_size >= sizeof(t_pool_free) &&
           "chunk_size must be >= sizeof(t_pool_free)");
    assert(pool->chunk_count && "pool->chunk_count must be > 0");

    void *ptr = pool_alloc_no_zero(pool);
    if (!ptr) {
        return NULL;
    }

    (void)memset(ptr, 0, pool->chunk_size);
    return ptr;
}

size_t pool_chunks(t_pool *pool) {
    assert(pool && "pool can not be NULL");

    return pool->chunk_count;
}

void pool_free(t_pool *pool, void *ptr) {
    assert(pool && "pool can not be NULL");
    assert(pool->buffer && "buffer can not be NULL");
    assert(pool->buffer_size && "buffer_size must be > 0");
    assert(pool->chunk_size >= sizeof(t_pool_free) &&
           "chunk_size must be >= sizeof(t_pool_free)");
    assert(pool->chunk_count && "pool->chunk_count must be > 0");

    if (!ptr) {
        return;
    }

    uintptr_t uptr = (uintptr_t)ptr;
    uintptr_t start_buffer = (uintptr_t)pool->buffer;
    uintptr_t end_buffer =
        (uintptr_t)(pool->buffer + pool->chunk_count * pool->chunk_size);
    if (uptr < start_buffer || uptr >= end_buffer) {
        assert(false && "pointer was not alloced via this pool");
        return;
    }

    if ((uptr - start_buffer) % pool->chunk_size != 0) {
        assert(false && "pointer is not the start of a chunk of this pool");
        return;
    }

    t_pool_free *node = (t_pool_free *)ptr;
    node->next = pool->head;
    pool->head = node;
}

void pool_free_all(t_pool *pool) {
    assert(pool && "pool can not be NULL");
    assert(pool->buffer && "buffer can not be NULL");
    assert(pool->buffer_size && "buffer_size must be > 0");
    assert(pool->chunk_size >= sizeof(t_pool_free) &&
           "chunk_size must be >= sizeof(t_pool_free)");
    assert(pool->chunk_count && "pool->chunk_count must be > 0");

    pool->head = (t_pool_free *)pool->buffer;
    for (size_t index = 0; index < pool->chunk_count; index++) {
        t_pool_free *node =
            (t_pool_free *)(pool->buffer + index * pool->chunk_size);

        if (index + 1 < pool->chunk_count) {
            node->next =
                (t_pool_free *)(pool->buffer + (index + 1) * pool->chunk_size);
        } else {
            node->next = NULL;
        }
    }
}

static bool is_power_of_two_(size_t x) {
    return (x & (x - 1)) == 0;
}

static size_t align_up_(size_t chunk_size, size_t align) {
    if (align) {
        return (chunk_size + align - 1) & ~(align - 1);
    }

    return chunk_size;
}
#endif // !C_POOL_IMPLEMENTATION

#endif // !POOL_H
