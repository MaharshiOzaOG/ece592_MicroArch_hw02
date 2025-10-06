// cache_levels_robust.c
// Determines the number of cache levels by measuring access latency
// for different working set sizes using a pointer-chasing benchmark.
// This version is robust against compiler optimizations.
//
// Compile:
// gcc -O2 -march=native -o cache_levels 5.1.2.c
//
// Run:
// ./cache_levels

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sched.h>
#include <x86intrin.h>
#include <time.h>
#include <string.h>

#define PIN_CPU 2
#define MAX_BUFFER_MB 64
#define MIN_BUFFER_KB 4
#define ACCESSES (10 * 1024 * 1024) // 10 million pointer-chases per run

// --- Standard Helper Functions ---
static inline uint64_t rdtsc_begin(void){
    unsigned aux;
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return __rdtscp(&aux);
}

static inline uint64_t rdtsc_end(void){
    unsigned aux;
    uint64_t r = __rdtscp(&aux);
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return r;
}

void pin_to_cpu(int cpu) {
    cpu_set_t s;
    CPU_ZERO(&s);
    CPU_SET(cpu, &s);
    if (sched_setaffinity(0, sizeof(s), &s) != 0) {
        perror("sched_setaffinity");
    }
}

// Fisher-Yates shuffle to randomize indices
void shuffle(size_t *array, size_t n) {
    if (n > 1) {
        for (size_t i = 0; i < n - 1; i++) {
            size_t j = i + rand() / (RAND_MAX / (n - i) + 1);
            size_t t = array[j];
            array[j] = array[i];
            array[i] = t;
        }
    }
}


int main() {
    pin_to_cpu(PIN_CPU);
    srand(time(NULL));

    const size_t max_buffer_bytes = MAX_BUFFER_MB * 1024 * 1024;
    void** buffer = (void**)malloc(max_buffer_bytes);
    if (!buffer) {
        perror("malloc");
        return 1;
    }

    FILE* f = fopen("cache_levels.csv", "w");
    if (!f) {
        perror("fopen");
        free(buffer);
        return 1;
    }
    fprintf(f, "working_set_kb,avg_latency_cycles\n");

    printf("Probing cache levels from %d KB to %d MB...\n", MIN_BUFFER_KB, MAX_BUFFER_MB);

    for (size_t size_kb = MIN_BUFFER_KB; size_kb <= MAX_BUFFER_MB * 1024; size_kb *= 2) {
        size_t size_bytes = size_kb * 1024;
        size_t num_elements = size_bytes / sizeof(void*);

        // --- 1. Create a shuffled pointer chain to defeat prefetcher ---
        size_t* indices = (size_t*)malloc(num_elements * sizeof(size_t));
        for (size_t i = 0; i < num_elements; i++) {
            indices[i] = i;
        }
        shuffle(indices, num_elements);

        for (size_t i = 0; i < num_elements - 1; i++) {
            buffer[indices[i]] = (void*)&buffer[indices[i+1]];
        }
        buffer[indices[num_elements - 1]] = (void*)&buffer[indices[0]]; // Close the loop


        // --- 2. Warmup run ---
        void** p = (void**)buffer;
        for (size_t i = 0; i < num_elements; i++) {
            p = (void**)*p;
        }

        // --- 3. Timed run ---
        p = (void**)buffer;
        uint64_t start = rdtsc_begin();
        for (size_t i = 0; i < ACCESSES; i++) {
            p = (void**)*p; // The pointer-chase
        }
        uint64_t end = rdtsc_end();

        // Prevent the compiler from optimizing away the loop by pretending
        // the final pointer value is used by inline assembly.
        asm volatile("" : : "r"(p));

        // --- 4. Calculate and save result ---
        double cycles_per_access = (double)(end - start) / ACCESSES;
        fprintf(f, "%zu,%.3f\n", size_kb, cycles_per_access);
        printf("  %6zu KB: %.3f cycles/access\n", size_kb, cycles_per_access);

        free(indices);
    }

    fclose(f);
    free(buffer);
    printf("\nData written to cache_levels.csv\n");

    return 0;
}
