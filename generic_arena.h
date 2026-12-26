#ifndef GENERIC_ARENA_H
#define GENERIC_ARENA_H

#include <stddef.h>

typedef struct generic_arena generic_arena_t;

generic_arena_t *generic_arena_create(size_t capacity);
void generic_arena_destroy(generic_arena_t *arena);
void *generic_arena_push_impl(generic_arena_t *arena, size_t size, int zeroed);
void *generic_arena_array_impl(generic_arena_t *arena, size_t element_size, size_t count, int zeroed);
size_t generic_arena_position(generic_arena_t *arena);
void generic_arena_pop_to(generic_arena_t *arena, size_t position);
void generic_arena_reset(generic_arena_t *arena);

#endif // !GENERIC_ARENA_H