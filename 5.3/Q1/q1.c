// Improved cache detection benchmark
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>

#define ITERATIONS 1000
#define CACHE_LINE 64
#define CPU 2

void pin_to_cpu(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    sched_setaffinity(0, sizeof(set), &set);
}

// Pointer chasing to defeat prefetchers
uint64_t measure_access_time(size_t size) {
    // Create pointer-chasing pattern
    int elements = size / CACHE_LINE;
    volatile char **arr = aligned_alloc(CACHE_LINE, size);
    
    // Initialize linked list pattern
    for (int i = 0; i < elements; i++) {
        int next = (i + 1) % elements;
        arr[i] = (volatile char*)(arr + next);
    }
    
    // Warmup
    volatile char **p = arr;
    for (int i = 0; i < elements; i++) {
        p = (volatile char**)*p;
    }
    
    // Measure
    uint64_t start = __rdtsc();
    for (int i = 0; i < ITERATIONS; i++) {
        p = (volatile char**)*p;
    }
    uint64_t end = __rdtsc();
    
    free((void*)arr);
    return (end - start) / ITERATIONS;
}

int main() {
    pin_to_cpu(CPU);
    
    // Test smaller sizes to detect L1/L2
    size_t sizes[] = {
        1024,    // 1KB
        2048,    // 2KB  
        4096,    // 4KB
        8192,    // 8KB
        16384,   // 16KB
        32768,   // 32KB
        65536,   // 64KB
        131072,  // 128KB
        262144,  // 256KB
        524288,  // 512KB
        1048576, // 1MB
        2097152, // 2MB
        4194304, // 4MB
        8388608, // 8MB
        16777216 // 16MB
    };
    
    FILE *f = fopen("detailed_cache_levels.csv", "w");
    fprintf(f, "size_bytes,cycles_per_access\n");
    
    for (int i = 0; i < sizeof(sizes)/sizeof(sizes[0]); i++) {
        uint64_t cycles = measure_access_time(sizes[i]);
        fprintf(f, "%zu,%lu\n", sizes[i], cycles);
        printf("Size: %zu KB -> %lu cycles\n", sizes[i]/1024, cycles);
    }
    
    fclose(f);
    return 0;
}