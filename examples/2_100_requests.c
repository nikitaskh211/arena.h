#include <stdio.h>

#include "../arena.h"

int main(void)
{
    arena_t *arena = arena_create(KiB(1));
    if (!arena)
    {
        return 1;
    }

    for (int i = 1; i <= 100; ++i)
    {
        size_t mark = arena_position(arena);

        char *line = arena_array_nz(arena, char, 64);
        if (!line)
        {
            break;
        }
        snprintf(line, 64, "request %d handled", i);
        puts(line);

        arena_pop_to(arena, mark);
    }

    arena_destroy(arena);
    return 0;
}