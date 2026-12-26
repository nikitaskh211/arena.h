#ifndef PAGED_ARENA_H
#define PAGED_ARENA_H

#include <stddef.h>

typedef struct paged_arena paged_arena_t;

paged_arena_t *paged_arena_create(size_t reserve_size, size_t commit_size);
void paged_arena_destroy(paged_arena_t *arena);
void *paged_arena_push_impl(paged_arena_t *arena, size_t size, int zeroed);
size_t paged_arena_position(paged_arena_t *arena);
void *paged_arena_array_impl(paged_arena_t *arena, size_t element_size, size_t count, int zeroed);
void paged_arena_pop_to(paged_arena_t *arena, size_t position);
void paged_arena_reset(paged_arena_t *arena);
int paged_arena_trim(paged_arena_t *arena);

#define paged_arena_push(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 1))
#define paged_arena_push_nz(arena, T) ((T *)paged_arena_push_impl((arena), sizeof(T), 0))
#define paged_arena_array(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 1))
#define paged_arena_array_nz(arena, T, n) ((T *)paged_arena_array_impl((arena), sizeof(T), (n), 0))

#endif // !PAGED_ARENA_H