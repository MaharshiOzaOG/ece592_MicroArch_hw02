// superscalar_fetch.c
// Measure IPC scaling with number of independent add instructions.
// Outputs: superscalar_fetch.csv  (k, instructions_executed, cycles, ipc)
//
// Compile:
// gcc -O0 -std=gnu11 -march=native -o q1 q1.c
//
// Run:
// ./q1

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <sched.h>
#include <unistd.h>
#include <inttypes.h>
#include <x86intrin.h>

#define CORE 2
#define REPEATS 10
#define ITERS_PER_REPEAT 2000000   // inner iterations (tune for time/noise)
#define MAX_K 8                    // test 1..8 independent instructions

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
void pin() {
    cpu_set_t s; CPU_ZERO(&s); CPU_SET(CORE,&s);
    if (sched_setaffinity(0, sizeof(s), &s) != 0) perror("sched_setaffinity");
}

// We write explicit inline asm cases for k=1..8. Each iteration executes k adds.
// Each add is independent (different register).
// We count each add as one instruction; total instrs = k * ITERS_PER_REPEAT.
uint64_t run_k(int k) {
    uint64_t t0,t1;
    volatile int r1=1,r2=2,r3=3,r4=4,r5=5,r6=6,r7=7,r8=8;
    // warmup short
    switch(k){
        case 1:
            asm volatile("1: addl $1, %0; decl %1; jnz 1b" : "+r"(r1) : "r"(1) : "cc");
            break;
        default:
            break;
    }
    t0 = rdtsc_begin();
    for (int rep=0; rep<REPEATS; ++rep) {
        int cnt = ITERS_PER_REPEAT;
        switch(k){
            case 1:
                asm volatile(
                    "0: addl $1, %[r1]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 2:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 3:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 4:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; addl $1, %[r4]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [r4] "+r"(r4), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 5:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; addl $1, %[r4]; addl $1, %[r5]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [r4] "+r"(r4), [r5] "+r"(r5), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 6:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; addl $1, %[r4]; addl $1, %[r5]; addl $1, %[r6]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [r4] "+r"(r4), [r5] "+r"(r5), [r6] "+r"(r6), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 7:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; addl $1, %[r4]; addl $1, %[r5]; addl $1, %[r6]; addl $1, %[r7]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [r4] "+r"(r4), [r5] "+r"(r5), [r6] "+r"(r6), [r7] "+r"(r7), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            case 8:
                asm volatile(
                    "0: addl $1, %[r1]; addl $1, %[r2]; addl $1, %[r3]; addl $1, %[r4]; addl $1, %[r5]; addl $1, %[r6]; addl $1, %[r7]; addl $1, %[r8]; decl %[cnt]; jnz 0b"
                    : [r1] "+r" (r1), [r2] "+r"(r2), [r3] "+r"(r3), [r4] "+r"(r4), [r5] "+r"(r5), [r6] "+r"(r6), [r7] "+r"(r7), [r8] "+r"(r8), [cnt] "+r"(cnt)
                    :
                    : "cc");
                break;
            default:
                break;
        }
    }
    t1 = rdtsc_end();
    return t1 - t0;
}

int main(){
    pin();
    FILE *f = fopen("superscalar_fetch.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f,"k,instructions_executed,cycles,ipc\n");
    for (int k=1;k<=MAX_K;++k){
        uint64_t cycles = run_k(k);
        // total adds = k * ITERS_PER_REPEAT * REPEATS
        uint64_t adds = (uint64_t)k * (uint64_t)ITERS_PER_REPEAT * (uint64_t)REPEATS;
        double ipc = (double)adds / (double)cycles;
        fprintf(f,"%d,%" PRIu64 ",%" PRIu64 ",%.6f\n", k, adds, cycles, ipc);
        fflush(f);
        fprintf(stderr,"k=%d adds=%" PRIu64 " cycles=%" PRIu64 " ipc=%.4f\n", k, adds, cycles, ipc);
    }
    fclose(f);
    return 0;
}
