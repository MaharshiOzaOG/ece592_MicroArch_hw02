// compile: gcc -O0 -march=native -o cache_test cache_test.c
// run: # pin to CPU 2 inside program (argument), 100000 iterations, save CSV
//      ./cache_test 100000 2 cache_check.csv


#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sched.h>
#include <x86intrin.h> // rdtscp, clflush, mfence
#include <inttypes.h>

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

void pin_to_cpu(int cpu){
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0){
        perror("sched_setaffinity");
    }
}

int main(int argc, char**argv){
    if (argc < 4){
        fprintf(stderr, "Usage: %s <iters> <cpu> <outfile.csv>\n", argv[0]);
        return 1;
    }
    int iters = atoi(argv[1]);
    int cpu = atoi(argv[2]);
    const char *outfn = argv[3];

    pin_to_cpu(cpu);

    // allocate one cache-line (and a little more). Array of 4096B
    const size_t BYTES = 4096;
    uint8_t *buf = aligned_alloc(64, BYTES);
    if (!buf) { 
        perror("alloc"); 
        return 1; 
    }
    // use the first cacheline
    uint8_t *line = buf;

    // make sure line is resident before flush (optional)
    volatile uint8_t tmp = line[0];

    // flush the cacheline to force cold start
    _mm_clflush(line);
    _mm_mfence(); // ensure flush complete

    FILE *f = fopen(outfn, "w");
    if (!f){ 
        perror("fopen");
        return 1;
    }
    fprintf(f, "iter,cycles\n");

    // Now perform repeated accesses (no flush between accesses)
    for (int i = 0; i < iters; ++i){
        uint64_t start = rdtsc_begin();
        // Access the byte once
        volatile uint8_t v = line[0];
        (void)v;
        uint64_t end = rdtsc_end();
        uint64_t cyc = end - start;
        fprintf(f, "%d,%" PRIu64 "\n", i, cyc);

        // small pause to reduce prefetcher/artifact build-up if desired
        // for (volatile int z=0; z<10; ++z);
    }

    fclose(f);
    free(buf);
    return 0;
}
