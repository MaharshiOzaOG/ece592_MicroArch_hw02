// pipeline check
// compile: gcc -O0 -march=native -o pipelined_check pipelined_check.c
// run: ./pipelined_check

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define ITERATIONS 100000
#define MAX_CHAIN 20     // max number of dependent instructions
#define CPU 2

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

    FILE *f = fopen("pipeline.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f,"chain_length,avg_cycles\n");

    volatile int x = 1;

    for(int chain=1; chain<=MAX_CHAIN; chain++){ //no. of dependent instrs
        uint64_t total_cycles = 0;

        for(int iter=0; iter<ITERATIONS; iter++){ // mo. of time such chunk/group is exec.
            uint64_t start = rdtsc_begin();

            // dependent chain of 'chain' adds
            int y = x;
            for(int i=0; i<chain; i++){ // instrs.
                y = y + 1;  // dependent on previous result
            }

            uint64_t end = rdtsc_end();
            total_cycles += (end - start);
            x = y;  // prevent compiler optimizing away
        }

        double avg = (double)total_cycles / ITERATIONS;
        fprintf(f,"%d,%.2f\n", chain, avg);
    }

    fclose(f);
    printf("CSV written to pipeline.csv\n");
    return 0;
}
