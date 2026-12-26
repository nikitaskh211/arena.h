#ifndef PAGED_ARENA_H
#define PAGED_ARENA_H

#include <stddef.h>

typedef struct paged_arena
{
    size_t reserve_size;
    size_t commit_size;
    size_t position;
    size_t commit_position;
    /**
     * Memory layout of the 'paged_arena' structure:
     * +--------------+-------------+----------+-----------------+
     * | reserve_size | commit_size | position | commit_position |
     * +--------------+-------------+----------+-----------------+
     * ^              ^             ^          ^                 ^
     * |              |             |          |                 |
     * 0  sizeof(size_t)  2*sizeof(size_t)  3*sizeof(size_t)  4*sizeof(size_t)
     */
} paged_arena_t;

#define PAGED_ARENA_START_POSITION (sizeof(paged_arena_t))
#define PAGED_ARENA_ALIGN (sizeof(void *))

int os_get_page_size(void);

void *os_memory_reserve(size_t size);
int os_memory_commit(void *pointer, size_t size);
int os_memory_decommit(void *pointer, size_t size);
int os_memory_release(void *pointer, size_t size);

paged_arena_t *paged_arena_create(size_t reserve_size, size_t commit_size);
void paged_arena_destroy(paged_arena_t *arena);
void *paged_arena_push_impl(paged_arena_t *arena, size_t size, int zeroed);

#endif // !PAGED_ARENA_H