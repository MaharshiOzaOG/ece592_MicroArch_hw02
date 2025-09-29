// btb_experiments.c
// Reverse engineer BTB: capacity, associativity, tag bits (timing-only).
// Outputs:
//  - btb_capacity.csv:   K,avg_cycles_per_branch
//  - btb_assoc.csv:      stride_bytes,K,avg_cycles_per_branch
//  - btb_tagbits.csv:    bit,avg_cycles_per_branch
//
// Notes:
//  * We build many tiny code stubs in an mmap'd RX region. Each stub does:
//        dec rcx
//        jnz <next_stub>
//        ret
//    So each hop executes ONE conditional branch (tracked by BTB).
//  * We measure total cycles for N hops and divide by N.
//
// Safety/portability: Linux/x86-64 only.

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <errno.h>
#include <x86intrin.h>

#define PIN_CPU 2

// --- Tunables ---
#define REGION_BYTES   (64UL * 1024 * 1024) // 64 MB exec region for stubs
#define STUB_SPACING   64                   // minimum spacing between stubs (bytes; keep small)
#define MAX_STUBS      (REGION_BYTES / STUB_SPACING - 1)
#define HOPS_PER_RUN   (200000)             // RCX decremented this many times per timing run
#define WARMUP_RUNS    5
#define MEAS_RUNS      20

// Assoc stride candidates (addresses spaced so low bits align -> likely same index)
static const size_t STRIDES[] = {
    4*1024, 8*1024, 16*1024, 32*1024, 64*1024, 128*1024, 256*1024, 512*1024, 1024*1024
};
static const int N_STRIDES = sizeof(STRIDES)/sizeof(STRIDES[0]);

// --- Timing helpers ---
static inline uint64_t rdtsc_begin(void){
    unsigned aux;
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return __rdtscp(&aux);
}
static inline uint64_t rdtsc_end(void){
    unsigned aux;
    uint64_t t = __rdtscp(&aux);
    asm volatile("cpuid" ::: "%rax","%rbx","%rcx","%rdx");
    return t;
}

static void pin_to_cpu(int cpu){
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu,&set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        perror("sched_setaffinity");
    }
}

// --- Code stub bytes ---
//   48 83 E9 01        sub rcx, 0x1
//   0F 85 xx xx xx xx  jnz rel32 -> next
//   C3                 ret
// Stub size = 1+2 + 2+4 + 1 = 10 bytes, but align to 16.
static const uint8_t TEMPLATE[] = {
    0x48, 0x83, 0xE9, 0x01,       // sub rcx, 1
    0x0F, 0x85, 0,0,0,0,          // jnz rel32 (to fill)
    0xC3                          // ret
};
#define STUB_SIZE 16              // 16B (template padded)

typedef void (*stub_fn_t)(void);

// write one stub at p, patch rel32 to next
static void write_stub(uint8_t* p, uint8_t* next){
    memcpy(p, TEMPLATE, sizeof(TEMPLATE));
    // rel32 = next - (p + jnz_end)
    uint8_t* jnz_disp = p + 6;              // start of rel32
    uint8_t* jnz_end  = p + 10;             // end of jnz
    int32_t rel = (int32_t)(next - jnz_end);
    memcpy(jnz_disp, &rel, sizeof(rel));
    // pad to STUB_SIZE with NOPs
    for (int i = sizeof(TEMPLATE); i < STUB_SIZE; ++i) p[i] = 0x90;
}

// call chain: set RCX, call start, returns after RCX decrements to 0
static inline void run_chain(stub_fn_t start, uint64_t hops){
    register uint64_t rcx asm("rcx") = hops;
    asm volatile(
        "call *%0\n\t"
        :
        : "r"(start), "c"(rcx)
        : "rax","rbx","rdx","rsi","rdi","r8","r9","r10","r11","memory"
    );
}

// build K stubs separated by 'spacing' bytes inside region, arranged in a ring
static void build_ring(uint8_t* base, size_t spacing, int K){
    for(int i=0;i<K;i++){
        uint8_t* cur = base + (size_t)i * spacing;
        uint8_t* nxt = base + (size_t)((i+1)%K) * spacing;
        write_stub(cur, nxt);
    }
}

// measure avg cycles/branch for a ring of K stubs spaced by spacing
static double measure_ring(uint8_t* base, size_t spacing, int K){
    build_ring(base, spacing, K);
    stub_fn_t start = (stub_fn_t)(base);
    // warmup
    for(int w=0; w<WARMUP_RUNS; ++w) run_chain(start, 10000);
    // measure
    uint64_t tot = 0;
    for(int r=0; r<MEAS_RUNS; ++r){
        uint64_t s = rdtsc_begin();
        run_chain(start, HOPS_PER_RUN);
        uint64_t e = rdtsc_end();
        tot += (e - s);
    }
    double per_branch = (double)tot / (MEAS_RUNS * (double)HOPS_PER_RUN);
    return per_branch;
}

int main(){
    pin_to_cpu(PIN_CPU);

    // mmap RX region for stubs (RWX for simplicity; if W^X, mmap RW then mprotect RX)
    uint8_t* region = mmap(NULL, REGION_BYTES, PROT_READ|PROT_WRITE|PROT_EXEC,
                           MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    if(region == MAP_FAILED){
        perror("mmap");
        return 1;
    }
    memset(region, 0x90, REGION_BYTES); // NOP-fill

    // -------- Experiment 1: BTB Capacity (global) --------
    FILE* f1 = fopen("btb_capacity.csv","w");
    if(!f1){perror("fopen"); return 1;}
    fprintf(f1, "K,cycles_per_branch\n");

    // Use a spacing that likely distributes across many sets to avoid self-conflicts.
    size_t spacing_cap = 128; // 128B between stubs tends to vary low PC bits.
    int maxK = (int)(REGION_BYTES / spacing_cap) - 1;
    if (maxK > 8192) maxK = 8192; // cap runtime
    for(int K=2; K<=maxK; K = (K<64? K+2 : (K<512? K+16 : K+64))){
        double c = measure_ring(region, spacing_cap, K);
        fprintf(f1, "%d,%.3f\n", K, c);
        // small anti-optimizer noise
        region[(size_t)K * spacing_cap] ^= (uint8_t)K;
    }
    fclose(f1);

    // -------- Experiment 2: Associativity --------
    FILE* f2 = fopen("btb_assoc.csv","w");
    if(!f2){perror("fopen2"); return 1;}
    fprintf(f2, "stride_bytes,K,cycles_per_branch\n");

    // For each stride, we pack stubs with that stride to encourage same-index aliasing.
    for(int si=0; si<N_STRIDES; ++si){
        size_t stride = STRIDES[si];
        int maxK2 = (int)(REGION_BYTES / stride) - 1;
        if (maxK2 > 1024) maxK2 = 1024; // cap
        for(int K=1; K<=maxK2; ++K){
            double c = measure_ring(region, stride, K);
            fprintf(f2, "%zu,%d,%.3f\n", stride, K, c);
        }
    }
    fclose(f2);

    // -------- Experiment 3: Tag-bit study --------
    // Fix a "base" index by using a stride that created strong conflicts above.
    // Then test two-stub alternation with high-bit flips: if cycles jump (alias),
    // that bit likely *not* in BTB tag; if stays low, bit is in tag.
    FILE* f3 = fopen("btb_tagbits.csv","w");
    if(!f3){perror("fopen3"); return 1;}
    fprintf(f3, "bit,cycles_per_branch\n");

    // Choose base positions:
    uint8_t* baseA = region + 0x1000; // 4KB into region
    uint8_t* baseB;                   // will be baseA + (1<<bit), if within region
    for (int bit = 12; bit <= 26; ++bit) { // sweep bits 12..26 (~4KB..64MB span)
        size_t delta = (size_t)1 << bit;
        if (delta + 0x2000 >= REGION_BYTES) break;
        baseB = region + 0x1000 + delta;

        // Build a 2-stub ping-pong: A -> B -> A ...
        write_stub(baseA, baseB);
        write_stub(baseB, baseA);

        // Warm + measure
        for(int w=0; w<WARMUP_RUNS; ++w) run_chain((stub_fn_t)baseA, 20000);
        uint64_t tot=0;
        for(int r=0; r<MEAS_RUNS; ++r){
            uint64_t s = rdtsc_begin();
            run_chain((stub_fn_t)baseA, HOPS_PER_RUN);
            uint64_t e = rdtsc_end();
            tot += (e - s);
        }
        double per_branch = (double)tot / (MEAS_RUNS * (double)HOPS_PER_RUN);
        fprintf(f3, "%d,%.3f\n", bit, per_branch);
    }
    fclose(f3);

    munmap(region, REGION_BYTES);
    printf("Wrote: btb_capacity.csv, btb_assoc.csv, btb_tagbits.csv\n");
    return 0;
}
