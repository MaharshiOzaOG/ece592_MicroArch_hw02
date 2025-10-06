// --- Compilation Instructions ---
// To compile on Linux/macOS with GCC or Clang:
// 1. Ensure your compiler supports C99 and AVX2.
// 2. Use -O2 or -O3 for proper microbenchmarking optimization and -mavx2 to enable the instruction set.
// 3. For stable cycle counting, we include flags to disable unwanted compiler optimizations.
//
// FIX for "target specific option mismatch" ERROR: You MUST include -mavx2 or -march=native
//
// Recommended Compile Command:
// gcc -O2 -std=c99 -mavx2 -fno-tree-vectorize -fno-unroll-loops avx2_benchmarks.c -o avx2_benchmarks
//
// Your Previous Command (Corrected):
// gcc -O0 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -mavx2 -o avx2_benchmarks avx2_benchmarks.c
//
// Run: ./avx2_benchmarks
//
// Output will be printed to console and saved in avx2_benchmarks.csv
// --------------------------------
//
//#define _GNU_SOURCE // Required for sched_setaffinity on some systems
//#include <stdio.h>
//#include <stdlib.h>
//#include <stdint.h>
//#include <immintrin.h> // For AVX2 instructions
//#include <x86intrin.h> // For __rdtscp and __rdtsc
//#include <sched.h>     // For thread pinning
//
//#define ITERATIONS 1000000 // Number of times to run the main loop
//#define CPU 1 // Pin the process to this core for stability
//
//// A utility function to pin the process to a specific CPU core
//void pin_to_cpu(int cpu) {
//    cpu_set_t set;
//    CPU_ZERO(&set);
//    CPU_SET(cpu, &set);
//    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
//        perror("sched_setaffinity failed. Running unpinned.");
//        // Non-fatal error, but notes the potential for confounding factors.
//    }
//    else {
//        printf("Control Confounder: Thread successfully pinned to CPU %d.\n", cpu);
//        // NOTE: For best results, manually ensure Turbo Boost is disabled (fixed frequency).
//    }
//}
//
//// Read Time Stamp Counter start
//static inline uint64_t rdtsc_begin(void) {
//    unsigned aux;
//    // CPUID acts as a serializing instruction, ensuring prior instructions have retired.
//    asm volatile("cpuid" ::: "rax", "rbx", "rcx", "rdx");
//    return __rdtscp(&aux);
//}
//
//// Read Time Stamp Counter end
//static inline uint64_t rdtsc_end(void) {
//    unsigned aux;
//    uint64_t r = __rdtscp(&aux);
//    // CPUID after rdtscp ensures the end timestamp is recorded before the next instruction.
//    asm volatile("cpuid" ::: "rax", "rbx", "%rcx", "%rdx");
//    return r;
//}
//
//int main() {
//    // 1. Control Confounder: Pin the thread
//    pin_to_cpu(CPU);
//
//    printf("--- AVX2 Microbenchmarks ---\n");
//
//    double cpi = 0.0;
//    double ipc = 0.0;
//    double latency = 0.0;
//    uint64_t total_overhead_cycles = 0; // Initialize overhead variable
//
//    // --- Benchmark 1: AVX2 Reciprocal Throughput (vpmulld) ---
//    // Methodology: Create >=8 independent streams to achieve saturated CPI.
//    printf("--- Reciprocal Throughput (Saturated CPI) ---\n");
//
//    // Use eight independent streams to saturate the execution ports
//    __m256i a = _mm256_set1_epi32(2);
//    __m256i b = _mm256_set1_epi32(3);
//    __m256i c = _mm256_set1_epi32(4);
//    __m256i d = _mm256_set1_epi32(5);
//    __m256i e = _mm256_set1_epi32(6);
//    __m256i f = _mm256_set1_epi32(7);
//    __m256i g = _mm256_set1_epi32(8);
//    __m256i h = _mm256_set1_epi32(9);
//
//    // Volatile prevents the compiler from optimizing away the results
//    volatile __m256i result_a, result_b, result_c, result_d, result_e, result_f, result_g, result_h;
//
//    uint64_t start_throughput = rdtsc_begin();
//
//    // Loop with 8 independent streams of vpmulld operations
//    for (int i = 0; i < ITERATIONS; i++) {
//        // 8 operations per loop iteration, designed to run in parallel
//        result_a = _mm256_mullo_epi32(a, b);
//        result_b = _mm256_mullo_epi32(c, d);
//        result_c = _mm256_mullo_epi32(e, f);
//        result_d = _mm256_mullo_epi32(g, h);
//        result_e = _mm256_mullo_epi32(b, c);
//        result_f = _mm256_mullo_epi32(d, e);
//        result_g = _mm256_mullo_epi32(f, g);
//        result_h = _mm256_mullo_epi32(h, a);
//
//        /*result_a = _mm256_add_epi32(a, b);
//        result_b = _mm256_add_epi32(c, d);
//        result_c = _mm256_add_epi32(e, f);
//        result_d = _mm256_add_epi32(g, h);
//        result_e = _mm256_add_epi32(b, c);
//        result_f = _mm256_add_epi32(d, e);
//        result_g = _mm256_add_epi32(f, g);
//        result_h = _mm256_add_epi32(h, a);*/
//    }
//
//    uint64_t end_throughput = rdtsc_end();
//
//    uint64_t total_cycles_throughput = end_throughput - start_throughput;
//    uint64_t total_ops_throughput = (uint64_t)ITERATIONS * 8; // 8 operations per loop iteration
//    cpi = (double)total_cycles_throughput / total_ops_throughput;
//    ipc = 1.0 / cpi;
//
//    printf("Average CPI: %.6f cycles/instruction\n", cpi);
//    printf("Average IPC: %.6f instructions/cycle\n", ipc);
//    printf("\n");
//
//    // --- Benchmark 2: AVX2 True Latency (vpmulld) ---
//    // Methodology: Build a dependence chain and subtract loop overhead.
//    printf("--- True Latency (Cycles/Op) ---\n");
//
//    __m256i x = _mm256_set1_epi32(1);
//
//    // We create a single, long dependence chain
//    volatile __m256i result;
//
//    uint64_t start_chain = rdtsc_begin();
//
//    // Long dependence chain, where each op depends on the previous result
//    for (int i = 0; i < ITERATIONS; i++) {
//        // Forced dependency: x is the input for the next multiplication
//        x = _mm256_mullo_epi32(x, _mm256_set1_epi32(2));
//        //x = _mm256_add_epi32(x, _mm256_set1_epi32(2));
//    }
//    result = x; // Assign to volatile to prevent optimization
//
//    uint64_t end_chain = rdtsc_end();
//    uint64_t total_chain_cycles = end_chain - start_chain;
//
//    // Measure loop overhead to subtract it (Control Confounder: isolate operation time)
//    uint64_t start_overhead = rdtsc_begin();
//    for (int i = 0; i < ITERATIONS; i++) {
//        // Empty loop with just the counter
//    }
//    uint64_t end_overhead = rdtsc_end();
//    total_overhead_cycles = end_overhead - start_overhead; // Store the measured overhead
//
//    uint64_t total_op_cycles = total_chain_cycles - total_overhead_cycles;
//    latency = (double)total_op_cycles / ITERATIONS;
//
//    printf("Measured Loop Overhead: %llu cycles\n", (unsigned long long)total_overhead_cycles);
//    printf("Estimated Latency (after subtraction): %.6f cycles/op\n", latency);
//    printf("\n");
//
//    // --- CSV Output ---
//    FILE* output_file = fopen("avx2_benchmarks.csv", "w");
//    if (output_file) {
//        // Header: Reflects the two key metrics and the operation used
//        fprintf(output_file, "Operation,Metric,Value\n");
//
//        // Throughput result
//        fprintf(output_file, "vpmulld,CPI (cycles/op),%.6f\n", cpi);
//        fprintf(output_file, "vpmulld,IPC (ops/cycle),%.6f\n", ipc);
//
//        // Latency result
//        fprintf(output_file, "vpmulld,Latency (cycles/op),%.6f\n", latency);
//
//        // Overhead result (Total cycles)
//        fprintf(output_file, "Loop,Total Loop Overhead Cycles,%llu\n", (unsigned long long)total_overhead_cycles);
//
//        // New metric: Average overhead per iteration (The average is a double/float)
//        double avg_overhead = (double)total_overhead_cycles / ITERATIONS;
//        fprintf(output_file, "Loop,Avg Loop Overhead (cycles/op),%.6f\n", avg_overhead);
//
//        fclose(output_file);
//        printf("CSV written to avx2_benchmarks.csv\n");
//    }
//    else {
//        perror("Error: Could not open avx2_benchmarks.csv for writing");
//    }
//
//    return 0;
//}

#define _GNU_SOURCE // Required for sched_setaffinity on some systems
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <immintrin.h> // For AVX2 __m256i type and setup intrinsics
#include <x86intrin.h> // For __rdtscp
#include <sched.h>     // For thread pinning

#define ITERATIONS 1000000 // Number of times to run the main loop
#define CPU 1              // Pin the process to this core for stability

// A utility function to pin the process to a specific CPU core
void pin_to_cpu(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        perror("sched_setaffinity failed. Running unpinned.");
        // Non-fatal error, but notes the potential for confounding factors.
    }
    else {
        printf("Control Confounder: Thread successfully pinned to CPU %d.\n", cpu);
        // NOTE: For best results, manually ensure Turbo Boost is disabled (fixed frequency).
    }
}

// Read Time Stamp Counter start
static inline uint64_t rdtsc_begin(void) {
    unsigned aux;
    // CPUID acts as a serializing instruction, ensuring prior instructions have retired.
    asm volatile("cpuid" ::: "rax", "rbx", "rcx", "rdx");
    return __rdtscp(&aux);
}

// Read Time Stamp Counter end
static inline uint64_t rdtsc_end(void) {
    unsigned aux;
    uint64_t r = __rdtscp(&aux);
    // CPUID after rdtscp ensures the end timestamp is recorded before the next instruction.
    asm volatile("cpuid" ::: "rax", "rbx", "rcx", "rdx");
    return r;
}

// Add this attribute to tell GCC/Clang to compile this function with AVX2 support.
// This is necessary to resolve the "target specific option mismatch" error when
// using AVX2 intrinsics like _mm256_set1_epi32.
// The more common way to fix this is to add the -mavx2 flag to your compiler command,
// e.g., gcc -O2 -mavx2 avx2_asm_benchmark.c -o avx2_asm_benchmark
__attribute__((target("avx2")))
int main() {
    // 1. Control Confounder: Pin the thread
    pin_to_cpu(CPU);

    printf("--- AVX2 Microbenchmarks (using volatile asm) ---\n");

    double cpi = 0.0;
    double ipc = 0.0;
    double latency = 0.0;
    uint64_t total_overhead_cycles = 0; // Initialize overhead variable

    // --- Benchmark 1: AVX2 Reciprocal Throughput (vpmulld) ---
    // Methodology: Create >=8 independent streams to achieve saturated CPI.
    printf("--- Reciprocal Throughput (Saturated CPI) ---\n");

    // Use eight independent streams to saturate the execution ports
    __m256i a = _mm256_set1_epi32(2);
    __m256i b = _mm256_set1_epi32(3);
    __m256i c = _mm256_set1_epi32(4);
    __m256i d = _mm256_set1_epi32(5);
    __m256i e = _mm256_set1_epi32(6);
    __m256i f = _mm256_set1_epi32(7);
    __m256i g = _mm256_set1_epi32(8);
    __m256i h = _mm256_set1_epi32(9);

    // Volatile prevents the compiler from optimizing away the results
    volatile __m256i result_a, result_b, result_c, result_d, result_e, result_f, result_g, result_h;

    uint64_t start_throughput = rdtsc_begin();

    // Loop with 8 independent streams of vpmulld operations using inline assembly
    for (int i = 0; i < ITERATIONS; i++) {
        asm volatile(
            "vpmulld %[b_in], %[a_in], %[a_out]\n\t"
            "vpmulld %[d_in], %[c_in], %[b_out]\n\t"
            "vpmulld %[f_in], %[e_in], %[c_out]\n\t"
            "vpmulld %[h_in], %[g_in], %[d_out]\n\t"
            "vpmulld %[c_in], %[b_in], %[e_out]\n\t"
            "vpmulld %[e_in], %[d_in], %[f_out]\n\t"
            "vpmulld %[g_in], %[f_in], %[g_out]\n\t"
            "vpmulld %[a_in], %[h_in], %[h_out]\n\t"
            : [a_out] "=x"(result_a), [b_out] "=x"(result_b), [c_out] "=x"(result_c), [d_out] "=x"(result_d),
            [e_out] "=x"(result_e), [f_out] "=x"(result_f), [g_out] "=x"(result_g), [h_out] "=x"(result_h)
            : [a_in] "x"(a), [b_in] "x"(b), [c_in] "x"(c), [d_in] "x"(d),
            [e_in] "x"(e), [f_in] "x"(f), [g_in] "x"(g), [h_in] "x"(h)
            );
    }

    uint64_t end_throughput = rdtsc_end();

    uint64_t total_cycles_throughput = end_throughput - start_throughput;
    uint64_t total_ops_throughput = (uint64_t)ITERATIONS * 8; // 8 operations per loop iteration
    cpi = (double)total_cycles_throughput / total_ops_throughput;
    ipc = 1.0 / cpi;

    printf("Average CPI: %.6f cycles/instruction\n", cpi);
    printf("Average IPC: %.6f instructions/cycle\n", ipc);
    printf("\n");

    // --- Benchmark 2: AVX2 True Latency (vpmulld) ---
    // Methodology: Build a dependence chain and subtract loop overhead.
    printf("--- True Latency (Cycles/Op) ---\n");

    __m256i x = _mm256_set1_epi32(1);
    __m256i y = _mm256_set1_epi32(2); // The constant multiplier

    uint64_t start_chain = rdtsc_begin();

    // Long dependence chain, where each op depends on the previous result
    for (int i = 0; i < ITERATIONS; i++) {
        // Forced dependency using a read-write operand `"+x"`
        asm volatile(
            "vpmulld %[y_in], %[x_inout], %[x_inout]\n\t"
            : [x_inout] "+x"(x) // `x` is both an input and output
            : [y_in] "x"(y)      // `y` is a separate input
            );
    }

    // Assign to volatile to prevent the whole loop from being optimized away
    volatile __m256i result = x;

    uint64_t end_chain = rdtsc_end();
    uint64_t total_chain_cycles = end_chain - start_chain;

    // Measure loop overhead to subtract it (Control Confounder: isolate operation time)
    uint64_t start_overhead = rdtsc_begin();
    for (int i = 0; i < ITERATIONS; i++) {
        // Empty loop with just the counter. The `asm` ensures it's not optimized out.
        asm volatile("");
    }
    uint64_t end_overhead = rdtsc_end();
    total_overhead_cycles = end_overhead - start_overhead; // Store the measured overhead

    uint64_t total_op_cycles = total_chain_cycles - total_overhead_cycles;
    latency = (double)total_op_cycles / ITERATIONS;

    printf("Measured Loop Overhead: %llu cycles\n", (unsigned long long)total_overhead_cycles);
    printf("Estimated Latency (after subtraction): %.6f cycles/op\n", latency);
    printf("\n");

    // --- CSV Output ---
    FILE* output_file = fopen("avx2_asm_benchmarks.csv", "w");
    if (output_file) {
        // Header: Reflects the two key metrics and the operation used
        fprintf(output_file, "Operation,Metric,Value\n");
        fprintf(output_file, "vpmulld,CPI (cycles/op),%.6f\n", cpi);
        fprintf(output_file, "vpmulld,IPC (ops/cycle),%.6f\n", ipc);
        fprintf(output_file, "vpmulld,Latency (cycles/op),%.6f\n", latency);
        fprintf(output_file, "Loop,Total Loop Overhead Cycles,%llu\n", (unsigned long long)total_overhead_cycles);
        double avg_overhead = (double)total_overhead_cycles / ITERATIONS;
        fprintf(output_file, "Loop,Avg Loop Overhead (cycles/op),%.6f\n", avg_overhead);
        fclose(output_file);
        printf("CSV written to avx2_asm_benchmarks.csv\n");
    }
    else {
        perror("Error: Could not open avx2_asm_benchmarks.csv for writing");
    }

    return 0;
}

