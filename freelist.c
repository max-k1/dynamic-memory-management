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

void* allocate_block(common_header_t* block, size_t aligned_bytes){

    if (block == NULL || aligned_bytes == 0 || block->size <= 0 || (size_t)block->size < aligned_bytes){
        return NULL;
    }

    size_t alignment = _Alignof(max_align_t);
    size_t header_size = sizeof(common_header_t);

    common_header_t* previous = NULL;
    common_header_t* current = list_head;

    //iterate through free blocks
    while(current != NULL && current != block){
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        return NULL;
    }

    size_t remaining = (size_t)block->size - aligned_bytes;

    if(remaining >= header_size + alignment){
        //pointer to next free block
        common_header_t* new_block = (common_header_t*)((char*)block + header_size + aligned_bytes);

        new_block->size = (int)(remaining - header_size);
        new_block->next = block->next;

        //allocate where the next free block will be
        if (previous == NULL) {
            list_head = new_block;
        } else {
            previous->next = new_block;
        }

        block->size = (int)aligned_bytes;

        } else {

        // Allocate the entire block without splitting (not enough alignment space for another): directly point to next block
        if (previous == NULL) {
            list_head = block->next;
        } else {
            //although previous is a local variable previous.next is an actual address that we are changing
            previous->next = block->next;
        }
    }
    // block is allocated -> no longer needs to point to another free block
    block->next = NULL;

    return (char*)block + header_size;
    }

void insert_free_block(common_header_t *block)
{
    block->next = list_head;
    list_head = block;
}


common_header_t *get_list_head(void)
{
    return list_head;
}




