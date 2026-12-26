#include <stdint.h>
#include <stdlib.h>

#include "./generic_arena.h"

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

#define ALIGN_UP_POW2(n, p) (((size_t)(n) + (size_t)(p) - 1) & (~((size_t)(p) - 1)))

struct generic_arena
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
};

#define GENERIC_ARENA_START_POSITION (sizeof(generic_arena_t))
#define GENERIC_ARENA_ALIGN (sizeof(void *))

generic_arena_t *generic_arena_create(size_t capacity)
{
    if (capacity > SIZE_MAX - GENERIC_ARENA_START_POSITION)
    {
        return NULL;
    }
    /**
     * Memory layout of the 'arena' byte-array:
     * +----------+----------+--------------------------------------+
     * | capacity | position | generic free memory block            |
     * +----------+----------+--------------------------------------+
     * ^          ^          ^                                      ^
     * |          |          |                                      |
     * 0  sizeof(size_t)  2*sizeof(size_t)  2*sizeof(size_t) + capacity
     */
    generic_arena_t *arena = (generic_arena_t *)malloc(GENERIC_ARENA_START_POSITION + capacity);
    if (!arena)
    {
        return NULL;
    }
    else
    {
        arena->capacity = capacity;
        arena->position = GENERIC_ARENA_START_POSITION;
    }
    return arena;
}

void generic_arena_destroy(generic_arena_t *arena)
{
    if (arena)
    {
        free(arena);
    }
}

void *generic_arena_push_impl(generic_arena_t *arena, size_t size, int zeroed)
{
    size_t end = GENERIC_ARENA_START_POSITION + arena->capacity;
    size_t aligned_position = ALIGN_UP_POW2(arena->position, GENERIC_ARENA_ALIGN);
    if (aligned_position > end || size > end - aligned_position)
    {
        return NULL;
    }
    arena->position = aligned_position + size;
    unsigned char *out = (unsigned char *)arena + aligned_position;
    if (zeroed)
    {
        for (size_t element = 0; element < size; ++element)
        {
            out[element] = 0;
        }
    }
    return out;
}

void *generic_arena_array_impl(generic_arena_t *arena, size_t element_size, size_t count, int zeroed)
{
    if (element_size && count > SIZE_MAX / element_size)
    {
        return NULL;
    }
    return generic_arena_push_impl(arena, count * element_size, zeroed);
}

size_t generic_arena_position(generic_arena_t *arena)
{
    return arena->position;
}

static void generic_arena_pop(generic_arena_t *arena, size_t size)
{
    size = MIN(size, arena->position - GENERIC_ARENA_START_POSITION);
    arena->position -= size;
}

void generic_arena_pop_to(generic_arena_t *arena, size_t position)
{
    size_t size = position < arena->position ? arena->position - position : 0;
    generic_arena_pop(arena, size);
}

void generic_arena_reset(generic_arena_t *arena)
{
    generic_arena_pop_to(arena, GENERIC_ARENA_START_POSITION);
}