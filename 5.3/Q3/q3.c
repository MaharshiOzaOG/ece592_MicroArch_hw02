

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define ITERS 100000
#define L1_SIZE   (48*1024)     // adjust per CPU if known
#define L2_SIZE   (2*1024*1024)    // adjust per CPU if known
#define BIG_SIZE  (4*1024*1024) // larger than L2/LLC
#define CPU 2

// SUNBIRD: 32KB, 256KB,30MB
// ARTEMISIA: 48KB, 2MB,52MB

void pin_to_cpu(int cpu){
    cpu_set_t s; 
    CPU_ZERO(&s); 
    CPU_SET(cpu,&s); 
    sched_setaffinity(0,sizeof(s),&s);
}

static inline uint64_t rdtsc_start() {
    unsigned cycles_low, cycles_high;
    asm volatile ("CPUID\n\t"
                  "RDTSC\n\t"
                  "mov %%edx, %0\n\t"
                  "mov %%eax, %1\n\t"
                  : "=r" (cycles_high), "=r" (cycles_low)
                  :: "%rax", "%rbx", "%rcx", "%rdx");
    return ((uint64_t)cycles_high << 32) | cycles_low;
}

static inline uint64_t rdtsc_stop() {
    unsigned cycles_low, cycles_high;
    asm volatile("RDTSCP\n\t"
                 "mov %%edx, %0\n\t"
                 "mov %%eax, %1\n\t"
                 "CPUID\n\t"
                 : "=r" (cycles_high), "=r" (cycles_low)
                 :: "%rax", "%rbx", "%rcx", "%rdx");
    return ((uint64_t)cycles_high << 32) | cycles_low;
}

void thrash(char *buf, size_t size) {
    for (size_t i = 0; i < size; i += 64) {
        buf[i]++;
    }
}

int main() {

    pin_to_cpu(CPU);

    char *buf = aligned_alloc(64, BIG_SIZE);
    volatile char *target = buf;

    uint64_t sum_hit = 0, sum_L1miss = 0, sum_L2miss = 0;

    for (int i = 0; i < ITERS; i++) {
        // Case 1: L1 hit
        *target = 1;
        uint64_t t1 = rdtsc_start();
        *target;
        uint64_t t2 = rdtsc_stop();
        sum_hit += (t2 - t1);

        // Case 2: L1 miss, L2 hit
        thrash(buf + L1_SIZE, L1_SIZE * 2); // evict from L1 but keep in L2
        uint64_t t3 = rdtsc_start();
        *target;
        uint64_t t4 = rdtsc_stop();
        sum_L1miss += (t4 - t3);

        // Case 3: L2 miss (LLC/DRAM hit)
        thrash(buf, BIG_SIZE); // evict from L1+L2
        uint64_t t5 = rdtsc_start();
        *target;
        uint64_t t6 = rdtsc_stop();
        sum_L2miss += (t6 - t5);
    }

    double avg_hit = (double)sum_hit / ITERS;
    double avg_L1miss = (double)sum_L1miss / ITERS;
    double avg_L2miss = (double)sum_L2miss / ITERS;

    // Write to CSV
    FILE *f = fopen("miss_latencies.csv", "w");
    fprintf(f, "Case,Latency\n");
    fprintf(f, "L1_hit,%.2f\n", avg_hit);
    fprintf(f, "L1_miss(L2_hit),%.2f\n", avg_L1miss);
    fprintf(f, "L2_miss(LLC/DRAM),%.2f\n", avg_L2miss);
    fclose(f);

    printf("Results written to miss_latencies.csv\n");
    free(buf);
    return 0;
}
