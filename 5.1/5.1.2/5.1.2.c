//cahcel levels
// compile: gcc -O0 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o <fname> <fname.c>
// run: ./fname
//  # output will be in cache_levels.csv

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define ITERATIONS 200      // number of repeats per working set
#define STRIDE 64           // cache line size in bytes
#define CPU 2               // pin to this core

void pin_to_cpu(int cpu){
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if(sched_setaffinity(0, sizeof(set), &set) != 0){
        perror("sched_setaffinity");
    }
}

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

int main() {
    pin_to_cpu(CPU);

    // working set sizes: 1 KB -> 64 MB
    size_t sizes[] = {
        1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072,
        262144, 524288, 1048576, 2097152, 4194304, 8388608,
        16777216, 33554432, 67108864, 128*1024*1024
    };
    const int num_sizes = sizeof(sizes)/sizeof(sizes[0]);

    FILE *f = fopen("cache_levels.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f, "size_bytes,avg_cycles_per_line\n");

    for(int s = 0; s < num_sizes; s++){
        size_t size = sizes[s];
        uint8_t *arr = aligned_alloc(64, size);
        if(!arr){ perror("alloc"); return 1; }

        // initialize to avoid lazy pages
        for(size_t i=0; i<size; i++) arr[i] = (uint8_t)(i);

        uint64_t total_cycles = 0;

        for(int it=0; it<ITERATIONS; it++){
            uint64_t start = rdtsc_begin();
            volatile uint8_t sum = 0;
            for(size_t i=0; i<size; i+=STRIDE){
                sum += arr[i];
            }
            uint64_t end = rdtsc_end();
            total_cycles += (end - start);
        }

        double avg = (double)total_cycles / ITERATIONS / (size/STRIDE);
        fprintf(f, "%zu,%.2f\n", size, avg);

        free(arr);
    }

    fclose(f);
    printf("CSV written to cache_levels.csv\n");
    return 0;
}
