#define _DEFAULT_SOURCE

#include "allocator.h"
#include "freelist.h"
#include <sys/mman.h>

static void *memory_pool = NULL;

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

static int init_allocator(void)
{   
    // has inital memory already been allocated 
    if (memory_pool != NULL) {
        return 0;
    }

    void *mem = get_mem_block(NULL, MEM_SIZE);

    if (mem == NULL) {
        return NULL;
    }

    init_free_list(mem, MEM_SIZE);

    memory_pool = mem;

    return 0;
}

size_t align_size(size_t num_bytes)
{
    size_t alignment = _Alignof(max_align_t);
    size_t remainder = num_bytes % alignment;

    if (remainder == 0) {
        return num_bytes;
    }

    return num_bytes + (alignment - remainder);
}


void sfree(void *mem_ptr)
{
    if (mem_ptr == NULL) {
        return;
    }

    common_header_t *block =
        (common_header_t*)((char*)mem_ptr
        - sizeof(common_header_t));

    insert_free_block(block);
}

void *smalloc(size_t num_bytes)
{
    if (num_bytes == 0 || num_bytes > MEM_SIZE - sizeof(common_header_t)) {
        return NULL;
    }

    if (init_allocator() != 0) {
        return NULL;
    }

    size_t aligned_bytes = align_size(num_bytes);

    common_header_t *block = find_first_fit(get_list_head(), aligned_bytes);

    if (block == NULL) {
        return NULL;
    }

    return allocate_block(block, aligned_bytes);
}