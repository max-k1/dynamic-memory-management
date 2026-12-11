#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>
#include "freelist.h"
#include <pthread.h>

#define MEM_SIZE (10 * 1024 * 1024)


#define ENABLE_BEST_FIT 1
#define ENABLE_MERGE 1

#define TINY_ARENA_SIZE   (1 * 1024 * 1024)
#define SMALL_ARENA_SIZE  (3 * 1024 * 1024)
#define MEDIUM_ARENA_SIZE (6 * 1024 * 1024)

#define TINY_LIMIT  256
#define SMALL_LIMIT (8 * 1024)

typedef struct arena {
    void *memory_pool;
    size_t size;
    common_header_t *list_head;
    pthread_mutex_t lock;
} arena_t;

//allocation functions
void *smalloc(size_t num_bytes);

void sfree(void *mem_ptr);

//Diagnostics for use when no threads are modifying the arenas.
void allocator_list_dump(void);

size_t allocator_free_mem_size(void);

size_t allocator_req_mem(size_t num_bytes);

void allocator_stats(size_t *N, size_t *F, size_t *L);

void allocator_print_zone_fragmentation(void);

#endif