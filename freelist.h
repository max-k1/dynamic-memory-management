#ifndef FREELIST_H
#define FREELIST_H

#include <stddef.h>

typedef struct common_header {
    int size;
    struct common_header *next;
} common_header_t;

void init_free_list(void *mem, size_t mem_size);

common_header_t *get_list_head(void);

common_header_t *find_first_fit(
    common_header_t *head, size_t num_bytes
);

void *allocate_block(
    common_header_t *block, size_t aligned_bytes
);

void insert_free_block(common_header_t *block);

common_header_t *best_fit(common_header_t *head, size_t num_bytes);

#endif