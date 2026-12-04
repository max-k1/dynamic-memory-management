#ifndef FREELIST_H
#define FREELIST_H

#include <stddef.h>

typedef struct common_header {
    int size;
    struct common_header *next;
} common_header_t;

common_header_t *arena_init_free_list(void *mem, size_t mem_size);

common_header_t *get_list_head(void);

common_header_t *find_first_fit(common_header_t *head, size_t num_bytes);

common_header_t *best_fit(common_header_t *head, size_t num_bytes);

void *allocate_block(common_header_t **head, common_header_t *block, size_t aligned_bytes);

void insert_free_block(common_header_t **head, common_header_t *block);

void freelist_stats(common_header_t *arena_head, size_t *N, size_t *F, size_t *L);

#endif