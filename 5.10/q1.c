// gcc -O2 -march=native -lpthread -o q1 q1.c

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#define VICTIM_CPU_ID 0
#define ATTACKER_CPU_ID 24
#define ITERS 1000000

// ... (rdtsc, victim_rob_workload, attacker_rob_workload, and thread functions are the same)
#pragma region Unchanged Functions
pthread_barrier_t barrier;
volatile int stop_attacker = 0;
volatile uint64_t victim_result_cycles = 0;

static inline uint64_t rdtsc() {
    uint32_t lo, hi;
    asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}
void victim_rob_workload() {
    for (int i = 0; i < ITERS; ++i) {
        asm volatile("nop; nop; nop; nop;");
    }
}
void attacker_rob_workload() {
    while (!stop_attacker) {
        asm volatile(
            "imul %%rax, %%rax;" "imul %%rax, %%rax;" "imul %%rax, %%rax;"
            "imul %%rax, %%rax;" "imul %%rax, %%rax;" "imul %%rax, %%rax;"
            : : "a"(1));
    }
}
typedef void (*workload_func)();
struct thread_args { int cpu_id; workload_func func; };
void* victim_thread(void* args) {
    struct thread_args* t_args = (struct thread_args*)args;
    uint64_t start, end;
    pthread_barrier_wait(&barrier);
    for (volatile int i = 0; i < 10000000; ++i);
    start = rdtsc();
    t_args->func();
    end = rdtsc();
    victim_result_cycles = end - start;
    return NULL;
}
void* attacker_thread(void* args) {
    struct thread_args* t_args = (struct thread_args*)args;
    pthread_barrier_wait(&barrier);
    t_args->func();
    return NULL;
}
void pin_thread(pthread_t thread, int cpu_id) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu_id, &cpuset);
    pthread_setaffinity_np(thread, sizeof(cpu_set_t), &cpuset);
}
#pragma endregion

int main() {
    // Open CSV file
    FILE *fp = fopen("rob_results.csv", "w");
    fprintf(fp, "Resource,Condition,Cycles\n");

    pthread_t victim_tid, attacker_tid;
    struct thread_args victim_args = {.cpu_id = VICTIM_CPU_ID};
    struct thread_args attacker_args = {.cpu_id = ATTACKER_CPU_ID};

    printf("--- Testing Re-Order Buffer (ROB) ---\n");
    pthread_barrier_init(&barrier, NULL, 2);

    // Alone Case
    stop_attacker = 1;
    victim_args.func = victim_rob_workload;
    attacker_args.func = attacker_rob_workload;
    pthread_create(&victim_tid, NULL, victim_thread, &victim_args);
    pthread_create(&attacker_tid, NULL, attacker_thread, &attacker_args);
    pin_thread(victim_tid, victim_args.cpu_id);
    pin_thread(attacker_tid, attacker_args.cpu_id);
    pthread_join(victim_tid, NULL);
    pthread_join(attacker_tid, NULL);
    printf("ROB - Alone:      %lu cycles\n", victim_result_cycles);
    fprintf(fp, "ROB,Alone,%lu\n", victim_result_cycles);

    // Contention Case
    stop_attacker = 0;
    victim_args.func = victim_rob_workload;
    attacker_args.func = attacker_rob_workload;
    pthread_create(&victim_tid, NULL, victim_thread, &victim_args);
    pthread_create(&attacker_tid, NULL, attacker_thread, &attacker_args);
    pin_thread(victim_tid, victim_args.cpu_id);
    pin_thread(attacker_tid, attacker_args.cpu_id);
    pthread_join(victim_tid, NULL);
    stop_attacker = 1;
    pthread_join(attacker_tid, NULL);
    printf("ROB - Contention: %lu cycles\n", victim_result_cycles);
    fprintf(fp, "ROB,Contention,%lu\n", victim_result_cycles);
    
    pthread_barrier_destroy(&barrier);
    fclose(fp);
    printf("ROB results saved to rob_results.csv\n");

    return 0;
}