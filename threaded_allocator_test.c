#include "allocator.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SLOTS = 32, BLOCK_SIZE = 64, ROUNDS = 1000 };

static void *worker(void *arg)
{
    unsigned char pattern = *(unsigned char *)arg;
    unsigned char *blocks[SLOTS];

    for (int round = 0; round < ROUNDS; ++round) {
        for (int i = 0; i < SLOTS; ++i) {
            blocks[i] = smalloc(BLOCK_SIZE);
            if (blocks[i] == NULL) {
                fprintf(stderr, "Unexpected allocation failure\n");
                abort();
            }
            memset(blocks[i], pattern, BLOCK_SIZE);
        }

        for (int i = 0; i < SLOTS; ++i) {
            for (int j = 0; j < BLOCK_SIZE; ++j) {
                if (blocks[i][j] != pattern) {
                    fprintf(stderr, "Allocated memory was overwritten\n");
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
    unsigned char patterns[] = {0xAA, 0x55};

    for (int i = 0; i < 2; ++i) {
        if (pthread_create(&threads[i], NULL, worker, &patterns[i]) != 0) {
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