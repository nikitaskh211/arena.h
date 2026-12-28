#define _DEFAULT_SOURCE

#include <stdint.h>
#include <stdlib.h>

#include "./arena.h"

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

#define ARENA_START_POSITION (sizeof(arena_t))

#ifdef USE_PAGED_ARENAS

#define ALIGN_UP_POW2(n, p) (((size_t)(n) + (size_t)(p) - 1) & (~((size_t)(p) - 1)))

#ifndef ARENA_DEFAULT_COMMIT
#define ARENA_DEFAULT_COMMIT KiB(64)
#endif

struct arena_s
{
    size_t reserve_size;
    size_t commit_size;
    size_t position;
    size_t commit_position;
    /**
     * Memory layout of the paged 'arena' structure:
     * +--------------+-------------+----------+-----------------+
     * | reserve_size | commit_size | position | commit_position |
     * +--------------+-------------+----------+-----------------+
     * ^              ^             ^          ^                 ^
     * |              |             |          |                 |
     * 0  sizeof(size_t)  2*sizeof(size_t)  3*sizeof(size_t)  4*sizeof(size_t)
     */
};

#ifdef _WIN32

#include <Windows.h>

static int os_get_page_size(void)
{
    SYSTEM_INFO system_info = {0};
    GetSystemInfo(&system_info);
    return system_info.dwPageSize;
}

static void *os_memory_reserve(size_t size)
{
    return VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
}

static int os_memory_commit(void *pointer, size_t size)
{
    void *out = VirtualAlloc(pointer, size, MEM_COMMIT, PAGE_READWRITE);
    return out != nullptr;
}

static int os_memory_decommit(void *pointer, size_t size)
{
    return VirtualFree(pointer, size, MEM_DECOMMIT);
}

static int os_memory_release(void *pointer, size_t size)
{
    (void)size;
    return VirtualFree(pointer, 0, MEM_RELEASE);
}

#elif defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__)

#include <sys/mman.h>
#include <unistd.h>

static int os_get_page_size(void)
{
    return (int)sysconf(_SC_PAGESIZE);
}

static void *os_memory_reserve(size_t size)
{
    void *out = mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    return out == MAP_FAILED ? nullptr : out;
}

static int os_memory_commit(void *pointer, size_t size)
{
    return mprotect(pointer, size, PROT_READ | PROT_WRITE) == 0;
}

static int os_memory_decommit(void *pointer, size_t size)
{
    void *out = mmap(pointer, size, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
    return out != MAP_FAILED;
}

static int os_memory_release(void *pointer, size_t size)
{
    return munmap(pointer, size) == 0;
}

#else

#error "paged arena: unsupported platform"

#endif

static arena_t *arena_create_impl(size_t reserve_size, size_t commit_size)
{
    if (reserve_size == 0 || commit_size == 0)
    {
        return nullptr;
    }
    size_t page_size = (size_t)os_get_page_size();
    if (reserve_size > SIZE_MAX - ARENA_START_POSITION - page_size)
    {
        return nullptr;
    }
    reserve_size = ALIGN_UP_POW2(ARENA_START_POSITION + reserve_size, page_size);
    commit_size = MIN(commit_size, reserve_size);
    commit_size = ALIGN_UP_POW2(commit_size, page_size);
    /**
     * Memory layout of the paged 'arena' byte-array:
     * +--------------+-------------+----------+-----------------+--------------------------------------+
     * | reserve_size | commit_size | position | commit_position | generic free memory block            |
     * +--------------+-------------+----------+-----------------+--------------------------------------+
     * ^              ^             ^          ^                 ^                                      ^
     * |              |             |          |                 |                                      |
     * 0  sizeof(size_t)  2*sizeof(size_t)  3*sizeof(size_t)  4*sizeof(size_t)  4*sizeof(size_t) + reserve_size
     */
    arena_t *arena = os_memory_reserve(reserve_size);
    if (!arena)
    {
        return nullptr;
    }
    if (!os_memory_commit(arena, commit_size))
    {
        os_memory_release(arena, reserve_size);
        return nullptr;
    }
    arena->reserve_size = reserve_size;
    arena->commit_size = commit_size;
    arena->position = ARENA_START_POSITION;
    arena->commit_position = commit_size;
    return arena;
}

arena_t *arena_create(size_t size)
{
    return arena_create_impl((size), ARENA_DEFAULT_COMMIT);
}

void arena_destroy(arena_t *arena)
{
    if (arena)
    {
        os_memory_release(arena, arena->reserve_size);
    }
}

void *arena_push_impl(arena_t *arena, size_t size, size_t alignment, bool zeroed)
{
    size_t end = arena->reserve_size;
    uintptr_t address = (uintptr_t)arena + arena->position;
    size_t padding = (size_t)(0 - address) & (alignment - 1);
    size_t available = end - arena->position;
    if (padding > available || size > available - padding)
    {
        return nullptr;
    }
    size_t aligned_position = arena->position + padding;
    size_t new_position = aligned_position + size;
    if (new_position > arena->commit_position)
    {
        size_t new_commit_position = new_position;
        new_commit_position += arena->commit_size - 1;
        new_commit_position -= new_commit_position % arena->commit_size;
        new_commit_position = MIN(new_commit_position, arena->reserve_size);
        unsigned char *memory = (unsigned char *)arena + arena->commit_position;
        size_t commit_size = new_commit_position - arena->commit_position;
        if (!os_memory_commit(memory, commit_size))
        {
            return nullptr;
        }
        arena->commit_position = new_commit_position;
    }
    arena->position = new_position;
    unsigned char *out = (unsigned char *)arena + aligned_position;
    if (zeroed)
    {
        for (size_t element = 0; element < size; ++element)
        {
            out[element] = 0;
        }
    }
    return out;
}

bool arena_trim(arena_t *arena)
{
    size_t keep = arena->position + arena->commit_size - 1;
    keep -= keep % arena->commit_size;
    if (keep >= arena->commit_position)
    {
        return true;
    }
    unsigned char *memory = (unsigned char *)arena + keep;
    if (!os_memory_decommit(memory, arena->commit_position - keep))
    {
        return false;
    }
    arena->commit_position = keep;
    return true;
}

#else

struct arena_s
{
    size_t capacity;
    size_t position;
    /**
     * Memory layout of the 'arena' structure:
     * +----------+----------+
     * | capacity | position |
     * +----------+----------+
     * ^          ^          ^
     * |          |          |
     * 0  sizeof(size_t)  2*sizeof(size_t)
     */
};

arena_t *arena_create(size_t capacity)
{
    if (capacity == 0 || capacity > SIZE_MAX - ARENA_START_POSITION)
    {
        return nullptr;
    }
    /**
     * Memory layout of the 'arena' byte-array:
     * +----------+----------+--------------------------------------+
     * | capacity | position | generic free memory block            |
     * +----------+----------+--------------------------------------+
     * ^          ^          ^                                      ^
     * |          |          |                                      |
     * 0  sizeof(size_t)  2*sizeof(size_t)  2*sizeof(size_t) + capacity
     */
    arena_t *arena = (arena_t *)malloc(ARENA_START_POSITION + capacity);
    if (!arena)
    {
        return nullptr;
    }
    else
    {
        arena->capacity = capacity;
        arena->position = ARENA_START_POSITION;
    }
    return arena;
}

void arena_destroy(arena_t *arena)
{
    if (arena)
    {
        free(arena);
    }
}

void *arena_push_impl(arena_t *arena, size_t size, size_t alignment, bool zeroed)
{
    size_t end = ARENA_START_POSITION + arena->capacity;
    uintptr_t address = (uintptr_t)arena + arena->position;
    size_t padding = (size_t)(0 - address) & (alignment - 1);
    size_t available = end - arena->position;
    if (padding > available || size > available - padding)
    {
        return nullptr;
    }
    unsigned char *out = (unsigned char *)arena + arena->position + padding;
    arena->position += padding + size;
    if (zeroed)
    {
        for (size_t element = 0; element < size; ++element)
        {
            out[element] = 0;
        }
    }
    return out;
}

bool arena_trim(arena_t *arena)
{
    (void)arena;
    return true;
}

#endif

void *arena_array_impl(arena_t *arena, size_t element_size, size_t alignment, size_t count, bool zeroed)
{
    if (element_size && count > SIZE_MAX / element_size)
    {
        return nullptr;
    }
    return arena_push_impl(arena, count * element_size, alignment, zeroed);
}

size_t arena_position(const arena_t *arena)
{
    return arena->position;
}

static void arena_pop(arena_t *arena, size_t size)
{
    size = MIN(size, arena->position - ARENA_START_POSITION);
    arena->position -= size;
}

void arena_pop_to(arena_t *arena, size_t position)
{
    size_t size = position < arena->position ? arena->position - position : 0;
    arena_pop(arena, size);
}

void arena_reset(arena_t *arena)
{
    arena_pop_to(arena, ARENA_START_POSITION);
}

void *arena_memdup(arena_t *arena, const void *source, size_t size)
{
    void *copy = arena_array_impl(arena, sizeof(char), alignof(max_align_t), size, false);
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