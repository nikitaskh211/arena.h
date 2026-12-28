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
    CHECK(a != nullptr);
    if (!a)
        return;

    CHECK(arena_push(a, char) != nullptr);
    int *n = arena_array(a, int, 100);
    CHECK(n != nullptr && (uintptr_t)n % alignof(int) == 0);
    for (int i = 0; n && i < 100; ++i)
        CHECK(n[i] == 0);
    arena_destroy(a);
}

static void test_limits(void)
{
    CHECK(arena_create(0) == nullptr);
    CHECK(arena_create(SIZE_MAX) == nullptr);

    arena_t *a = arena_create(KiB(4));
    CHECK(a != nullptr);
    if (!a)
        return;

    CHECK(arena_array(a, int, SIZE_MAX) == nullptr);
    CHECK(arena_array(a, char, KiB(4)) != nullptr);
    arena_destroy(a);
}

static void test_rewind_and_trim(void)
{
    arena_t *a = arena_create(MiB(1));
    CHECK(a != nullptr);
    if (!a)
        return;

    size_t start = arena_position(a);
    char *first = arena_array(a, char, KiB(512));
    CHECK(first != nullptr);
    if (first)
        memset(first, 1, KiB(512));

    arena_reset(a);
    CHECK(arena_position(a) == start);
    CHECK(arena_trim(a));

    char *second = arena_array(a, char, KiB(512));
    CHECK(second == first);
    CHECK(second && second[KiB(512) - 1] == 0);

    size_t mark = arena_position(a);
    (void)arena_push(a, char);
    void *copy = arena_memdup(a, "abc", 4);
    CHECK(copy != nullptr && (uintptr_t)copy % alignof(max_align_t) == 0);
    arena_pop_to(a, mark);
    CHECK(arena_position(a) == mark);
    arena_destroy(a);
}

static void test_wide_alignment(void)
{
    arena_t *a = arena_create(MiB(1));
    CHECK(a != nullptr);
    if (!a)
        return;

    typedef struct
    {
        alignas(64) char data[64];
    } wide_t;

    (void)arena_push(a, char);
    wide_t *w = arena_push(a, wide_t);
    CHECK(w != nullptr && (uintptr_t)w % 64 == 0);
    arena_destroy(a);
}

int main(void)
{
    test_alignment_and_zeroing();
    test_limits();
    test_rewind_and_trim();
    test_wide_alignment();

    printf("%s\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED");
    return failures != 0;
}