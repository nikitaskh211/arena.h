#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../arena.h"

static int failures = 0;

#define CHECK(cond)                                                \
    do                                                             \
    {                                                              \
        if (!(cond))                                               \
        {                                                          \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                            \
        }                                                          \
    } while (0)

static void test_alignment_and_zeroing(void)
{
    arena_t *a = arena_create(KiB(4));
    CHECK(a != NULL);
    if (!a)
        return;

    CHECK(arena_push(a, char) != NULL);
    int *n = arena_array(a, int, 100);
    CHECK(n != NULL && (uintptr_t)n % 16 == 0);
    for (int i = 0; n && i < 100; ++i)
        CHECK(n[i] == 0);
    arena_destroy(a);
}

static void test_limits(void)
{
    CHECK(arena_create(0) == NULL);
    CHECK(arena_create(SIZE_MAX) == NULL);

    arena_t *a = arena_create(KiB(4));
    CHECK(a != NULL);
    if (!a)
        return;

    CHECK(arena_array(a, int, SIZE_MAX) == NULL);
    CHECK(arena_array(a, char, KiB(4)) != NULL);
    arena_destroy(a);
}

static void test_rewind_and_trim(void)
{
    arena_t *a = arena_create(MiB(1));
    CHECK(a != NULL);
    if (!a)
        return;

    size_t start = arena_position(a);
    char *first = arena_array(a, char, KiB(512));
    CHECK(first != NULL);
    if (first)
        memset(first, 1, KiB(512));

    arena_reset(a);
    CHECK(arena_position(a) == start);
    CHECK(arena_trim(a));

    char *second = arena_array(a, char, KiB(512));
    CHECK(second == first);
    CHECK(second && second[KiB(512) - 1] == 0);

    size_t mark = arena_position(a);
    CHECK(arena_memdup(a, "abc", 4) != NULL);
    arena_pop_to(a, mark);
    CHECK(arena_position(a) == mark);
    arena_destroy(a);
}

int main(void)
{
    test_alignment_and_zeroing();
    test_limits();
    test_rewind_and_trim();

    printf("%s\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED");
    return failures != 0;
}