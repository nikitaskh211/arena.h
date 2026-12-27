#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

#if defined(USE_PAGED_ARENAS)

#ifndef ARENA_DEFAULT_COMMIT
#define ARENA_DEFAULT_COMMIT KiB(64)
#endif

typedef struct paged_arena paged_arena_t;

paged_arena_t *paged_arena_create(size_t reserve_size, size_t commit_size);
void paged_arena_destroy(paged_arena_t *arena);
void *paged_arena_push_impl(paged_arena_t *arena, size_t size, int zeroed);
size_t paged_arena_position(const paged_arena_t *arena);
void *paged_arena_array_impl(paged_arena_t *arena, size_t element_size, size_t count, int zeroed);
void paged_arena_pop_to(paged_arena_t *arena, size_t position);
void paged_arena_reset(paged_arena_t *arena);
int paged_arena_trim(paged_arena_t *arena);

typedef paged_arena_t arena_t;
static inline arena_t *arena_create(size_t size) { return paged_arena_create((size), ARENA_DEFAULT_COMMIT); }
static inline void arena_destroy(arena_t *arena) { paged_arena_destroy(arena); }
#define arena_push(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 1))
#define arena_push_nz(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 0))
#define arena_array(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 1))
#define arena_array_nz(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 0))
static inline size_t arena_position(const arena_t *arena) { return paged_arena_position(arena); }
static inline void arena_pop_to(arena_t *arena, size_t position) { paged_arena_pop_to(arena, position); }
static inline void arena_reset(arena_t *arena) { paged_arena_reset(arena); }
static inline int arena_trim(arena_t *arena) { return paged_arena_trim(arena); }

#else

typedef struct generic_arena generic_arena_t;

generic_arena_t *generic_arena_create(size_t capacity);
void generic_arena_destroy(generic_arena_t *arena);
void *generic_arena_push_impl(generic_arena_t *arena, size_t size, int zeroed);
void *generic_arena_array_impl(generic_arena_t *arena, size_t element_size, size_t count, int zeroed);
size_t generic_arena_position(const generic_arena_t *arena);
void generic_arena_pop_to(generic_arena_t *arena, size_t position);
void generic_arena_reset(generic_arena_t *arena);

typedef generic_arena_t arena_t;
static inline arena_t *arena_create(size_t size) { return generic_arena_create(size); }
static inline void arena_destroy(arena_t *arena) { generic_arena_destroy(arena); }
#define arena_push(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 1))
#define arena_push_nz(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 0))
#define arena_array(arena, T, n) ((T *)generic_arena_array_impl((arena), sizeof(T), (n), 1))
#define arena_array_nz(arena, T, n) ((T *)generic_arena_array_impl((arena), sizeof(T), (n), 0))
static inline size_t arena_position(const arena_t *arena) { return generic_arena_position(arena); }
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