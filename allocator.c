#define _DEFAULT_SOURCE

#include "allocator.h"
#include "freelist.h"
#include <sys/mman.h>
#include <stdio.h>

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
        return -1;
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

static void merge(void)
{
    common_header_t *current = get_list_head();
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


void sfree(void *mem_ptr)
{
    if (mem_ptr == NULL) {
        return;
    }

    common_header_t *block =
        (common_header_t*)((char*)mem_ptr
        - sizeof(common_header_t));

    insert_free_block(block);

    merge();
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

    common_header_t *block = best_fit(get_list_head(), aligned_bytes);

    if (block == NULL) {
        return NULL;
    }

    return allocate_block(block, aligned_bytes);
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

