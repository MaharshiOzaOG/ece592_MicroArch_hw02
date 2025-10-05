#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <cstdint>
#include <iomanip>
#include <fstream>

// ====================================================================================
// Part 1: Setup, Core Benchmark Logic, and rdtscp helper
// ====================================================================================

// Note: This benchmark is specific to x86-64 architectures.
#if defined(__x86_64__) || defined(_M_X64)
/**
 * @brief Reads the Time-Stamp Counter using the rdtscp instruction.
 * @return A 64-bit unsigned integer representing the current CPU cycle count.
 */
inline uint64_t rdtscp_ticks() {
    uint32_t lo, hi;
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi) :: "ecx");
    return ((uint64_t)hi << 32) | lo;
}
#else
#error "This benchmark requires an x86-64 architecture for the rdtscp instruction."
#endif


// --- The following functions are unchanged ---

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

template<int N>
inline void insert_nops() {
    if constexpr (N > 0) {
        __asm__ volatile ("nop");
        insert_nops<N - 1>();
    }
}

template<int N_NOPS>
void* benchmark_loop(void* p, long iterations) {
    for (long i = 0; i < iterations; ++i) {
        p = *(void**)p;
        insert_nops<N_NOPS>();
    }
    return p;
}

#define GEN_CASES_10(base) \
    case base+0: return benchmark_loop<base+0>(p, iterations); case base+1: return benchmark_loop<base+1>(p, iterations); \
    case base+2: return benchmark_loop<base+2>(p, iterations); case base+3: return benchmark_loop<base+3>(p, iterations); \
    case base+4: return benchmark_loop<base+4>(p, iterations); case base+5: return benchmark_loop<base+5>(p, iterations); \
    case base+6: return benchmark_loop<base+6>(p, iterations); case base+7: return benchmark_loop<base+7>(p, iterations); \
    case base+8: return benchmark_loop<base+8>(p, iterations); case base+9: return benchmark_loop<base+9>(p, iterations);
#define GEN_CASES_100(base) \
    GEN_CASES_10(base+0) GEN_CASES_10(base+10) GEN_CASES_10(base+20) GEN_CASES_10(base+30) GEN_CASES_10(base+40) \
    GEN_CASES_10(base+50) GEN_CASES_10(base+60) GEN_CASES_10(base+70) GEN_CASES_10(base+80) GEN_CASES_10(base+90)

void* run_test(int nops, void* p, long iterations) {
    switch (nops) {
        GEN_CASES_100(0) GEN_CASES_100(100) GEN_CASES_100(200) GEN_CASES_100(300)
        default: return nullptr;
    }
}


// ====================================================================================
// Part 2: Main Execution Driver (Ticks-Only Output)
// ====================================================================================

int main() {
    const size_t BUFFER_SIZE = 32 * 1024 * 1024;
    const long ITERATIONS = 100000;
    const int MAX_NOPS = 300;
    const std::string filename = "rob_size.csv";

    std::cout << "Setting up pointer-chasing array (" << BUFFER_SIZE / (1024 * 1024) << " MB)..." << std::endl;
    void** buffer = create_pointer_chasing_array(BUFFER_SIZE);
    void* p = buffer;

    // --- File Output Setup ---
    std::ofstream outfile(filename);
    if (!outfile.is_open()) {
        std::cerr << "Error: Could not open " << filename << " for writing." << std::endl;
        delete[] buffer; return 1;
    }

    // Warm-up phase
    std::cout << "Warming up..." << std::endl;
    volatile void* sink = run_test(1, p, ITERATIONS);
    p = (void*)sink;

    std::cout << "\nStarting measurement... Output will be saved to " << filename << std::endl;
    
    // Write the header row for the CSV file.
    outfile << "NOPs,Avg_Ticks\n";

    for (int n = 0; n <= MAX_NOPS; ++n) {
        uint64_t start_ticks = rdtscp_ticks();
        p = run_test(n, p, ITERATIONS);
        uint64_t end_ticks = rdtscp_ticks();

        if (p == nullptr) {
            std::cerr << "NOP count " << n << " is not supported. Stopping." << std::endl;
            break;
        }

        uint64_t total_ticks = end_ticks - start_ticks;
        double avg_ticks_per_iteration = (double)total_ticks / ITERATIONS;
        
        std::cout << "Testing NOPs = " << std::setw(3) << n << " -> Avg Ticks: " << std::fixed << std::setprecision(2) << avg_ticks_per_iteration << std::endl;
        outfile << n << "," << std::fixed << std::setprecision(2) << avg_ticks_per_iteration << "\n";
    }

    outfile.close();
    std::cout << "\nMeasurement complete. Results saved to " << filename << "." << std::endl;

    delete[] buffer;
    return 0;
}