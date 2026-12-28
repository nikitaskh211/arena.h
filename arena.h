#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

typedef struct arena_s arena_t;

[[nodiscard]] arena_t *arena_create(size_t capacity);
void arena_destroy(arena_t *arena);
[[nodiscard]] void *arena_push_impl(arena_t *arena, size_t size, size_t alignment, bool zeroed);
bool arena_trim(arena_t *arena);
[[nodiscard]] void *arena_array_impl(arena_t *arena, size_t element_size, size_t alignment, size_t count, bool zeroed);
[[nodiscard]] size_t arena_position(const arena_t *arena);
void arena_pop_to(arena_t *arena, size_t position);
void arena_reset(arena_t *arena);
[[nodiscard]] void *arena_memdup(arena_t *arena, const void *source, size_t size);

#define arena_push(arena, T) ((T *)arena_push_impl((arena), sizeof(T), alignof(T), true))
#define arena_push_nz(arena, T) ((T *)arena_push_impl((arena), sizeof(T), alignof(T), false))
#define arena_array(arena, T, n) ((T *)arena_array_impl((arena), sizeof(T), alignof(T), (n), true))
#define arena_array_nz(arena, T, n) ((T *)arena_array_impl((arena), sizeof(T), alignof(T), (n), false))

#endif // !ARENA_H