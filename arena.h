#ifndef ARENA_H
#define ARENA_H

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

#include "./generic_arena.h"

#if defined(USE_GENERIC_ARENAS)

#define arena_t generic_arena_t
#define ARENA_START_POSITION GENERIC_ARENA_START_POSITION
#define ARENA_ALIGN GENERIC_ARENA_ALIGN
#define arena_create generic_arena_create
#define arena_destroy generic_arena_destroy
#define arena_push generic_arena_push
#define arena_push_non_zeroed generic_arena_push_non_zeroed
#define arena_array generic_arena_array
#define arena_array_non_zeroed generic_arena_array_non_zeroed
#define arena_pop generic_arena_pop
#define arena_pop_to generic_arena_pop_to
#define arena_reset generic_arena_reset

#endif

#endif // !ARENA_H