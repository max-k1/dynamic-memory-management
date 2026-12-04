#define _DEFAULT_SOURCE

#include "allocator.h"
#include "freelist.h"
#include <sys/mman.h>
#include <stdio.h>
#include <stdint.h>

// static void *memory_pool = NULL;

static arena_t tiny_arena = {NULL, TINY_ARENA_SIZE, NULL};

static arena_t small_arena = {NULL, SMALL_ARENA_SIZE, NULL};

static arena_t medium_arena = {NULL, MEDIUM_ARENA_SIZE, NULL};

void *get_mem_block(void *addr, size_t mem_size)
{
    void *h_ptr = mmap(
        addr,
        mem_size,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );

    if (h_ptr == MAP_FAILED) {
        return NULL;
    }

    return h_ptr;
}

static int init_arena(arena_t *arena)
{
    if (arena->memory_pool != NULL) {
        return 0;
    }

    void *mem = get_mem_block(NULL, arena->size);

    if (mem == NULL) {
        return -1;
    }

    arena->memory_pool = mem;

    arena->list_head = arena_init_free_list(mem, arena->size);

    return 0;
}

static int arena_init_allocator(void)
{
    if (init_arena(&tiny_arena) != 0) {
        return -1;
    }

    if (init_arena(&small_arena) != 0) {
        return -1;
    }

    if (init_arena(&medium_arena) != 0) {
        return -1;
    }

    return 0;
}

/* static int init_allocator(void)
{   
    // has inital memory already been allocated 
    if (memory_pool != NULL) {
        return 0;
    }

    void *mem = get_mem_block(NULL, MEM_SIZE);

    if (mem == NULL) {
        return -1;
    }

    init_free_list(mem, MEM_SIZE);

    memory_pool = mem;

    return 0;
} */

size_t align_size(size_t num_bytes)
{
    size_t alignment = _Alignof(max_align_t);
    size_t remainder = num_bytes % alignment;

    if (remainder == 0) {
        return num_bytes;
    }

    return num_bytes + (alignment - remainder);
}

static void merge(common_header_t *arena_head)
{
    common_header_t *current = arena_head;
    size_t header_size = sizeof(common_header_t);

    while (current != NULL && current->next != NULL) {
        common_header_t *next = current->next;
        char *end = (char*)current + header_size + current->size;

        //do addresses match
        if (end == (char*)next) {
            current->size += header_size + next->size;
            current->next = next->next;
        } 
        else {
            current = current->next;
        }
    }
}

static arena_t *select_arena(size_t required_size)
{
    if (required_size <= TINY_LIMIT) {
        return &tiny_arena;

    } else if (required_size <= SMALL_LIMIT) {
        return &small_arena;

    } else {
        return &medium_arena;
    }
}


void sfree(void *mem_ptr)
{
    if (mem_ptr == NULL) {
        return;
    }

    uintptr_t address = (uintptr_t)mem_ptr;

    uintptr_t tiny = (uintptr_t)tiny_arena.memory_pool;
    uintptr_t small = (uintptr_t)small_arena.memory_pool;
    uintptr_t medium = (uintptr_t)medium_arena.memory_pool;

    arena_t *arena = NULL;

    if (tiny_arena.memory_pool != NULL && address >= tiny && address < tiny + tiny_arena.size) {
        arena = &tiny_arena;

    } else if (small_arena.memory_pool != NULL && address >= small && 
        address < small + small_arena.size) {
        arena = &small_arena;

    } else if (medium_arena.memory_pool != NULL && address >= medium &&
               address < medium + medium_arena.size) {
        arena = &medium_arena;
    }

    if (arena == NULL) {
        return;
    }

    common_header_t *block =
        (common_header_t *)((char *)mem_ptr
        - sizeof(common_header_t));

    insert_free_block(&arena->list_head, block);

    if (ENABLE_MERGE) {
        merge(arena->list_head);
    }
}

void *smalloc(size_t num_bytes)
{
    if (num_bytes == 0 || num_bytes > MEDIUM_ARENA_SIZE - sizeof(common_header_t)) {
        return NULL;
    }

    if (arena_init_allocator() != 0) {
        return NULL;
    }

    size_t aligned_bytes = align_size(num_bytes);

    size_t required_size = aligned_bytes + sizeof(common_header_t);

    arena_t *arena = select_arena(required_size);

    while (arena != NULL) {
        common_header_t *block;

        if (ENABLE_BEST_FIT) {
            block = best_fit(arena->list_head, aligned_bytes);
        } else {
            block = find_first_fit(arena->list_head, aligned_bytes);
        }

        if (block != NULL) {
            return allocate_block(&arena->list_head,
                                  block, aligned_bytes);
        }

        if (arena == &tiny_arena) {
            arena = &small_arena;
        } else if (arena == &small_arena) {
            arena = &medium_arena;
        } else {
            arena = NULL;
        }
    }

    return NULL;
}

void allocator_list_dump(void)
{
    common_header_t *current = get_list_head();

    while (current != NULL) {
        printf("[%d]", current->size);

        if (current->next != NULL) {
            printf(" -> ");
        }

        current = current->next;
    }

    printf("\n");
}


size_t allocator_free_mem_size(void)
{
    size_t total = 0;

    common_header_t *current = get_list_head();

    while (current != NULL) {
        total += (size_t)current->size;
        current = current->next;
    }

    return total;
}


size_t allocator_req_mem(size_t num_bytes)
{
    return align_size(num_bytes) + sizeof(common_header_t);
}


void allocator_stats(size_t *N, size_t *F, size_t *L)
{
    size_t n, f, l;

    *N = 0;
    *F = 0;
    *L = 0;

    arena_t *arenas[] = {
        &tiny_arena,
        &small_arena,
        &medium_arena
    };

    for (int i = 0; i < 3; i++) {
        freelist_stats(arenas[i]->list_head, &n, &f, &l);
        *N += n;
        *F += f;
        if (l > *L) {
            *L = l;
        }
    }
}