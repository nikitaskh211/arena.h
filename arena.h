#ifndef ARENA_H
#define ARENA_H

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

#if defined(USE_PAGED_ARENAS)

#include "./paged_arena.h"

#ifndef ARENA_DEFAULT_COMMIT
#define ARENA_DEFAULT_COMMIT KiB(64)
#endif

#define arena_t paged_arena_t
#define arena_create(size) paged_arena_create((size), ARENA_DEFAULT_COMMIT)
#define arena_destroy paged_arena_destroy
#define arena_push paged_arena_push
#define arena_push_nz paged_arena_push_nz
#define arena_array paged_arena_array
#define arena_array_nz paged_arena_array_nz
#define arena_position paged_arena_position
#define arena_pop_to paged_arena_pop_to
#define arena_reset paged_arena_reset
#define arena_trim paged_arena_trim

#else

#include "./generic_arena.h"

#define arena_t generic_arena_t
#define arena_create generic_arena_create
#define arena_destroy generic_arena_destroy
#define arena_push generic_arena_push
#define arena_push_nz generic_arena_push_nz
#define arena_array generic_arena_array
#define arena_array_nz generic_arena_array_nz
#define arena_position generic_arena_position
#define arena_pop_to generic_arena_pop_to
#define arena_reset generic_arena_reset
#define arena_trim(arena) ((void)(arena), 1)

#endif

static inline void *arena_memdup(arena_t *arena, const void *source, size_t size)
{
    typedef unsigned char byte_t;
    void *copy = arena_array_nz(arena, byte_t, size);
    if (copy && size)
    {
        const byte_t *source_pointer = (const byte_t *)source;
        byte_t *destination_pointer = (byte_t *)copy;
        for (size_t element = 0; element < size; ++element)
        {
            destination_pointer[element] = source_pointer[element];
        }
    }
    return copy;
}

#endif // !ARENA_H