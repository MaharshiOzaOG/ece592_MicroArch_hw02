#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <cstdint>
#include <iomanip>
#include <fstream>

// ====================================================================================
// Part 1: Setup and Core Primitives (rdtscp, pointer-chasing array)
// ====================================================================================

// Note: This benchmark is specific to x86-64 architectures due to inline assembly.
#if defined(__x86_64__) || defined(_M_X64)
/**
 * @brief Reads the Time-Stamp Counter using the rdtscp instruction.
 * @return A 64-bit unsigned integer representing the current CPU cycle count.
 */
inline uint64_t rdtscp_ticks() {
    uint32_t lo, hi;
    // rdtscp is a serializing instruction, ensuring prior instructions are complete.
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi) :: "ecx");
    return ((uint64_t)hi << 32) | lo;
}
#else
#error "This benchmark requires an x86-64 architecture for the rdtscp instruction."
#endif

/**
 * @brief Creates a large, shuffled array for pointer chasing to ensure cache misses.
 */
void** create_pointer_chasing_array(size_t size_in_bytes) {
    size_t num_elements = size_in_bytes / sizeof(void*);
    void** buffer = new void*[num_elements];
    std::vector<size_t> indices(num_elements);
    std::iota(indices.begin(), indices.end(), 0);
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(indices.begin(), indices.end(), g);
    for (size_t i = 0; i < num_elements - 1; ++i) {
        buffer[indices[i]] = (void*)&buffer[indices[i + 1]];
    }
    buffer[indices[num_elements - 1]] = (void*)&buffer[indices[0]];
    return buffer;
}

// ====================================================================================
// Part 2: Core Benchmark Logic with ADD Chain
// ====================================================================================

/**
 * @brief A recursive template to generate a dependency chain of exactly N 'add' instructions.
 * The 'volatile' and clobber list ("rax") are essential to prevent the compiler
 * from optimizing away these instructions.
 */
template<int N>
inline void insert_add_chain() {
    if constexpr (N > 0) {
        __asm__ volatile ("add %%rax, %%rax" ::: "rax");
        insert_add_chain<N - 1>();
    }
}

/**
 * @brief The main benchmark loop. Performs pointer chasing with a specific number of
 * 'add' instructions between each load to pressure the PRF.
 */
template<int N_ADDS>
void* benchmark_loop_prf(void* p, long iterations) {
    for (long i = 0; i < iterations; ++i) {
        // This pointer-chasing load is the long-latency instruction.
        p = *(void**)p;
        // These filler instructions consume destination registers.
        insert_add_chain<N_ADDS>();
    }
    return p;
}

// Helper macros to generate the switch cases for the dispatcher function.
#define GEN_PRF_CASES_10(base) \
    case base+0: return benchmark_loop_prf<base+0>(p, iterations); case base+1: return benchmark_loop_prf<base+1>(p, iterations); \
    case base+2: return benchmark_loop_prf<base+2>(p, iterations); case base+3: return benchmark_loop_prf<base+3>(p, iterations); \
    case base+4: return benchmark_loop_prf<base+4>(p, iterations); case base+5: return benchmark_loop_prf<base+5>(p, iterations); \
    case base+6: return benchmark_loop_prf<base+6>(p, iterations); case base+7: return benchmark_loop_prf<base+7>(p, iterations); \
    case base+8: return benchmark_loop_prf<base+8>(p, iterations); case base+9: return benchmark_loop_prf<base+9>(p, iterations);
#define GEN_PRF_CASES_100(base) \
    GEN_PRF_CASES_10(base+0) GEN_PRF_CASES_10(base+10) GEN_PRF_CASES_10(base+20) GEN_PRF_CASES_10(base+30) GEN_PRF_CASES_10(base+40) \
    GEN_PRF_CASES_10(base+50) GEN_PRF_CASES_10(base+60) GEN_PRF_CASES_10(base+70) GEN_PRF_CASES_10(base+80) GEN_PRF_CASES_10(base+90)

void* run_test(int num_adds, void* p, long iterations) {
    switch (num_adds) {
        GEN_PRF_CASES_100(0) GEN_PRF_CASES_100(100) GEN_PRF_CASES_100(200) GEN_PRF_CASES_100(300)
        default: return nullptr;
    }
}

// ====================================================================================
// Part 3: Main Execution Driver
// ====================================================================================

int main() {
    const size_t BUFFER_SIZE = 32 * 1024 * 1024;
    const long ITERATIONS = 100000;
    const int MAX_ADDS = 300;
    const std::string filename = "prf_size.csv";

    std::cout << "Setting up pointer-chasing array (" << BUFFER_SIZE / (1024 * 1024) << " MB)..." << std::endl;
    void** buffer = create_pointer_chasing_array(BUFFER_SIZE);
    void* p = buffer;

    std::ofstream outfile(filename);
    if (!outfile.is_open()) {
        std::cerr << "Error: Could not open " << filename << " for writing." << std::endl;
        delete[] buffer; return 1;
    }

    std::cout << "Warming up..." << std::endl;
    volatile void* sink = run_test(1, p, ITERATIONS);
    p = (void*)sink;

    std::cout << "\nStarting measurement... Output will be saved to " << filename << std::endl;
    outfile << "ADDs,Avg_Ticks\n";

    for (int n = 0; n <= MAX_ADDS; ++n) {
        uint64_t start_ticks = rdtscp_ticks();
        p = run_test(n, p, ITERATIONS);
        uint64_t end_ticks = rdtscp_ticks();

        if (p == nullptr) {
            std::cerr << "ADD count " << n << " is not supported. Stopping." << std::endl;
            break;
        }

        double avg_ticks_per_iteration = (double)(end_ticks - start_ticks) / ITERATIONS;
        
        std::cout << "Testing ADDs = " << std::setw(3) << n << " -> Avg Ticks: " << std::fixed << std::setprecision(2) << avg_ticks_per_iteration << std::endl;
        outfile << n << "," << std::fixed << std::setprecision(2) << avg_ticks_per_iteration << "\n";
    }

    outfile.close();
    std::cout << "\nMeasurement complete. Results saved to " << filename << "." << std::endl;

    delete[] buffer;
    return 0;
}
