#include <stdio.h>
#include <string.h>

#include "../arena.h"

int main(void)
{
    arena_t *arena = arena_create(KiB(1));
    if (!arena)
    {
        return 1;
    }

    printf("Start position: %zu\n", arena_position(arena));

    const char *hello = "Hello, World!";
    char *copy = arena_memdup(arena, hello, strlen(hello) + 1);
    if (!copy)
    {
        arena_destroy(arena);
        return 1;
    }

    printf("%s\n", copy);
    printf("End position: %zu\n", arena_position(arena));

    arena_reset(arena);
    printf("After reset: %zu\n", arena_position(arena));

    arena_destroy(arena);
    return 0;
}