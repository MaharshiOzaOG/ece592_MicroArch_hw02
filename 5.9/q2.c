// pipeline_depth.c
// Measure dependent chain latency vs chain length.
// Outputs: pipeline_depth.csv  (chain_length, cycles_avg, cycles_std, cycles_per_inst)
//
// Compile same as superscalar_fetch
// Run: ./pipeline_depth

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sched.h>
#include <inttypes.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <x86intrin.h>

#define CORE 2
#define REPEATS 20
#define ITERS 200000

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

// We'll support chain lengths 1..20. Each iteration executes one chain of 'len' dependent adds.
// Use inline asm to serialize them. To keep code manageable, implement cases for lengths up to 20.
uint64_t run_chain_len(int len) {
    uint64_t t0,t1;
    volatile int r = 1;
    // Warmup not strictly necessary but we run REPEATS loop
    t0 = rdtsc_begin();
    for (int rep=0; rep<REPEATS; ++rep) {
        int cnt = ITERS;
        switch(len) {
            case 1:
                asm volatile("0: addl $1, %[r]; decl %[cnt]; jnz 0b"
                             : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
                break;
            case 2:
                asm volatile("0: addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b"
                             : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
                break;
            case 3:
                asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b"
                             : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
                break;
            // ...
            // Repeat up to desired max (we'll generate up to 20)
        }
    }
    t1 = rdtsc_end();
    return t1 - t0;
}

// To avoid huge source, we'll generate body for lengths 1..12 explicitly and for >12 loop a helper.
uint64_t run_chain_len_small(int len) {
    uint64_t t0,t1;
    volatile int r = 1;
    t0 = rdtsc_begin();
    for (int rep=0; rep<REPEATS; ++rep) {
        int cnt = ITERS;
        if (len==1) {
            asm volatile("0: addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==2) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==3) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==4) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==5) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==6) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==7) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==8) {
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==9) {
            // nine adds
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else if (len==10) {
            // ten adds
            asm volatile("0: addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; addl $1, %[r]; decl %[cnt]; jnz 0b" : [r] "+r"(r), [cnt] "+r"(cnt) :: "cc");
        } else {
            // fallback: do len times in a small C loop inside asm to keep dependency
            int cnt2 = cnt;
            asm volatile(
                "1: \n\t"
                ".rept 1\n\t"
                ".endr\n\t"
                : : : "cc");
            // simple C loop that will not be optimized out because r is volatile
            for (int i=0;i<cnt2;i++){
                for (int j=0;j<len;j++) r = r + 1;
            }
            // this fallback is slower and less precise; avoid for large len
        }
    }
    t1 = rdtsc_end();
    return t1 - t0;
}

int main(){
    pin();
    FILE *f = fopen("pipeline_depth.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f,"chain_length,cycles_total,cycles_per_iter,cycles_per_inst\n");
    for (int len=1; len<=12; ++len) {
        uint64_t cycles = run_chain_len_small(len);
        // total instructions per repeat = len * ITERS
        uint64_t total_insts = (uint64_t)len * (uint64_t)ITERS * (uint64_t)REPEATS;
        double cycles_per_iter = (double)cycles / (double)(REPEATS);
        double cycles_per_inst = (double)cycles / (double) total_insts;
        fprintf(f,"%d,%" PRIu64 ",%.4f,%.6f\n", len, cycles, cycles_per_iter, cycles_per_inst);
        fflush(f);
        fprintf(stderr,"len=%d cycles=%" PRIu64 " cycles_per_inst=%.4f\n", len, cycles, cycles_per_inst);
    }
    fclose(f);
    return 0;
}
