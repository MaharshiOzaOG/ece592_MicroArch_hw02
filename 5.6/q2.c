// amx_bf16_zero_skip.c
// AMX BF16 zero-skipping detection harness (uses _tile_dpbf16ps).
// Outputs CSV: amx_bf16_zero_skip.csv
//
// Compile example:
// gcc -O0 -std=gnu11 -march=native -mamx-bf16 -o q2 q2.c -lm
//
// Run:
// ./q2
//
// Notes:
// - Relies on helper header functions: set_tiledata_use(), init_amx_all_tiles_max(), _tile_loadd, _tile_dpbf16ps, _tile_stored, _tile_zero
// - If your intrinsics have different names, paste your header and I will adapt.

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>
#include <unistd.h>
#include <sched.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <assert.h>

// include your helper header here (the one you pasted earlier)
// change "amx_helper.h" to the actual header filename if needed
#include "amx.h"

#define CPU_CORE 2
#define REPEATS 20
#define WARMUPS 5
#define CSV_FILE "amx_bf16_zero_skip.csv"

// Matrix dims
#define M_DIM 128
#define K_DIM 128
#define N_DIM 128

// Tile config used (rows x cols) — match what init_amx_all_tiles_max() sets
#define TILE_ROWS 16
#define TILE_COLS 64

// sparsity sweep: 0,10,...,100 percent
static const int sparsity_steps = 11;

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

void pin_to_core(int core) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(core, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        perror("sched_setaffinity");
    }
}

double rnd_double() {
    return (double)rand() / (double)RAND_MAX;
}

// BF16 encoding helper: convert float -> bfloat16 representation (upper 16 bits)
static inline uint16_t float_to_bf16(float f) {
    union { uint32_t u; float f; } u;
    u.f = f;
    // BF16: take top 16 bits of IEEE-754 float32 (truncation)
    return (uint16_t)(u.u >> 16);
}

// Fill matrix A/B with BF16-encoded values per sparsity (fraction 0..1 zeros)
void fill_bf16(uint16_t *A_bf16, int rows, int cols, double sparsity) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            if (rnd_double() < sparsity) {
                A_bf16[i*cols + j] = float_to_bf16(0.0f);
            } else {
                // small values to avoid overflow/nan
                float v = (float)((rand() % 7) - 3);
                if (v == 0.0f) v = 1.0f;
                A_bf16[i*cols + j] = float_to_bf16(v);
            }
        }
    }
}

// Expected nonzero MACs (approx): M*N * K * (1-sparsity)^2
uint64_t expected_nonzero_macs(int M, int K, int N, double sA, double sB) {
    double pA = 1.0 - sA;
    double pB = 1.0 - sB;
    double per_out = (double)K * pA * pB;
    return (uint64_t)round(per_out * M * N);
}

// AMX BF16 tiled multiply using AMX intrinsics
// A_bf16: M x K matrix of bf16 (uint16_t), stored row-major
// B_bf16: K x N matrix of bf16 (uint16_t), stored row-major
// C: M x N float32 accumulator (row-major)
void amx_bf16_matmul_tiled(const uint16_t *A_bf16, const uint16_t *B_bf16, float *C,
                           int M, int K, int N,
                           int tile_r, int tile_c)
{
    // zero output
    for (int i = 0; i < M*N; ++i) C[i] = 0.0f;

    int tile_M = tile_r;
    int tile_N = tile_c;
    int tile_K = tile_c; // step K in blocks of tile_c for simplicity

    // Note: _tile_loadd expects a pointer and stride (number of elements per row) appropriate to element size.
    // For BF16, element size is 2 bytes. Some intrinsics accept stride in bytes, others in elements.
    // We assume helper's _tile_loadd interprets stride as number of elements per row (like cols).
    for (int ii = 0; ii < M; ii += tile_M) {
        for (int jj = 0; jj < N; jj += tile_N) {
            for (int kk = 0; kk < K; kk += tile_K) {
                int imax = (ii + tile_M < M) ? ii + tile_M : M;
                int jmax = (jj + tile_N < N) ? jj + tile_N : N;
                int kmax = (kk + tile_K < K) ? kk + tile_K : K;

                for (int i = ii; i < imax; i += tile_M) {
                    for (int k = kk; k < kmax; k += tile_K) {
                        for (int j = jj; j < jmax; j += tile_N) {
                            // pointers to blocks
                            // A block: rows i..i+tile_M-1, cols k..k+tile_K-1
                            // B block: rows k..k+tile_K-1, cols j..j+tile_N-1
                            const uint16_t *Ap = &A_bf16[i*K + k];
                            const uint16_t *Bp = &B_bf16[k*N + j];
                            float *Cp = &C[i*N + j];

                            // Load A into tmm0, B into tmm1. Use tile load for BF16.
                            // The stride for A (distance between successive rows) is K elements (bf16 elements).
                            _tile_loadd(0, (void*)Ap, K);
                            _tile_loadd(1, (void*)Bp, N);
                            // zero accumulator tile tmm2
                            _tile_zero(2);
                            // DPBF16PS: tmm2 += tmm0 (bf16) dot tmm1 (bf16) -> accumulate as fp32
                            _tile_dpbf16ps(2, 0, 1);
                            // store accumulator back into C-block (float32)
                            _tile_stored(2, (void*)Cp, N);
                        }
                    }
                }
            }
        }
    }
}

int main() {
    srand((unsigned)time(NULL));
    pin_to_core(CPU_CORE);

    // Enable AMX via helper
    if (!set_tiledata_use()) {
        fprintf(stderr, "ERROR: set_tiledata_use() failed. Are you privileged? XCOMP not allowed?\n");
        return 1;
    }
    if (!init_amx_all_tiles_max()) {
        fprintf(stderr, "ERROR: init_amx_all_tiles_max() failed.\n");
        return 1;
    }
    fprintf(stderr, "AMX tile config loaded\n");

    int M = M_DIM, K = K_DIM, N = N_DIM;

    uint16_t *A_bf16 = aligned_alloc(64, M * K * sizeof(uint16_t));
    uint16_t *B_bf16 = aligned_alloc(64, K * N * sizeof(uint16_t));
    float *C = aligned_alloc(64, M * N * sizeof(float));
    if (!A_bf16 || !B_bf16 || !C) { perror("alloc"); return 1; }

    FILE *f = fopen(CSV_FILE, "w");
    if (!f) { perror("fopen"); return 1; }
    fprintf(f, "sparsity_pct,tile_rows,tile_cols,cycles_avg,cycles_std,nonzero_macs\n");

    for (int s = 0; s < sparsity_steps; ++s) {
        double sparsity = (double)s / (double)(sparsity_steps - 1);
        fill_bf16(A_bf16, M, K, sparsity);
        fill_bf16(B_bf16, K, N, sparsity);

        // warmups
        for (int w = 0; w < WARMUPS; ++w) {
            amx_bf16_matmul_tiled(A_bf16, B_bf16, C, M, K, N, TILE_ROWS, TILE_COLS);
        }

        uint64_t times[REPEATS];
        for (int r = 0; r < REPEATS; ++r) {
            uint64_t t0 = rdtsc_begin();
            amx_bf16_matmul_tiled(A_bf16, B_bf16, C, M, K, N, TILE_ROWS, TILE_COLS);
            uint64_t t1 = rdtsc_end();
            times[r] = t1 - t0;
        }

        double mean = 0.0;
        for (int r = 0; r < REPEATS; ++r) mean += (double)times[r];
        mean /= (double)REPEATS;
        double var = 0.0;
        for (int r = 0; r < REPEATS; ++r) { double d = (double)times[r] - mean; var += d*d; }
        var /= (double)REPEATS;
        double std = sqrt(var);

        uint64_t nz = expected_nonzero_macs(M, K, N, sparsity, sparsity);

        fprintf(f, "%d,%d,%d,%.2f,%.2f,%" PRIu64 "\n",
                (int)round(100.0 * sparsity), TILE_ROWS, TILE_COLS, mean, std, nz);
        fflush(f);
        fprintf(stderr, "sparsity=%d%% mean=%.2f cycles\n", (int)round(100.0*sparsity), mean);
    }

    fclose(f);
    free(A_bf16); free(B_bf16); free(C);
    printf("Done. Results in %s\n", CSV_FILE);
    return 0;
}
