#define _DEFAULT_SOURCE

#include <stdint.h>
#include <stdlib.h>

#include "./arena.h"

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

#if defined(USE_PAGED_ARENAS)

#define ALIGN_UP_POW2(n, p) (((size_t)(n) + (size_t)(p) - 1) & (~((size_t)(p) - 1)))

struct paged_arena
{
    size_t reserve_size;
    size_t commit_size;
    size_t position;
    size_t commit_position;
    /**
     * Memory layout of the 'paged_arena' structure:
     * +--------------+-------------+----------+-----------------+
     * | reserve_size | commit_size | position | commit_position |
     * +--------------+-------------+----------+-----------------+
     * ^              ^             ^          ^                 ^
     * |              |             |          |                 |
     * 0  sizeof(size_t)  2*sizeof(size_t)  3*sizeof(size_t)  4*sizeof(size_t)
     */
};

#define PAGED_ARENA_START_POSITION (sizeof(paged_arena_t))
#define PAGED_ARENA_ALIGN 16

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
    return out != NULL;
}

static int os_memory_decommit(void *pointer, size_t size)
{
    return VirtualFree(pointer, size, MEM_DECOMMIT);
}

static int os_memory_release(void *pointer, size_t size)
{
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
    return out == MAP_FAILED ? NULL : out;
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

#error "paged_arena: unsupported platform"

#endif

paged_arena_t *paged_arena_create(size_t reserve_size, size_t commit_size)
{
    if (reserve_size == 0 || commit_size == 0)
    {
        return NULL;
    }
    size_t page_size = (size_t)os_get_page_size();
    if (reserve_size > SIZE_MAX - PAGED_ARENA_START_POSITION - page_size)
    {
        return NULL;
    }
    reserve_size = ALIGN_UP_POW2(PAGED_ARENA_START_POSITION + reserve_size, page_size);
    commit_size = MIN(commit_size, reserve_size);
    commit_size = ALIGN_UP_POW2(commit_size, page_size);
    /**
     * Memory layout of the 'arena' byte-array:
     * +--------------+-------------+----------+-----------------+--------------------------------------+
     * | reserve_size | commit_size | position | commit_position | generic free memory block            |
     * +--------------+-------------+----------+-----------------+--------------------------------------+
     * ^              ^             ^          ^                 ^                                      ^
     * |              |             |          |                 |                                      |
     * 0  sizeof(size_t)  2*sizeof(size_t)  3*sizeof(size_t)  4*sizeof(size_t)  4*sizeof(size_t) + reserve_size
     */
    paged_arena_t *arena = os_memory_reserve(reserve_size);
    if (!arena)
    {
        return NULL;
    }
    if (!os_memory_commit(arena, commit_size))
    {
        os_memory_release(arena, reserve_size);
        return NULL;
    }
    arena->reserve_size = reserve_size;
    arena->commit_size = commit_size;
    arena->position = PAGED_ARENA_START_POSITION;
    arena->commit_position = commit_size;
    return arena;
}

void paged_arena_destroy(paged_arena_t *arena)
{
    if (arena)
    {
        os_memory_release(arena, arena->reserve_size);
    }
}

void *paged_arena_push_impl(paged_arena_t *arena, size_t size, int zeroed)
{
    size_t end = arena->reserve_size;
    size_t aligned_position = ALIGN_UP_POW2(arena->position, PAGED_ARENA_ALIGN);
    if (aligned_position > end || size > end - aligned_position)
    {
        return NULL;
    }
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
            return NULL;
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

void *paged_arena_array_impl(paged_arena_t *arena, size_t element_size, size_t count, int zeroed)
{
    if (element_size && count > SIZE_MAX / element_size)
    {
        return NULL;
    }
    return paged_arena_push_impl(arena, count * element_size, zeroed);
}

size_t paged_arena_position(const paged_arena_t *arena)
{
    return arena->position;
}

static void paged_arena_pop(paged_arena_t *arena, size_t size)
{
    size = MIN(size, arena->position - PAGED_ARENA_START_POSITION);
    arena->position -= size;
}

void paged_arena_pop_to(paged_arena_t *arena, size_t position)
{
    size_t size = position < arena->position ? arena->position - position : 0;
    paged_arena_pop(arena, size);
}

void paged_arena_reset(paged_arena_t *arena)
{
    paged_arena_pop_to(arena, PAGED_ARENA_START_POSITION);
}

int paged_arena_trim(paged_arena_t *arena)
{
    size_t keep = arena->position + arena->commit_size - 1;
    keep -= keep % arena->commit_size;
    if (keep >= arena->commit_position)
    {
        return 1;
    }
    unsigned char *memory = (unsigned char *)arena + keep;
    if (!os_memory_decommit(memory, arena->commit_position - keep))
    {
        return 0;
    }
    arena->commit_position = keep;
    return 1;
}

#else

struct generic_arena
{
    size_t capacity;
    size_t position;
    /**
     * Memory layout of the 'generic_arena' structure:
     * +----------+----------+
     * | capacity | position |
     * +----------+----------+
     * ^          ^          ^
     * |          |          |
     * 0  sizeof(size_t)  2*sizeof(size_t)
     */
};

#define GENERIC_ARENA_START_POSITION (sizeof(generic_arena_t))
#define GENERIC_ARENA_ALIGN 16

generic_arena_t *generic_arena_create(size_t capacity)
{
    if (capacity == 0 || capacity > SIZE_MAX - GENERIC_ARENA_START_POSITION)
    {
        return NULL;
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
    generic_arena_t *arena = (generic_arena_t *)malloc(GENERIC_ARENA_START_POSITION + capacity);
    if (!arena)
    {
        return NULL;
    }
    else
    {
        arena->capacity = capacity;
        arena->position = GENERIC_ARENA_START_POSITION;
    }
    return arena;
}

void generic_arena_destroy(generic_arena_t *arena)
{
    if (arena)
    {
        free(arena);
    }
}

void *generic_arena_push_impl(generic_arena_t *arena, size_t size, int zeroed)
{
    size_t end = GENERIC_ARENA_START_POSITION + arena->capacity;
    uintptr_t address = (uintptr_t)arena + arena->position;
    size_t padding = (size_t)(0 - address) & (GENERIC_ARENA_ALIGN - 1);
    size_t avalible = end - arena->position;
    if (padding > avalible || size > avalible - padding)
    {
        return NULL;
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

void *generic_arena_array_impl(generic_arena_t *arena, size_t element_size, size_t count, int zeroed)
{
    if (element_size && count > SIZE_MAX / element_size)
    {
        return NULL;
    }
    return generic_arena_push_impl(arena, count * element_size, zeroed);
}

size_t generic_arena_position(const generic_arena_t *arena)
{
    return arena->position;
}

static void generic_arena_pop(generic_arena_t *arena, size_t size)
{
    size = MIN(size, arena->position - GENERIC_ARENA_START_POSITION);
    arena->position -= size;
}

void generic_arena_pop_to(generic_arena_t *arena, size_t position)
{
    size_t size = position < arena->position ? arena->position - position : 0;
    generic_arena_pop(arena, size);
}

void generic_arena_reset(generic_arena_t *arena)
{
    generic_arena_pop_to(arena, GENERIC_ARENA_START_POSITION);
}

#endif