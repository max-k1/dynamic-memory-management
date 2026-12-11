#include "allocator.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SLOTS = 32, ROUNDS = 10000, MAX_THREADS = 3 };

typedef struct {
    size_t block_size;
    unsigned char pattern;
} worker_args_t;

static void *worker(void *arg)
{
    const worker_args_t *args = arg;
    unsigned char *blocks[SLOTS];

    for (int round = 0; round < ROUNDS; ++round) {
        for (int i = 0; i < SLOTS; ++i) {
            blocks[i] = smalloc(args->block_size);

            if (blocks[i] == NULL) {
                fprintf(stderr, "Allocation failed for %zu bytes\n",
                        args->block_size);
                abort();
            }

            // Touch one byte so large requests spend little time writing data.
            blocks[i][0] = args->pattern;
        }

        for (int i = 0; i < SLOTS; ++i) {
            if (blocks[i][0] != args->pattern) {
                fprintf(stderr, "Block %d contents changed\n", i);
                abort();
            }

            sfree(blocks[i]);
        }
    }

    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3 ||
        (strcmp(argv[1], "same") != 0 && strcmp(argv[1], "mixed") != 0)) {
        fprintf(stderr, "Usage: %s same|mixed [2|3]\n", argv[0]);
        return EXIT_FAILURE;
    }

    int thread_count = 2;

    if (argc == 3) {
        if (strcmp(argv[2], "3") == 0) {
            thread_count = 3;
        } else if (strcmp(argv[2], "2") != 0) {
            fprintf(stderr, "Thread count must be 2 or 3\n");
            return EXIT_FAILURE;
        }
    }

    pthread_t threads[MAX_THREADS];
    worker_args_t args[MAX_THREADS] = {
        { .block_size = 64, .pattern = 0xAA },
        { .block_size = 64, .pattern = 0x55 },
        { .block_size = 64, .pattern = 0xCC }
    };

    if (strcmp(argv[1], "mixed") == 0) {
        // The last worker uses MEDIUM in both mixed workloads.
        args[thread_count - 1].block_size = 16 * 1024;

        if (thread_count == 3) {
            args[1].block_size = 1024;  // Middle worker uses SMALL.
        }
    }

    for (int i = 0; i < thread_count; ++i) {
        int result = pthread_create(&threads[i], NULL, worker, &args[i]);

        if (result != 0) {
            fprintf(stderr, "Could not create worker: %s\n", strerror(result));
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < thread_count; ++i) {
        int result = pthread_join(threads[i], NULL);

        if (result != 0) {
            fprintf(stderr, "Could not join worker: %s\n", strerror(result));
            return EXIT_FAILURE;
        }
    }

    size_t nodes, free_bytes, largest;
    allocator_stats(&nodes, &free_bytes, &largest);

    if (ENABLE_MERGE && nodes != 3) {
        fprintf(stderr, "Expected one free block per arena, found %zu\n", nodes);
        return EXIT_FAILURE;
    }

    printf("Benchmark passed (%s, %d threads)\n", argv[1], thread_count);
    return EXIT_SUCCESS;
}