// amx_int8_zero_skip.c
// AMX INT8 zero-skipping detection harness (Option A: tile loads + tile_dpbssd).
// Outputs CSV: amx_int8_zero_skip.csv
//
// Requirements:
// - helper header (amx_helper.h) providing init_amx_all_tiles_max(), set_tiledata_use(), etc.
// - compile with AMX INT8 enabled: -mamx-int8
//
// Compile example:
// gcc -O0 -mavx512f -mamx-int8 -mamx-tile -march=native -std=gnu11 q1.c -o q1 -lm
//
// Run:
// ./q1
//
// Output:
// amx_int8_zero_skip.csv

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
// change "amx_helper.h" to the real filename if needed
#include "amx.h"

#define CPU_CORE 2
#define REPEATS 20
#define WARMUPS 5
#define CSV_FILE "amx_int8_zero_skip.csv"

// Matrix global dims (must be multiples of tile rows/cols used)
// Keep moderate to avoid long runtimes
#define M_DIM 128
#define K_DIM 128
#define N_DIM 128

// tile config used (rows x cols) — choose typical AMX tile dims supported by helper
// The helper earlier defines MAX_ROWS=16, MAX_COLS=64. We'll use tile_rows=16, tile_cols=64.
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
        // not fatal
    }
}

double rnd_double() {
    return (double)rand() / (double)RAND_MAX;
}

// Fill int8 matrix with given sparsity (fraction 0..1 of zeros)
void fill_int8(int8_t *A, int rows, int cols, double sparsity) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            if (rnd_double() < sparsity) {
                A[i*cols + j] = 0;
            } else {
                int v = (rand() % 7) - 3; // -3..3
                if (v == 0) v = 1;
                A[i*cols + j] = (int8_t)v;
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

// AMX INT8 tiled multiply using tile intrinsics
// We assume tiles are configured via init_amx_all_tiles_max() before calling this.
void amx_int8_matmul_tiled(const int8_t *A, const int8_t *B, int32_t *C,
                           int M, int K, int N,
                           int tile_r, int tile_c) {
    // zero output
    for (int i=0;i<M*N;i++) C[i] = 0;

    // tiles: iterate over blocks sized (tile_r x tile_c) for A's rows and B's cols
    // For INT8 AMX, typically tile dims: rows <= 16, cols <= 64 (as configured)
    // We'll use _tile_loadd and _tile_stored + _tile_dpbssd
    // NOTE: intrinsics names: _tile_loadd(tmm, ptr, stride), _tile_dpbssd(dst, a, b), _tile_stored(tmm, ptr, stride)
    // Use stride = number of elements between successive rows in memory. For int8, stride=K (A) or N (B) as bytes.

    int tile_M = tile_r;
    int tile_N = tile_c; // columns processed per tile in B
    int tile_K = tile_c; // we will step K in tile_c chunks for simplicity

    for (int ii = 0; ii < M; ii += tile_M) {
        for (int jj = 0; jj < N; jj += tile_N) {
            for (int kk = 0; kk < K; kk += tile_K) {
                int imax = (ii + tile_M < M) ? ii + tile_M : M;
                int jmax = (jj + tile_N < N) ? jj + tile_N : N;
                int kmax = (kk + tile_K < K) ? kk + tile_K : K;

                // For each small microtile, load into AMX tiles and compute
                // We'll iterate rows of A-block and cols of B-block in tile-sized steps
                for (int i = ii; i < imax; i += tile_M) {
                    for (int k = kk; k < kmax; k += tile_K) {
                        for (int j = jj; j < jmax; j += tile_N) {
                            // pointers to blocks
                            const int8_t *Ap = &A[i*K + k]; // A block: tile_M x tile_K
                            const int8_t *Bp = &B[k*N + j]; // B block: tile_K x tile_N
                            int32_t *Cp = &C[i*N + j];

                            // Load A into tmm0, B into tmm1, tmm2 accumulator zero / loaded from C if desired.
                            // Use tile load: stride in bytes between successive rows is K (for A) and N (for B).
                            // The intrinsics accept stride in number of bytes or words depending on implementation;
                            // in many headers, the stride is given in bytes/element-size adjusted manner.
                            // We'll use raw intrinsics assuming they exist:
                            _tile_loadd(0, (void*)Ap, K);   // load A-block into tmm0
                            _tile_loadd(1, (void*)Bp, N);   // load B-block into tmm1
                            // zero accumulator tile (tmm2)
                            _tile_zero(2);
                            // DPBSSD: tmm2 += tmm0 dot tmm1 (signed int8 -> int32)
                            _tile_dpbssd(2, 0, 1);
                            // store accumulator back into C-block (int32)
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

    // First, try to enable AMX via helper
    if (!set_tiledata_use()) {
        fprintf(stderr, "ERROR: set_tiledata_use() failed. Are you root? Is kernel configured for XCOMP?\n");
        return 1;
    }
    if (!init_amx_all_tiles_max()) {
        fprintf(stderr, "ERROR: init_amx_all_tiles_max() failed. Check tile config support.\n");
        return 1;
    }
    fprintf(stderr, "AMX tile config loaded (using helper)\n");

    // Allocate matrices
    int M = M_DIM, K = K_DIM, N = N_DIM;
    int8_t *A = aligned_alloc(64, M * K * sizeof(int8_t));
    int8_t *B = aligned_alloc(64, K * N * sizeof(int8_t));
    int32_t *C = aligned_alloc(64, M * N * sizeof(int32_t));
    if (!A || !B || !C) { perror("alloc"); return 1; }

    FILE *f = fopen(CSV_FILE, "w");
    if (!f) { perror("fopen"); return 1; }
    fprintf(f, "sparsity_pct,tile_rows,tile_cols,cycles_avg,cycles_std,nonzero_macs\n");

    for (int s = 0; s < sparsity_steps; ++s) {
        double sparsity = (double)s / (double)(sparsity_steps - 1); // 0.0 .. 1.0
        // Fill A and B with same sparsity
        fill_int8(A, M, K, sparsity);
        fill_int8(B, K, N, sparsity);

        // warmups
        for (int w=0; w < WARMUPS; ++w) {
            amx_int8_matmul_tiled(A, B, C, M, K, N, TILE_ROWS, TILE_COLS);
        }

        uint64_t times[REPEATS];
        for (int r=0; r < REPEATS; ++r) {
            uint64_t t0 = rdtsc_begin();
            amx_int8_matmul_tiled(A, B, C, M, K, N, TILE_ROWS, TILE_COLS);
            uint64_t t1 = rdtsc_end();
            times[r] = t1 - t0;
        }
        double mean = 0.0;
        for (int r=0;r<REPEATS;r++) mean += (double)times[r];
        mean /= (double)REPEATS;
        double var = 0.0;
        for (int r=0;r<REPEATS;r++) { double d = (double)times[r] - mean; var += d*d; }
        var /= (double)REPEATS;
        double std = sqrt(var);

        uint64_t nz = expected_nonzero_macs(M,K,N,sparsity,sparsity);

        fprintf(f, "%d,%d,%d,%.2f,%.2f,%" PRIu64 "\n",
                (int)round(100.0*sparsity), TILE_ROWS, TILE_COLS, mean, std, nz);
        fflush(f);
        fprintf(stderr, "sparsity=%d%% mean=%.2f cycles\n", (int)round(100.0*sparsity), mean);
    }

    fclose(f);
    free(A); free(B); free(C);
    printf("Done. Results in %s\n", CSV_FILE);
    return 0;
}
