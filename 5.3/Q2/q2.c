// cache_line_size.c
// Measures cycles per access for different strides to infer cacheline size.
// Writes cache_line_size.csv with columns: stride_bytes,cycles_per_access
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>

#define CPU 2
#define BYTES (4*1024*1024)   // buffer size (4MB) - big enough to span caches
#define ITERS 200

void pin_to_cpu(int cpu){
    cpu_set_t s; 
    CPU_ZERO(&s); 
    CPU_SET(cpu,&s); 
    sched_setaffinity(0,sizeof(s),&s);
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

int main(){
    pin_to_cpu(CPU);

    uint8_t *buf = aligned_alloc(64, BYTES);//aligned memalloc of 4MB
    if(!buf){ perror("alloc"); return 1; }

    for(size_t i=0;i<BYTES;i++) buf[i] = (uint8_t)i;

    FILE *f = fopen("cache_line_size.csv","w");
    if(!f){ 
        perror("fopen"); 
        return 1; 
    }
    fprintf(f,"stride_bytes,cycles_per_access\n");

    // sweep strides from 1 byte to 1024 bytes (powers and some mids)
    size_t strides[] = {1,2,4,8,16,32,48,64,96,128,256,512,1024};
    int n = sizeof(strides)/sizeof(strides[0]);

    for(int si=0; si<n; ++si){
        size_t stride = strides[si];
        uint64_t total = 0;
        size_t accesses = 0;

        for(int it=0; it<ITERS; ++it){
            uint64_t start = rdtsc_begin();
            volatile uint8_t s = 0;
            for(size_t i=0; i<BYTES; i += stride){
                s += buf[i];
                accesses++;
            }
            uint64_t end = rdtsc_end();
            total += (end - start);
            (void)s;
        }
        double avg = (double)total / ITERS / ( (double)BYTES / stride );
        fprintf(f,"%zu,%.3f\n", stride, avg);
    }

    fclose(f);
    free(buf);
    printf("Wrote cache_line_size.csv\n");
    return 0;
}
