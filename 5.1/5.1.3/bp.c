// bp
// gcc -O2 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o branch_pred_csv branch_pred_csv.c
// ./branch_pred_csv

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define ITERATIONS 500000     // number of branch iterations per test
#define CPU 2                 // pin to this core
#define PATTERN_SIZE 8
int pattern[PATTERN_SIZE] = {0,1,0,1,1,0,1,0}; // pseudo-random-looking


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

    FILE *f = fopen("branch_pred.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f,"iter,predictable_cycles,unpredictable_cycles\n");

    volatile int sum = 0;


    for(int i = 0; i < ITERATIONS; i++){
        // predictable: branch outcome is i&1==0
        uint64_t start = rdtsc_begin();
        if((i & 1) == 0) sum++;
        uint64_t end = rdtsc_end();
        uint64_t pred_cyc = end - start;

        // unpredictable: pseudo-random branch
        start = rdtsc_begin();
        if(pattern[i % PATTERN_SIZE]) sum++;
        end = rdtsc_end();
        uint64_t unpred_cyc = end - start;

        fprintf(f,"%d,%" PRIu64 ",%" PRIu64 "\n", i, pred_cyc, unpred_cyc);
    }

    fclose(f);
    printf("CSV written to branch_pred.csv\n");
    return 0;
}
