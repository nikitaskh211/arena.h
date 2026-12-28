#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

typedef struct arena_s arena_t;

[[nodiscard]] arena_t *arena_create(size_t capacity);
void arena_destroy(arena_t *arena);
[[nodiscard]] void *arena_push_impl(arena_t *arena, size_t size, bool zeroed);
bool arena_trim(arena_t *arena);
[[nodiscard]] void *arena_array_impl(arena_t *arena, size_t element_size, size_t count, bool zeroed);
[[nodiscard]] size_t arena_position(const arena_t *arena);
void arena_pop_to(arena_t *arena, size_t position);
void arena_reset(arena_t *arena);

#define arena_push(arena, T) ((T *)arena_push_impl((arena), sizeof(T), true))
#define arena_push_nz(arena, T) ((T *)arena_push_impl((arena), sizeof(T), false))
#define arena_array(arena, T, n) ((T *)arena_array_impl((arena), sizeof(T), (n), true))
#define arena_array_nz(arena, T, n) ((T *)arena_array_impl((arena), sizeof(T), (n), false))

[[nodiscard]] static inline void *arena_memdup(arena_t *arena, const void *source, size_t size)
{
    void *copy = arena_array_nz(arena, char, size);
    if (copy && size)
    {
        const char *source_pointer = (const char *)source;
        char *destination_pointer = (char *)copy;
        for (size_t element = 0; element < size; ++element)
        {
            destination_pointer[element] = source_pointer[element];
        }
    }
    return copy;
}

#endif // !ARENA_H