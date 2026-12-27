# carena

A small arena (region-based) allocator in C11. Allocate many objects, free them all at once.

```c
#include <stdio.h>
#include <string.h>
#include "arena.h"

int main(void)
{
    arena_t *arena = arena_create(KiB(64));
    if (!arena)
        return 1;

    int *numbers = arena_array(arena, int, 100);              /* zeroed */
    char *name = arena_memdup(arena, "carena", strlen("carena") + 1);

    if (numbers && name)
    {
        numbers[0] = 42;
        printf("%s %d\n", name, numbers[0]);
    }

    arena_destroy(arena); /* frees numbers and name */
    return 0;
}
```

## Usage

Copy `arena.h` and `arena.c` into your project and compile:

```sh
gcc -std=c11 main.c arena.c                        # malloc backend
gcc -std=c11 -DUSE_PAGED_ARENAS main.c arena.c     # virtual memory backend
```

Define the flag for every file in the build, not in a single source file.

## API

| Call | What it does |
|---|---|
| `arena_create(size)` / `arena_destroy(a)` | create or free an arena |
| `arena_push(a, T)` | one zeroed `T` |
| `arena_array(a, T, n)` | zeroed array of `n` elements |
| `arena_push_nz`, `arena_array_nz` | same, without zeroing |
| `arena_memdup(a, src, size)` | copy bytes into the arena |
| `arena_position(a)` / `arena_pop_to(a, pos)` | save and rewind |
| `arena_reset(a)` | free everything, keep the memory |
| `arena_trim(a)` | return unused pages (paged only) |

## Examples

See the `examples/` directory. Build and run from the project root:

```sh
gcc -std=c11 examples/1_dynamic_hello_world.c arena.c -o example
./example
```

## Operating Systems

Tested on Windows 11 and Debian Linux. macOS and FreeBSD use the same virtual memory code as Linux but have not been tested.

## Rules

- Allocations return `NULL` on failure.
- Pointers become invalid after `arena_pop_to`, `arena_reset` or `arena_destroy`.
- Results are aligned to 16 bytes; stricter alignment is not supported.
- Not thread-safe: use one arena per thread.

## Which backend?

Use the default one if you know roughly how much memory you need. Use the paged one if the upper limit is large and unknown: it reserves address space and commits memory as you go.

## License

MIT