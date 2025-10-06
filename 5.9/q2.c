// gcc -O3 -march=native -fno-tree-vectorize -fno-unroll-loops -o q2 q2.c
// ./q2 > pipeline_depth.csv

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <sched.h>
#include <x86intrin.h>

void pin_cpu(int core){
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(core, &set);
    sched_setaffinity(0, sizeof(set), &set);
}

static inline uint64_t rdtsc_begin(){
    unsigned aux;
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return __rdtscp(&aux);
}
static inline uint64_t rdtsc_end(){
    unsigned aux;
    uint64_t r = __rdtscp(&aux);
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return r;
}

int main(){
    pin_cpu(0);
    printf("chain_len,total_cycles,cycles_per_add\n");

    for(int chain = 1; chain <= 512; chain *= 2){  // test 1,2,4,8,...512
        volatile uint64_t x = 1;
        uint64_t start = rdtsc_begin();
        
        for(int i = 0; i < chain; i++){
            x += 1;  // dependent ADD chain
        }

        uint64_t end = rdtsc_end();
        double total = (double)(end - start);
        double per_add = total / chain;
        printf("%d,%.2f,%.2f\n", chain, total, per_add);
    }
}
