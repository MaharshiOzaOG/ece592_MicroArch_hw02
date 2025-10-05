////#include <iostream>
////#include <fstream>
////#include <vector>
////#include <numeric>
////#include <algorithm>
////#include <sys/mman.h>
////#include <unistd.h>
////#include <cmath>
////#include <cstdio>
////#include <sched.h> // Required for sched_setaffinity
////
////// --- Utility Functions ---
////
/////**
//// * @brief Reads the Time-Stamp Counter (TSC).
//// * A high-resolution timer provided by the CPU.
//// * @return The current value of the TSC as a 64-bit integer.
//// */
////static inline uint64_t rdtsc() {
////    uint32_t lo, hi;
////    // rdtsc instruction reads the TSC into edx:eax
////    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
////    return ((uint64_t)hi << 32) | lo;
////}
////
/////**
//// * @brief Pins the current process to a specific CPU core.
//// * This is crucial for stable benchmark results, as it prevents the OS
//// * from migrating the process between cores, which would invalidate caches
//// * and pollute the measurements.
//// * @param core_id The integer ID of the core to pin the process to.
//// */
////void pin_to_core(int core_id) {
////    cpu_set_t mask;
////    CPU_ZERO(&mask);
////    CPU_SET(core_id, &mask);
////    if (sched_setaffinity(0, sizeof(mask), &mask) == -1) {
////        perror("sched_setaffinity");
////        exit(EXIT_FAILURE);
////    }
////}
////
////
////// --- The Core Benchmark Function ---
////
/////**
//// * @brief Runs a pointer-chasing benchmark for a given set of strides.
//// * It measures the average latency of a memory access for each stride.
//// *
//// * How it works:
//// * 1. Allocates a large buffer (32MB) to ensure accesses go beyond the L2 cache.
//// * 2. For each stride, it creates a "pointer chain" within the buffer. Each element
//// * points to the next element, which is `stride_bytes` away. The last element
//// * loops back to the first.
//// * 3. It then traverses this chain many times, measuring the total CPU cycles.
//// * Pointer chasing prevents the CPU's prefetcher from hiding the true memory latency.
//// * 4. The average cycles per access is calculated and written to the output file.
//// *
//// * @param page_size The system's page size (should be 4096).
//// * @param strides_to_test A vector of different stride lengths (in bytes) to measure.
//// * @param output_file The file stream to write the CSV results to.
//// */
////void run_stride_benchmark(long page_size, const std::vector<int>& strides_to_test, std::ofstream& output_file) {
////    // Allocate a large buffer (e.g., 32MB) that is much larger than a typical L2 cache
////    // to ensure we are measuring TLB and main memory performance.
////    const long buffer_size = 32 * 1024 * 1024;
////    char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
////    if (buffer == MAP_FAILED) {
////        perror("mmap");
////        return;
////    }
////    printf("Benchmark buffer allocated: %.2f MiB\n", (double)buffer_size / (1024 * 1024));
////
////    // The number of reads we do in the timed loop. A large number is needed
////    // to average out any noise.
////    const long TRAVERSALS = 4 * 1024 * 1024;
////    const int NUM_RUNS_FOR_AVERAGE = 5; // Run each test 5 times for a stable average.
////
////    for (int stride : strides_to_test) {
////        if (stride == 0) continue;
////        
////        printf("Testing Stride: %5d bytes...", stride);
////        
////        double total_cycles_per_access = 0.0;
////        for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
////            // Set up the pointer chain for the current stride
////            long num_elements = buffer_size / stride;
////            for (long i = 0; i < num_elements - 1; ++i) {
////                *(void**)&buffer[i * stride] = (void*)&buffer[(i + 1) * stride];
////            }
////            // Make the last element point back to the first to create a loop
////            *(void**)&buffer[(num_elements - 1) * stride] = (void*)&buffer[0];
////
////            // Warm up the cache and TLB
////            void** p = (void**)buffer;
////            for (long i = 0; i < num_elements; ++i) {
////                p = (void**)*p;
////            }
////
////            // --- The timed measurement loop ---
////            uint64_t start_tsc = rdtsc();
////            p = (void**)buffer; // Reset pointer to start
////            for (long i = 0; i < TRAVERSALS; ++i) {
////                p = (void**)*p; // The pointer chase
////            }
////            uint64_t end_tsc = rdtsc();
////            
////            // This volatile read prevents the compiler from optimizing away the loop
////            volatile void* final_val = *p; 
////
////            total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
////        }
////        double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
////        output_file << stride << "," << final_avg_cycles << std::endl;
////        printf(" Avg cycles/access: %.2f\n", final_avg_cycles);
////    }
////
////    munmap(buffer, buffer_size);
////}
////
////int main() {
////    // Pin to core 0 for stable measurements
////    pin_to_core(0);
////    
////    // Get the system's default page size (should be 4096 bytes)
////    const long page_size = sysconf(_SC_PAGESIZE);
////    if (page_size == -1) {
////        perror("sysconf");
////        return 1;
////    }
////    std::cout << "Detected system page size: " << page_size << " bytes." << std::endl;
////    std::cout << "------------------------------------------" << std::endl;
////
////    // Open the output file
////    std::ofstream results_file("stride_benchmark_results.csv");
////    if (!results_file.is_open()) {
////        std::cerr << "Failed to open output file: stride_benchmark_results.csv" << std::endl;
////        return 1;
////    }
////    results_file << "stride_bytes,avg_cycles_per_access" << std::endl;
////
////    // --- Define the stride sizes to test ---
////    // We include values below, at, and above the page size to see the performance cliff.
////    const std::vector<int> strides_to_test = {
////        64, 128, 256, 512, 1024, 2048, 3072,
////        4096, // The critical value: exactly one page
////        5120, 6144, 7168, 8192, 16384, 32768, 65536
////    };
////    
////    // Run the benchmark
////    run_stride_benchmark(page_size, strides_to_test, results_file);
////    
////    results_file.close();
////    std::cout << "------------------------------------------" << std::endl;
////    std::cout << "Benchmark complete. Results saved to stride_benchmark_results.csv" << std::endl;
////    
////    return 0;
////}
//
//
//
//
//#include <iostream>
//#include <fstream>
//#include <vector>
//#include <numeric>
//#include <algorithm>
//#include <sys/mman.h>
//#include <unistd.h>
//#include <cmath>
//#include <cstdio>
//#include <sched.h>      // Required for sched_setaffinity
//
//// --- Utility Functions ---
//
///**
// * @brief Reads the Time-Stamp Counter (TSC).
// */
//static inline uint64_t rdtsc() {
//    uint32_t lo, hi;
//    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
//    return ((uint64_t)hi << 32) | lo;
//}
//
///**
// * @brief Pins the current process to a specific CPU core.
// */
//void pin_to_core(int core_id) {
//    cpu_set_t mask;
//    CPU_ZERO(&mask);
//    CPU_SET(core_id, &mask);
//    if (sched_setaffinity(0, sizeof(mask), &mask) == -1) {
//        perror("sched_setaffinity");
//        exit(EXIT_FAILURE);
//    }
//}
//
//
//// --- The Core Benchmark Function ---
//
///**
// * @brief Runs a pointer-chasing benchmark, averaging the latency over several runs.
// */
//void run_stride_benchmark(const std::vector<int>& strides_to_test, std::ofstream& output_file) {
//    const long buffer_size = 32 * 1024 * 1024;
//    char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
//    if (buffer == MAP_FAILED) {
//        perror("mmap");
//        return;
//    }
//    printf("Benchmark buffer allocated: %.2f MiB\n", (double)buffer_size / (1024 * 1024));
//
//    const long TRAVERSALS = 10000;
//    // MODIFIED: Reverted to averaging over 5 runs.
//    const int NUM_RUNS_FOR_AVERAGE = 5;
//
//    for (int stride : strides_to_test) {
//        if (stride == 0) continue;
//
//        long num_elements = buffer_size / stride;
//        printf("Testing Stride: %5d bytes (%ld elements)...", stride, num_elements);
//
//        // MODIFIED: Reverted to tracking a total for averaging.
//        double total_cycles_per_access = 0.0;
//
//        for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
//            for (long i = 0; i < num_elements - 1; ++i) {
//                *(void**)&buffer[i * stride] = (void*)&buffer[(i + 1) * stride];
//            }
//            *(void**)&buffer[(num_elements - 1) * stride] = (void*)&buffer[0];
//
//            void** p = (void**)buffer;
//            for (long i = 0; i < num_elements; ++i) {
//                p = (void**)*p;
//            }
//
//            uint64_t start_tsc = rdtsc();
//            p = (void**)buffer;
//            for (long i = 0; i < TRAVERSALS; ++i) {
//                p = (void**)*p;
//            }
//            uint64_t end_tsc = rdtsc();
//
//            volatile void* final_val = *p;
//
//            // Add this run's measurement to the total
//            total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
//        }
//
//        // Calculate the final average
//        double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
//
//        output_file << stride << "," << num_elements << "," << final_avg_cycles << std::endl;
//        printf(" Avg cycles/access: %.2f\n", final_avg_cycles);
//    }
//
//    munmap(buffer, buffer_size);
//}
//
//// --- Main Function ---
//
//int main() {
//    pin_to_core(0);
//
//    const long page_size = sysconf(_SC_PAGESIZE);
//    if (page_size == -1) {
//        perror("sysconf");
//        return 1;
//    }
//    std::cout << "Detected system page size: " << page_size << " bytes." << std::endl;
//    std::cout << "------------------------------------------" << std::endl;
//
//    std::ofstream results_file("stride_benchmark_hot_cache_avg_results.csv"); // New file name
//    if (!results_file.is_open()) {
//        std::cerr << "Failed to open output file" << std::endl;
//        return 1;
//    }
//    // MODIFIED: Header changed to avg_cycles_per_access
//    results_file << "stride_bytes,num_elements,avg_cycles_per_access" << std::endl;
//
//    const std::vector<int> strides_to_test = {
//        64, 128, 256, 512, 1024, 2048, 3072,
//        4096, // The critical value: exactly one page
//        5120, 6144, 7168, 8192, 16384, 32768, 65536
//    };
//
//    run_stride_benchmark(strides_to_test, results_file);
//
//    results_file.close();
//    std::cout << "------------------------------------------" << std::endl;
//    std::cout << "Benchmark complete. Results saved to stride_benchmark_hot_cache_avg_results.csv" << std::endl;
//
//    return 0;
//}

#include <iostream>
#include <fstream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <sys/mman.h>
#include <unistd.h>
#include <cmath>
#include <cstdio>
#include <sched.h>      // Required for sched_setaffinity

// --- Utility Functions ---

/**
 * @brief Reads the Time-Stamp Counter (TSC).
 */
static inline uint64_t rdtsc() {
    uint32_t lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

/**
 * @brief Pins the current process to a specific CPU core.
 */
void pin_to_core(int core_id) {
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(core_id, &mask);
    if (sched_setaffinity(0, sizeof(mask), &mask) == -1) {
        perror("sched_setaffinity");
        exit(EXIT_FAILURE);
    }
}


// --- The Core Benchmark Function ---

/**
 * @brief Runs a pointer-chasing benchmark in a "hot cache" scenario.
 */
void run_stride_benchmark(const std::vector<int>& strides_to_test, std::ofstream& output_file) {
    const long buffer_size = 32 * 1024 * 1024;
    char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (buffer == MAP_FAILED) {
        perror("mmap");
        return;
    }
    printf("Benchmark buffer allocated: %.2f MiB\n", (double)buffer_size / (1024 * 1024));

    const long TRAVERSALS = 10000;
    const int NUM_RUNS_FOR_MIN = 20;

    for (int stride : strides_to_test) {
        if (stride == 0) continue;

        // This is the value you wanted to track
        long num_elements = 512;//buffer_size / stride;
        printf("Testing Stride: %5d bytes (%ld elements)...", stride, num_elements);

        double min_cycles_per_access = 9999999.0;

        for (int run = 0; run < NUM_RUNS_FOR_MIN; ++run) {
            for (long i = 0; i < num_elements - 1; ++i) {
                *(void**)&buffer[i * stride] = (void*)&buffer[(i + 1) * stride];
            }
            *(void**)&buffer[(num_elements - 1) * stride] = (void*)&buffer[0];

            void** p = (void**)buffer;
            for (long i = 0; i < num_elements; ++i) {
                p = (void**)*p;
            }

            uint64_t start_tsc = rdtsc();
            p = (void**)buffer;
            for (long i = 0; i < TRAVERSALS; ++i) {
                p = (void**)*p;
            }
            uint64_t end_tsc = rdtsc();

            volatile void* final_val = *p;
            double current_measurement = (double)(end_tsc - start_tsc) / TRAVERSALS;

            if (current_measurement < min_cycles_per_access) {
                min_cycles_per_access = current_measurement;
            }
        }

        // MODIFIED: Added num_elements to the output line
        output_file << stride << "," << num_elements << "," << min_cycles_per_access << std::endl;
        printf(" Min cycles/access: %.2f\n", min_cycles_per_access);
    }

    munmap(buffer, buffer_size);
}

// --- Main Function ---

int main() {
    pin_to_core(0);

    const long page_size = sysconf(_SC_PAGESIZE);
    if (page_size == -1) {
        perror("sysconf");
        return 1;
    }
    std::cout << "Detected system page size: " << page_size << " bytes." << std::endl;
    std::cout << "------------------------------------------" << std::endl;

    std::ofstream results_file("stride_benchmark_hot_cache_results.csv");
    if (!results_file.is_open()) {
        std::cerr << "Failed to open output file" << std::endl;
        return 1;
    }
    // MODIFIED: Added num_elements to the CSV header
    results_file << "stride_bytes,num_elements,min_cycles_per_access" << std::endl;

    const std::vector<int> strides_to_test = {
        64, 128, 256, 512, 1024, 2048, 3072,
        4096, // The critical value: exactly one page
        5120, 6144, 7168, 8192, 16384, 32768, 65536
    };

    run_stride_benchmark(strides_to_test, results_file);

    results_file.close();
    std::cout << "------------------------------------------" << std::endl;
    std::cout << "Benchmark complete. Results saved to stride_benchmark_hot_cache_results.csv" << std::endl;

    return 0;
}