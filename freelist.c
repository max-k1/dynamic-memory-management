#include "freelist.h"
#include <sys/mman.h>


static common_header_t *list_head = NULL;

void init_free_list(void *mem, size_t mem_size) {
    // Initialize the freelist (list_head is assumed to be defined in this scope)
    list_head = (common_header_t *)mem;
    list_head->size = (int)(mem_size - sizeof(common_header_t));
    list_head->next = NULL;
}

common_header_t *find_first_fit(common_header_t *head, size_t num_bytes)
{
    while (head != NULL) {
        if ((size_t)head->size >= num_bytes) {
            return head;
        }

        head = head->next;
    }

    return NULL;
}