# carena

![tests](https://github.com/nikitaskh211/carena/actions/workflows/test.yml/badge.svg)

A small arena ([region-based](https://en.wikipedia.org/wiki/Region-based_memory_management)) allocator in C23 (previous [version](https://github.com/nikitaskh211/carena/releases/tag/v1.1.0) supports C11). Allocate many objects, free them all at once. Two files, two backends (malloc or virtual memory), one API.

```c
#include <stdio.h>
#include <string.h>
#include "arena.h"

int main(void)
{
    arena_t *arena = arena_create(KiB(64));
    if (!arena)
        return 1;

    int *numbers = arena_array(arena, int, 100); /* zeroed */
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
gcc -std=c2x main.c arena.c                        # malloc backend
gcc -std=c2x -DUSE_PAGED_ARENAS main.c arena.c     # virtual memory backend
```

Requires GCC or Clang with C23 support (older versions spell the flag `-std=c2x`). MSVC is not supported.

### Options

Set these when compiling `arena.c`:

| Macro | Default | Meaning |
|---|---|---|
| `ARENA_ALIGN_POWER` | `4` | alignment is `2^ARENA_ALIGN_POWER` bytes |
| `ARENA_DEFAULT_COMMIT` | `KiB(64)` | commit step of the paged backend |

```sh
gcc -std=c2x -DARENA_ALIGN_POWER=5 main.c arena.c
```

## API

| Call | What it does |
|---|---|
| `arena_create(capacity)` | new arena holding `capacity` bytes, or `nullptr` |
| `arena_destroy(a)` | free the arena and everything in it |
| `arena_push(a, T)` | one zeroed `T`, or `nullptr` |
| `arena_array(a, T, n)` | zeroed array of `n` elements, or `nullptr` |
| `arena_push_nz`, `arena_array_nz` | same, without zeroing |
| `arena_memdup(a, src, size)` | copy `size` bytes into the arena, or `nullptr` |
| `arena_position(a)` | current position, to pass to `arena_pop_to` |
| `arena_pop_to(a, pos)` | release everything allocated after `pos` |
| `arena_reset(a)` | release all allocations, keep the arena |
| `arena_trim(a)` | return unused pages to the OS; returns `false` on failure (no-op in the malloc backend) |

Alignment padding counts against `capacity`.

## Limitations

- Capacity is fixed at creation; the arena does not grow past it.
- A single allocation cannot be freed or resized on its own.
- One backend per build.

## Examples

See the `examples/` directory. Build and run from the project root:

```sh
gcc -std=c2x examples/1_dynamic_hello_world.c arena.c -o example
./example
```

## Tests

Generic version:
```sh
gcc -std=c2x tests/arena_test.c arena.c -o arena_test
./arena_test
```

Paged version:
```sh
gcc -std=c2x -DUSE_PAGED_ARENAS tests/arena_test.c arena.c -o arena_test
./arena_test
```

## Operating Systems

Both backends are tested with GitHub Actions on Ubuntu, Windows, macOS and FreeBSD (in a virtual machine).

## Rules

- Allocations return `nullptr` on failure.
- Pointers become invalid after `arena_pop_to`, `arena_reset` or `arena_destroy`.
- Results are aligned to 16 bytes by default (see `ARENA_ALIGN_POWER`).
- Not thread-safe: use one arena per thread.

## Which backend?

Use the default one if you know roughly how much memory you need. Use the paged one if the upper limit is large and unknown: it reserves address space and commits memory as you go.

## License

MIT