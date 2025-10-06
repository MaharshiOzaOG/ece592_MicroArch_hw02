#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define CPU 2
#define ITERATIONS 1000
#define TARGET_LINE_BYTES 64

#define LLC_BYTES (4*1024*1024)   // 30MB & 52MB
#define L1_SIZE    (32*1024)       // 32KB & 48KB;
#define FILL_EXTRA (512*1024)     // extra 512 KB for eviction

void pin_to_cpu(int cpu){
    cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu,&s);
    sched_setaffinity(0,sizeof(s),&s);
}

static inline uint64_t rdtsc_begin(void){
    unsigned aux;
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return __rdtscp(&aux);
}

static inline uint64_t rdtsc_end(void){
    unsigned aux; uint64_t r = __rdtscp(&aux);
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return r;
}

int main(){
    pin_to_cpu(CPU);

    uint8_t *target = aligned_alloc(64, TARGET_LINE_BYTES);
    if(!target){ perror("alloc target"); return 1; }
    target[0] = 7;

    size_t fill_sz = LLC_BYTES + FILL_EXTRA;
    uint8_t *fill = aligned_alloc(64, fill_sz);
    if(!fill){ perror("alloc fill"); return 1; }
    for(size_t i=0;i<fill_sz;i++) fill[i] = (uint8_t)(i^0x55);

    FILE *f = fopen("llc_incl.csv","w");
    if(!f){ perror("fopen"); return 1; }
    fprintf(f,"trial,post_fill_cycles\n");

    for(int t=0; t<ITERATIONS; ++t){
        // bring target into L1
        volatile uint8_t v = target[0];
        (void)v;

        // sweep fill buffer with stride = L1 size to avoid target L1 set
        for(size_t i=0;i<fill_sz;i+=L1_SIZE){
            volatile uint8_t x = fill[i];
            (void)x;
        }
        _mm_mfence();

        // measure access to target
        uint64_t s = rdtsc_begin();
        volatile uint8_t r = target[0];
        uint64_t e = rdtsc_end();
        fprintf(f,"%d,%" PRIu64 "\n", t, e-s);
    }

    fclose(f);
    free(target);
    free(fill);
    printf("Wrote llc_incl.csv\n");
    return 0;
}
