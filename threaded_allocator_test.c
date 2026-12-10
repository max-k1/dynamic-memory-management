#include "allocator.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SLOTS = 32, ROUNDS = 1000 };

typedef struct {
    size_t block_size;
    unsigned char pattern;
} worker_args_t;

static void *worker(void *arg)
{
    const worker_args_t *args = arg;
    const size_t block_size = args->block_size;
    const unsigned char pattern = args->pattern;
    unsigned char *blocks[SLOTS];

    for (int round = 0; round < ROUNDS; ++round) {
        // Allocate a batch of blocks and fill each with this thread's pattern.
        for (int i = 0; i < SLOTS; ++i) {
            blocks[i] = smalloc(block_size);

            if (blocks[i] == NULL) {
                fprintf(stderr, "Allocation failed for %zu bytes\n", block_size);
                abort();
            }

            memset(blocks[i], pattern, block_size);
        }

        // Check that each block still holds the pattern before freeing it.
        for (int i = 0; i < SLOTS; ++i) {
            for (size_t j = 0; j < block_size; ++j) {
                if (blocks[i][j] != pattern) {
                    fprintf(stderr, "Block %d changed at byte %zu\n", i, j);
                    abort();
                }
            }

            sfree(blocks[i]);
        }
    }

    return NULL;
}

int main(void)
{
    pthread_t threads[2];
    worker_args_t args[2] = {
        { .block_size = 64,        .pattern = 0xAA },  // TINY
        { .block_size = 16 * 1024, .pattern = 0x55 }   // MEDIUM
    };

    for (int i = 0; i < 2; ++i) {
        if (pthread_create(&threads[i], NULL, worker, &args[i]) != 0) {
            fprintf(stderr, "Could not create worker\n");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (pthread_join(threads[i], NULL) != 0) {
            fprintf(stderr, "Could not join worker\n");
            return EXIT_FAILURE;
        }
    }

    size_t nodes, free_bytes, largest;
    allocator_stats(&nodes, &free_bytes, &largest);

    if (ENABLE_MERGE && nodes != 3) {
        fprintf(stderr, "Expected one free block per arena, found %zu\n", nodes);
        return EXIT_FAILURE;
    }

    puts("Threaded allocator test passed");
    return EXIT_SUCCESS;
}