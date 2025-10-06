// //Compile:- g++ -O0 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o tlb_benchmarks tlb_benchmarks_q1.cc
// //Run:-    ./tlb_benchmarks
// //Output:- 2 csv files named (tlb_capacity.csv) and (tlb_associativity.csv)

// #include <iostream>
// #include <fstream>
// #include <vector>
// #include <numeric>
// #include <algorithm>
// #include <random>
// #include <sys/mman.h>
// #include <unistd.h>
// #include <cmath>
// #include <cstdio>
// #include <emmintrin.h> // For _mm_clflush

// // (rdtsc() and pin_to_core() functions remain the same)
// static inline uint64_t rdtsc() {
//     uint32_t lo, hi;
//     __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
//     return ((uint64_t)hi << 32) | lo;
// }
// void pin_to_core(int core_id) {
//     cpu_set_t mask;
//     CPU_ZERO(&mask);
//     CPU_SET(core_id, &mask);
//     sched_setaffinity(0, sizeof(mask), &mask);
// }

// // Benchmark for overall TLB Capacity (random access)
// void run_capacity_benchmark(long page_size, const std::vector<int>& pages_to_test, std::ofstream& output_file) {


//     int mmap_flags = MAP_PRIVATE | MAP_ANONYMOUS;
//     if (page_size > sysconf(_SC_PAGESIZE)) {
//         mmap_flags |= MAP_HUGETLB;
//         if (page_size == 2 * 1024 * 1024) { mmap_flags |= (21 << MAP_HUGE_SHIFT); }
//     }
//     const int max_pages = pages_to_test.back();
//     const long buffer_size = (long)max_pages * page_size;
//     char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, mmap_flags, -1, 0);
//     if (buffer == MAP_FAILED) {
//         std::cerr << "mmap failed for capacity test with page size " << page_size << std::endl;
//         return;
//     }


//     printf("Capacity test buffer allocated: %.2f KiB\n", (double)buffer_size / (1024));
//     const long TRAVERSALS = 1000;
//     const int NUM_RUNS_FOR_AVERAGE = 5;
//     std::cout << "Testing Capacity for page size: " << page_size / 1024 << " KiB..." << std::endl;
//     for (int num_pages : pages_to_test) {
//         double total_cycles_per_access = 0.0;
//         for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
//             std::vector<int> indices(num_pages);
//             std::iota(indices.begin(), indices.end(), 0);
//             std::random_device rd;
//             std::mt19937 g(rd());
//             std::shuffle(indices.begin(), indices.end(), g);

//             //Setting a loop
//             for (int i = 0; i < num_pages - 1; ++i) { *(void**)&buffer[indices[i] * page_size] = (void*)&buffer[indices[i+1] * page_size]; }
//             *(void**)&buffer[indices[num_pages - 1] * page_size] = (void*)&buffer[indices[0] * page_size];

//             // Optional: flush each page from cache
            
//             for (int i = 0; i < num_pages; ++i) {
//                 _mm_clflush(&buffer[indices[i] * page_size]);
//             }
            

//             void** p = (void**)buffer;
//             for (long i = 0; i < num_pages; ++i) { p = (void**)*p; }
//             uint64_t start_tsc = rdtsc();
//             p = (void**)buffer;
//             for (long i = 0; i < TRAVERSALS; ++i) { p = (void**)*p; }
//             uint64_t end_tsc = rdtsc();
//             volatile void* final_val = *p;
//             total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
//         }
//         double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
//         output_file << num_pages << "," << page_size << "," << final_avg_cycles << std::endl;
//     }
//     munmap(buffer, buffer_size);
// }

// // Benchmark for TLB Associativity (strided access)
// void run_associativity_benchmark(long page_size, int num_sets, std::ofstream& output_file) {
//     const int max_ways_to_test = 32;
//     const long buffer_size = (long)max_ways_to_test * num_sets * page_size;
//     int mmap_flags = MAP_PRIVATE | MAP_ANONYMOUS;
//     if (page_size > sysconf(_SC_PAGESIZE)) {
//         mmap_flags |= MAP_HUGETLB;
//         if (page_size == 2 * 1024 * 1024) { mmap_flags |= (21 << MAP_HUGE_SHIFT); }
//     }
//     char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, mmap_flags, -1, 0);
//     if (buffer == MAP_FAILED) {
//         std::cerr << "mmap failed for associativity test with page size " << page_size << std::endl;
//         return;
//     }
//     printf("Associativity test buffer allocated: %.2f MiB\n", (double)buffer_size / (1024 * 1024));
//     const long TRAVERSALS = 1000;
//     const int NUM_RUNS_FOR_AVERAGE = 5;
//     std::cout << "Testing Associativity for page size: " << page_size / 1024 << " KiB (assuming " << num_sets << " sets)..." << std::endl;
//     for (int ways = 1; ways <= max_ways_to_test; ++ways) {
//         double total_cycles_per_access = 0.0;
//         for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
//             std::vector<int> indices;
//             for (int i = 0; i < ways; ++i) {
//                 indices.push_back(i * num_sets);
//             }
//             std::random_device rd;
//             std::mt19937 g(rd());
//             std::shuffle(indices.begin(), indices.end(), g);
            
            
//             for (size_t i = 0; i < indices.size() - 1; ++i) { *(void**)&buffer[indices[i] * page_size] = (void*)&buffer[indices[i+1] * page_size]; }
//             *(void**)&buffer[indices.back() * page_size] = (void*)&buffer[indices.front() * page_size];
//             void** p = (void**)&buffer[indices.front() * page_size];
            
//             for (int i : indices) {
//                     _mm_clflush(&buffer[i * page_size]);
//                 }
            
//             for (long i = 0; i < ways; ++i) { p = (void**)*p; }


//             uint64_t start_tsc = rdtsc();
//             p = (void**)&buffer[indices.front() * page_size];
//             for (long i = 0; i < TRAVERSALS; ++i) { p = (void**)*p; }
//             uint64_t end_tsc = rdtsc();
//             volatile void* final_val = *p;
//             total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
//         }
//         double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
//         output_file << ways << "," << page_size << "," << final_avg_cycles << std::endl;
//     }
//     munmap(buffer, buffer_size);
// }

// int main() {
//     pin_to_core(0);
    
//     // --- NEW: Get the system's default page size automatically ---
//     const long page_size = sysconf(_SC_PAGESIZE);
//     if (page_size == -1) {
//         perror("sysconf");
//         return 1;
//     }
//     std::cout << "Detected system page size: " << page_size << " bytes." << std::endl;

//     std::ofstream capacity_file("tlb_capacity.csv");
//     if (!capacity_file.is_open()) {
//         std::cerr << "Failed to open output file." << std::endl;
//         return 1;
//     }

//     // --- Part 1: Capacity Test for the default page size ---
//     capacity_file << "capacity_test_pages,page_size_bytes,avg_cycles_per_access" << std::endl;
//     const std::vector<int> capacity_tests = {
//         2, 4, 8, 16, 32, 48, 64, 96, 128, 192, 256, 384, 512, 768, 
//          1024, 1536, 2048, 3072, 4096, 8192, 16384, 32768, 65536, 131072,
//          262144, 524288
//     };
//     run_capacity_benchmark(page_size, capacity_tests, capacity_file);
//     capacity_file.close();

//     // --- Part 2: Associativity Test for the default page size ---
//     std::ofstream associativity_file("tlb_associativity.csv");
//     if(!associativity_file.is_open()){
//         std::cerr << "Failed to open tlb_associativity.csv" << std::endl;
//         return 1;
//     }
//     associativity_file << "associativity_test_ways,page_size_bytes,avg_cycles_per_access" << std::endl;
//     // We assume the L2 TLB (STLB) has 512 entries and is 8-way associative, so it has 64 sets.
//     // This is a common starting point for a 4KiB page size test.
//     const int assumed_stlb_sets = 64; 
//     run_associativity_benchmark(page_size, assumed_stlb_sets, associativity_file);
    
//     std::cout << "Benchmark complete. Results saved to tlb_results_default_ps.csv" << std::endl;
//     associativity_file.close();
//     return 0;
// }


// Compile: g++ -O0 -fno-tree-vectorize -fno-unroll-loops -march=x86-64 -o tlb_benchmarks tlb_benchmarks_q1.cc
// Run:     ./tlb_benchmarks
// Output:  2 csv files named (tlb_capacity.csv) and (tlb_associativity.csv)

#include <iostream>
#include <fstream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <sys/mman.h>
#include <unistd.h>
#include <cmath>
#include <cstdio>
#include <emmintrin.h> // For _mm_mfence

// --- NEW HELPER FUNCTIONS ---

// Gets the system's L3 cache size in bytes. Falls back to L2 or L1 if needed.
long get_llc_size() {
    long size = sysconf(_SC_LEVEL3_CACHE_SIZE);
    if (size > 0) return size;
    size = sysconf(_SC_LEVEL2_CACHE_SIZE);
    if (size > 0) return size;
    return sysconf(_SC_LEVEL1_DCACHE_SIZE);
}

// Thrashes the cache by writing to a buffer larger than the LLC.
void flush_all_caches(volatile char* eviction_buffer, long size) {
    for (long i = 0; i < size; ++i) {
        eviction_buffer[i]++;
    }
}

// --- UTILITY FUNCTIONS (rdtsc, pin_to_core) ---
static inline uint64_t rdtsc() {
    uint32_t lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

void pin_to_core(int core_id) {
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(core_id, &mask);
    sched_setaffinity(0, sizeof(mask), &mask);
}

// --- BENCHMARK FUNCTIONS (MODIFIED) ---

void run_capacity_benchmark(long page_size, const std::vector<int>& pages_to_test, std::ofstream& output_file, volatile char* eviction_buffer, long eviction_size) {
    int mmap_flags = MAP_PRIVATE | MAP_ANONYMOUS;
    if (page_size > sysconf(_SC_PAGESIZE)) {
        mmap_flags |= MAP_HUGETLB;
        if (page_size == 2 * 1024 * 1024) { mmap_flags |= (21 << MAP_HUGE_SHIFT); }
    }
    const int max_pages = pages_to_test.back();
    const long buffer_size = (long)max_pages * page_size;
    char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, mmap_flags, -1, 0);
    if (buffer == MAP_FAILED) {
        std::cerr << "mmap failed for capacity test." << std::endl;
        return;
    }
    printf("Capacity test buffer allocated: %.2f KiB\n", (double)buffer_size / 1024);

    const long TRAVERSALS = 1000;
    const int NUM_RUNS_FOR_AVERAGE = 5;
    std::cout << "Testing Capacity for page size: " << page_size / 1024 << " KiB..." << std::endl;

    for (int num_pages : pages_to_test) {
        double total_cycles_per_access = 0.0;
        for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
            std::vector<int> indices(num_pages);
            std::iota(indices.begin(), indices.end(), 0);
            std::random_device rd;
            std::mt19937 g(rd());
            std::shuffle(indices.begin(), indices.end(), g);

            for (int i = 0; i < num_pages - 1; ++i) { *(void**)&buffer[indices[i] * page_size] = (void*)&buffer[indices[i+1] * page_size]; }
            *(void**)&buffer[indices[num_pages - 1] * page_size] = (void*)&buffer[indices[0] * page_size];

            

            void** p = (void**)buffer;
            for (long i = 0; i < num_pages; ++i) { p = (void**)*p; }

            // MODIFIED: Thrash all caches instead of flushing pages individually
            flush_all_caches(eviction_buffer, eviction_size);
            _mm_mfence(); // Memory fence ensures thrashing is complete

            uint64_t start_tsc = rdtsc();
            p = (void**)buffer;
            for (long i = 0; i < TRAVERSALS; ++i) { p = (void**)*p; }
            uint64_t end_tsc = rdtsc();

            volatile void* final_val = *p;
            total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
        }
        double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
        output_file << num_pages << "," << page_size << "," << final_avg_cycles << std::endl;
    }
    munmap(buffer, buffer_size);
}

void run_associativity_benchmark(long page_size, int num_sets, std::ofstream& output_file, volatile char* eviction_buffer, long eviction_size) {
    const int max_ways_to_test = 32;
    const long buffer_size = (long)max_ways_to_test * num_sets * page_size;
    int mmap_flags = MAP_PRIVATE | MAP_ANONYMOUS;
    if (page_size > sysconf(_SC_PAGESIZE)) {
        mmap_flags |= MAP_HUGETLB;
        if (page_size == 2 * 1024 * 1024) { mmap_flags |= (21 << MAP_HUGE_SHIFT); }
    }
    char* buffer = (char*)mmap(nullptr, buffer_size, PROT_READ | PROT_WRITE, mmap_flags, -1, 0);
    if (buffer == MAP_FAILED) {
        std::cerr << "mmap failed for associativity test." << std::endl;
        return;
    }
    printf("Associativity test buffer allocated: %.2f MiB\n", (double)buffer_size / (1024.0 * 1024.0));

    const long TRAVERSALS = 1000;
    const int NUM_RUNS_FOR_AVERAGE = 5;
    std::cout << "Testing Associativity for page size: " << page_size / 1024 << " KiB (assuming " << num_sets << " sets)..." << std::endl;

    for (int ways = 1; ways <= max_ways_to_test; ++ways) {
        double total_cycles_per_access = 0.0;
        for (int run = 0; run < NUM_RUNS_FOR_AVERAGE; ++run) {
            std::vector<int> indices;
            for (int i = 0; i < ways; ++i) { indices.push_back(i * num_sets); }
            std::random_device rd;
            std::mt19937 g(rd());
            std::shuffle(indices.begin(), indices.end(), g);

            for (size_t i = 0; i < indices.size() - 1; ++i) { *(void**)&buffer[indices[i] * page_size] = (void*)&buffer[indices[i+1] * page_size]; }
            *(void**)&buffer[indices.back() * page_size] = (void*)&buffer[indices.front() * page_size];

            

            void** p = (void**)&buffer[indices.front() * page_size];
            for (long i = 0; i < ways; ++i) { p = (void**)*p; }

            // MODIFIED: Thrash all caches
            flush_all_caches(eviction_buffer, eviction_size);
            _mm_mfence(); // Memory fence
            
            uint64_t start_tsc = rdtsc();
            p = (void**)&buffer[indices.front() * page_size];
            for (long i = 0; i < TRAVERSALS; ++i) { p = (void**)*p; }
            uint64_t end_tsc = rdtsc();

            volatile void* final_val = *p;
            total_cycles_per_access += (double)(end_tsc - start_tsc) / TRAVERSALS;
        }
        double final_avg_cycles = total_cycles_per_access / NUM_RUNS_FOR_AVERAGE;
        output_file << ways << "," << page_size << "," << final_avg_cycles << std::endl;
    }
    munmap(buffer, buffer_size);
}

// --- MAIN FUNCTION (MODIFIED) ---

int main() {
    pin_to_core(0);

    // --- NEW: Setup for cache thrashing ---
    long llc_size = get_llc_size();
    if (llc_size <= 0) {
        std::cerr << "Could not determine cache size. Aborting." << std::endl;
        return 1;
    }
    const long eviction_size = llc_size * 2; // Make it 2x the LLC size to be safe
    volatile char* eviction_buffer = new volatile char[eviction_size];
    std::cout << "Detected LLC size: " << llc_size / 1024 << " KiB. "
              << "Allocated eviction buffer: " << eviction_size / (1024 * 1024) << " MiB." << std::endl;

    const long page_size = sysconf(_SC_PAGESIZE);
    if (page_size == -1) {
        perror("sysconf");
        delete[] eviction_buffer;
        return 1;
    }
    std::cout << "Detected system page size: " << page_size << " bytes." << std::endl;

    // --- Part 1: Capacity Test ---
    std::ofstream capacity_file("tlb_capacity.csv");
    capacity_file << "capacity_test_pages,page_size_bytes,avg_cycles_per_access" << std::endl;
    const std::vector<int> capacity_tests = {
        2, 4, 8, 16, 20, 24, 32, 36, 48, 55, 64, 96, 128, 192, 256, 384, 512, 768, 1024,
        1536, 2048, 3072, 4096//,8192, 16384, 32768, 65536, 131072, 262144, 524288
    };
    run_capacity_benchmark(page_size, capacity_tests, capacity_file, eviction_buffer, eviction_size);
    capacity_file.close();

    // --- Part 2: Associativity Test ---
    std::ofstream associativity_file("tlb_associativity.csv");
    associativity_file << "associativity_test_ways,page_size_bytes,avg_cycles_per_access" << std::endl;
    const int assumed_stlb_sets = 64; 
    run_associativity_benchmark(page_size, assumed_stlb_sets, associativity_file, eviction_buffer, eviction_size);
    associativity_file.close();

    std::cout << "Benchmark complete. Results saved to tlb_capacity.csv and tlb_associativity.csv" << std::endl;
    delete[] eviction_buffer; // Clean up
    return 0;
}