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

typedef paged_arena_t arena_t;
static inline arena_t *arena_create(size_t size) { return paged_arena_create((size), ARENA_DEFAULT_COMMIT); }
static inline void arena_destroy(arena_t *arena) { paged_arena_destroy(arena); }
#define arena_push(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 1))
#define arena_push_nz(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 0))
#define arena_array(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 1))
#define arena_array_nz(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 0))
static inline size_t arena_position(arena_t *arena) { return paged_arena_position(arena); }
static inline void arena_pop_to(arena_t *arena, size_t position) { paged_arena_pop_to(arena, position); }
static inline void arena_reset(arena_t *arena) { paged_arena_reset(arena); }
static inline int arena_trim(arena_t *arena) { return paged_arena_trim(arena); }

#else

#include "./generic_arena.h"

typedef generic_arena_t arena_t;
static inline arena_t *arena_create(size_t size) { return generic_arena_create(size); };
static inline void arena_destroy(arena_t *arena) { generic_arena_destroy(arena); }
#define arena_push(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 1))
#define arena_push_nz(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 0))
#define arena_array(arena, T, n) ((T *)generic_arena_array_impl((arena), sizeof(T), (n), 1))
#define arena_array_nz(arena, T, n) ((T *)generic_arena_array_impl((arena), sizeof(T), (n), 0))
static inline size_t arena_position(arena_t *arena) { return generic_arena_position(arena); }
static inline void arena_pop_to(arena_t *arena, size_t position) { generic_arena_pop_to(arena, position); }
static inline void arena_reset(arena_t *arena) { generic_arena_reset(arena); }
static inline int arena_trim(arena_t *arena)
{
    (void)arena;
    return 1;
}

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