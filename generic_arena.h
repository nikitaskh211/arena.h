#ifndef GENERIC_ARENA_H
#define GENERIC_ARENA_H

#include <stddef.h>

typedef struct generic_arena
{
    size_t capacity;
    size_t position;
    /**
     * Memory layout of the 'generic_arena' structure:
     * +----------+----------+
     * | capacity | position |
     * +----------+----------+
     * ^          ^          ^
     * |          |          |
     * 0  sizeof(size_t)  2*sizeof(size_t)
     */
} generic_arena_t;

#define GENERIC_ARENA_START_POSITION (sizeof(generic_arena_t))
#define GENERIC_ARENA_ALIGN (sizeof(void *))

generic_arena_t *generic_arena_create(size_t capacity);
void generic_arena_destroy(generic_arena_t *arena);
void *generic_arena_push_impl(generic_arena_t *arena, size_t size, int zeroed);
void generic_arena_pop(generic_arena_t *arena, size_t size);
void generic_arena_pop_to(generic_arena_t *arena, size_t position);
void generic_arena_reset(generic_arena_t *arena);

#define generic_arena_push(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 1))
#define generic_arena_push_non_zeroed(arena, T) ((T *)generic_arena_push_impl((arena), sizeof(T), 0))
#define generic_arena_array(arena, T, n) ((T *)generic_arena_push_impl((arena), (n) * sizeof(T), 1))
#define generic_arena_array_non_zeroed(arena, T, n) ((T *)generic_arena_push_impl((arena), (n) * sizeof(T), 0))

#endif // !GENERIC_ARENA_H