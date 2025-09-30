// Compile: gcc -O0 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o prefetcher_benchmarks prefetcher_benchmarks.c
// Run: ./prefetcher_benchmarks
// # Output will be in prefetcher_benchmarks.csv

#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <sched.h>
#include <inttypes.h>
#include <time.h>

#define ITERATIONS 100 // number of repeats per working set
#define STRIDE 64      // cache line size in bytes
#define MULTI_STRIDE (5 * STRIDE) // The new stride for our test
#define CPU 2          // pin to this core

// Structure for the pointer-chasing test
typedef struct node {
    struct node* next;
} node_t;

// A utility function to pin the process to a specific CPU core
void pin_to_cpu(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        perror("sched_setaffinity");
    }
}

// Read Time Stamp Counter start
static inline uint64_t rdtsc_begin(void) {
    unsigned aux;
    asm volatile("cpuid" ::: "%rax", "%rbx", "%rcx", "%rdx");
    return __rdtscp(&aux);
}

// Read Time Stamp Counter end
static inline uint64_t rdtsc_end(void) {
    unsigned aux;
    uint64_t r = __rdtscp(&aux);
    asm volatile("cpuid" ::: "%rax", "%rbx", "%rcx", "%rdx");
    return r;
}

// A utility function to shuffle an array of integers
void shuffle_array(int* array, size_t n) {
    if (n > 1) {
        size_t i;
        for (i = 0; i < n - 1; i++) {
            size_t j = i + rand() / (RAND_MAX / (n - i) + 1);
            int t = array[j];
            array[j] = array[i];
            array[i] = t;
        }
    }
}

int main() {
    pin_to_cpu(CPU);
    srand(time(NULL));

    // Working set sizes: 1 KB -> 64 MB
    size_t sizes[] = {
        1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072,
        262144, 524288, 1048576, 2097152, 4194304, 8388608,
        16777216, 33554432, 67108864
    };
    const int num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    FILE* f = fopen("prefetcher_benchmarks.csv", "w");
    if (!f) {
        perror("fopen");
        return 1;
    }
    // MODIFIED: Added multi_stride_cycles to the CSV header
    fprintf(f, "size_bytes,streaming_cycles,multi_stride_cycles,random_stride_cycles,pointer_chase_cycles\n");

    for (int s = 0; s < num_sizes; s++) {
        size_t size = sizes[s];
        size_t num_lines = size / STRIDE;
        uint64_t total_streaming_cycles = 0;
        uint64_t total_multi_stride_cycles = 0; // NEW: Variable for the new test
        uint64_t total_random_cycles = 0;
        uint64_t total_pointer_cycles = 0;
        uint8_t* arr;

        // --- Benchmark 1: Streaming Access (64-byte stride) ---
        arr = aligned_alloc(STRIDE, size);
        if (!arr) { perror("alloc"); return 1; }
        for (size_t i = 0; i < size; i++) arr[i] = (uint8_t)(i); // Initialize

        for (int it = 0; it < ITERATIONS; it++) {
            uint64_t start = rdtsc_begin();
            volatile uint8_t sum = 0;
            for (size_t i = 0; i < size; i += STRIDE) {
                sum += arr[i];
            }
            uint64_t end = rdtsc_end();
            total_streaming_cycles += (end - start);
        }
        free(arr);

        // --- NEW: Benchmark 1.5: Multi-Stride Access (128-byte stride) ---
        arr = aligned_alloc(STRIDE, size);
        if (!arr) { perror("alloc"); return 1; }
        for (size_t i = 0; i < size; i++) arr[i] = (uint8_t)(i); // Initialize

        for (int it = 0; it < ITERATIONS; it++) {
            uint64_t start = rdtsc_begin();
            volatile uint8_t sum = 0;
            for (size_t i = 0; i < size; i += MULTI_STRIDE) { // Note the larger stride
                sum += arr[i];
            }
            uint64_t end = rdtsc_end();
            total_multi_stride_cycles += (end - start);
        }
        free(arr);

        // --- Benchmark 2: Randomized Stride Access ---
        arr = aligned_alloc(STRIDE, size);
        if (!arr) { perror("alloc"); return 1; }
        for (size_t i = 0; i < size; i++) arr[i] = (uint8_t)(i);

        int* random_indices = malloc(num_lines * sizeof(int));
        for (size_t i = 0; i < num_lines; i++) {
            random_indices[i] = i * STRIDE;
        }
        shuffle_array(random_indices, num_lines);

        for (int it = 0; it < ITERATIONS; it++) {
            uint64_t start = rdtsc_begin();
            volatile uint8_t sum = 0;
            for (size_t i = 0; i < num_lines; i++) {
                sum += arr[random_indices[i]];
            }
            uint64_t end = rdtsc_end();
            total_random_cycles += (end - start);
        }
        free(arr);
        free(random_indices);

        // --- Benchmark 3: Pointer-Chasing (DMP) ---
        node_t* nodes = aligned_alloc(STRIDE, num_lines * sizeof(node_t));
        if (!nodes) { perror("alloc"); return 1; }

        int* chase_indices = malloc(num_lines * sizeof(int));
        for (size_t i = 0; i < num_lines; i++) {
            chase_indices[i] = i;
        }
        shuffle_array(chase_indices, num_lines);

        for (size_t i = 0; i < num_lines - 1; i++) {
            nodes[chase_indices[i]].next = &nodes[chase_indices[i + 1]];
        }
        nodes[chase_indices[num_lines - 1]].next = NULL;

        for (int it = 0; it < ITERATIONS; it++) {
            uint64_t start = rdtsc_begin();
            node_t* current = &nodes[chase_indices[0]];
            while (current != NULL) {
                current = current->next;
            }
            uint64_t end = rdtsc_end();
            total_pointer_cycles += (end - start);
        }
        free(nodes);
        free(chase_indices);

        // --- Calculate and write results to CSV ---
        double avg_streaming = (double)total_streaming_cycles / ITERATIONS / num_lines;
        // MODIFIED: Correctly calculate avg for multi-stride (half the number of loads)
        double avg_multi_stride = (double)total_multi_stride_cycles / ITERATIONS / (size / MULTI_STRIDE);
        double avg_random = (double)total_random_cycles / ITERATIONS / num_lines;
        double avg_pointer = (double)total_pointer_cycles / ITERATIONS / num_lines;

        // MODIFIED: Write the new data point to the CSV file
        fprintf(f, "%zu,%.2f,%.2f,%.2f,%.2f\n", size, avg_streaming, avg_multi_stride, avg_random, avg_pointer);
    }

    fclose(f);
    printf("CSV written to prefetcher_benchmarks.csv\n");
    return 0;
}



//// Compile: gcc -O2 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o prefetcher_benchmarks prefetcher_benchmarks.c
//// Run: ./prefetcher_benchmarks
//// # Output will be in prefetcher_benchmarks.csv
//
//#define _GNU_SOURCE
//#include <stdio.h>
//#include <stdint.h>
//#include <stdlib.h>
//#include <x86intrin.h>
//#include <sched.h>
//#include <inttypes.h>
//#include <time.h>
//
//#define ITERATIONS 100 // number of repeats per working set
//#define STRIDE 64 // cache line size in bytes
//#define CPU 2 // pin to this core
//
//// Structure for the pointer-chasing test
//typedef struct node {
//    struct node* next;
//} node_t;
//
//// A utility function to pin the process to a specific CPU core
//void pin_to_cpu(int cpu) {
//    cpu_set_t set;
//    CPU_ZERO(&set);
//    CPU_SET(cpu, &set);
//    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
//        perror("sched_setaffinity");
//    }
//}
//
//// Read Time Stamp Counter start
//static inline uint64_t rdtsc_begin(void) {
//    unsigned aux;
//    asm volatile("cpuid" ::: "%rax", "%rbx", "%rcx", "%rdx");
//    return __rdtscp(&aux);
//}
//
//// Read Time Stamp Counter end
//static inline uint64_t rdtsc_end(void) {
//    unsigned aux;
//    uint64_t r = __rdtscp(&aux);
//    asm volatile("cpuid" ::: "%rax", "%rbx", "%rcx", "%rdx");
//    return r;
//}
//
//// A utility function to shuffle an array of integers
//void shuffle_array(int* array, size_t n) {
//    if (n > 1) {
//        size_t i;
//        for (i = 0; i < n - 1; i++) {
//            size_t j = i + rand() / (RAND_MAX / (n - i) + 1);
//            int t = array[j];
//            array[j] = array[i];
//            array[i] = t;
//        }
//    }
//}
//
//int main() {
//    pin_to_cpu(CPU);
//    srand(time(NULL));
//
//    // Working set sizes: 1 KB -> 64 MB
//    size_t sizes[] = {
//        1024, 2048, 4096, 8192, 16384, 32768, 65536, 131072,
//        262144, 524288, 1048576, 2097152, 4194304, 8388608,
//        16777216, 33554432, 67108864
//    };
//    const int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
//
//    FILE* f = fopen("prefetcher_benchmarks.csv", "w");
//    if (!f) {
//        perror("fopen");
//        return 1;
//    }
//    // Updated CSV header for all three tests
//    fprintf(f, "size_bytes,streaming_cycles,random_stride_cycles,pointer_chase_cycles\n");
//
//    for (int s = 0; s < num_sizes; s++) {
//        size_t size = sizes[s];
//        size_t num_lines = size / STRIDE;
//        uint64_t total_streaming_cycles = 0;
//        uint64_t total_random_cycles = 0;
//        uint64_t total_pointer_cycles = 0;
//
//        // --- Benchmark 1: Streaming Access ---
//        uint8_t* arr = aligned_alloc(STRIDE, size);
//        if (!arr) {
//            perror("alloc");
//            return 1;
//        }
//        // Initialize to avoid lazy pages
//        for (size_t i = 0; i < size; i++) arr[i] = (uint8_t)(i);
//
//        for (int it = 0; it < ITERATIONS; it++) {
//            uint64_t start = rdtsc_begin();
//            volatile uint8_t sum = 0;
//            for (size_t i = 0; i < size; i += STRIDE) {
//                sum += arr[i];
//            }
//            uint64_t end = rdtsc_end();
//            total_streaming_cycles += (end - start);
//        }
//        free(arr);
//
//        // --- Benchmark 2: Randomized Stride Access ---
//        arr = aligned_alloc(STRIDE, size);
//        if (!arr) {
//            perror("alloc");
//            return 1;
//        }
//        for (size_t i = 0; i < size; i++) arr[i] = (uint8_t)(i);
//        
//        // Create an array of shuffled indices
//        int* random_indices = malloc(num_lines * sizeof(int));
//        for (size_t i = 0; i < num_lines; i++) {
//            random_indices[i] = i * STRIDE;         //making the indices randomised.
//			//Note that arr is a straight line so we are just saving the arr[0] arr[64] .. arr[i*STRIDE] in a random_indices to 
//			//make it quick to randomize for the expriment
//        }
//        shuffle_array(random_indices, num_lines);
//
//        for (int it = 0; it < ITERATIONS; it++) {
//            uint64_t start = rdtsc_begin();
//            volatile uint8_t sum = 0;
//            for (size_t i = 0; i < num_lines; i++) {			//Note: this itr is correct cause we are taking index from random_indices
//                sum += arr[random_indices[i]];					//		Thus, we kept the [i< num_lines; i++] and NOT THIS [i< size ; i+=STRIDE]
//            }
//            uint64_t end = rdtsc_end();
//            total_random_cycles += (end - start);
//        }
//        free(arr);
//        free(random_indices);
//
//        // --- Benchmark 3: Pointer-Chasing (DMP) ---
//        node_t* nodes = aligned_alloc(STRIDE, num_lines * sizeof(node_t));
//        if (!nodes) {
//            perror("alloc");
//            return 1;
//        }
//        // Create an array of shuffled indices to randomize the linked list order
//        int* chase_indices = malloc(num_lines * sizeof(int));
//        for (size_t i = 0; i < num_lines; i++) {
//            chase_indices[i] = i;
//        }
//        shuffle_array(chase_indices, num_lines);
//
//        // Build the linked list with randomized pointers
//        for (size_t i = 0; i < num_lines - 1; i++) {
//            nodes[chase_indices[i]].next = &nodes[chase_indices[i + 1]];
//        }
//        nodes[chase_indices[num_lines - 1]].next = NULL;
//
//        // Perform pointer-chasing benchmark
//        for (int it = 0; it < ITERATIONS; it++) {
//            uint64_t start = rdtsc_begin();
//            node_t* current = &nodes[chase_indices[0]];
//            while (current != NULL) {
//                current = current->next;
//            }
//            uint64_t end = rdtsc_end();
//            total_pointer_cycles += (end - start);
//        }
//        free(nodes);
//        free(chase_indices);
//
//        // Calculate and write results to CSV
//        double avg_streaming = (double)total_streaming_cycles / ITERATIONS / num_lines;
//        double avg_random = (double)total_random_cycles / ITERATIONS / num_lines;
//        double avg_pointer = (double)total_pointer_cycles / ITERATIONS / num_lines;
//
//        fprintf(f, "%zu,%.2f,%.2f,%.2f\n", size, avg_streaming, avg_random, avg_pointer);
//    }
//
//    fclose(f);
//    printf("CSV written to prefetcher_benchmarks.csv\n");
//    return 0;
//}
