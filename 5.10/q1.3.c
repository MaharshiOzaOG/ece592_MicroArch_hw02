// gcc -O0 -march=native -lpthread -o q1.3 q1.3.c
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>

#define VICTIM_CPU_ID 0
#define ATTACKER_CPU_ID 24
#define ARRAY_SIZE (256 * 1024)
#define ITERS 100

// ... (rdtsc, branch_workload, and thread functions are the same)
#pragma region Unchanged Functions
pthread_barrier_t barrier;
volatile int stop_attacker = 0;
volatile uint64_t victim_result_cycles = 0;

static inline uint64_t rdtsc() {
    uint32_t lo, hi;
    asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}
long branch_workload(char* data) {
    long sum = 0;
    for (int i = 0; i < ITERS; i++) {
        for (int j = 0; j < ARRAY_SIZE; j++) {
            if (data[j] == 0) {
                sum++;
            }
        }
    }
    return sum;
}
struct thread_args { char* data; };
void* victim_thread(void* args) {
    struct thread_args* t_args = (struct thread_args*)args;
    uint64_t start, end;
    pthread_barrier_wait(&barrier);
    start = rdtsc();
    long res = branch_workload(t_args->data);
    end = rdtsc();
    victim_result_cycles = end - start;
    (void)res;
    return NULL;
}
void* attacker_thread(void* args) {
    struct thread_args* t_args = (struct thread_args*)args;
    pthread_barrier_wait(&barrier);
    while (!stop_attacker) {
        branch_workload(t_args->data);
    }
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
    FILE *fp = fopen("btb_results.csv", "w");
    fprintf(fp, "Resource,Condition,Cycles\n");

    // Allocate and initialize data
    char* predictable_data = (char*)malloc(ARRAY_SIZE);
    char* unpredictable_data = (char*)malloc(ARRAY_SIZE);
    srand(time(NULL));
    for(int i = 0; i < ARRAY_SIZE; i++) {
        predictable_data[i] = 0;
        unpredictable_data[i] = rand() % 2;
    }

    pthread_t victim_tid, attacker_tid;
    struct thread_args victim_args = {.data = predictable_data};
    struct thread_args attacker_args = {.data = unpredictable_data};

    printf("--- Testing Branch Target Buffer (BTB) ---\n");
    pthread_barrier_init(&barrier, NULL, 2);

    // Alone Case
    stop_attacker = 1;
    pthread_create(&victim_tid, NULL, victim_thread, &victim_args);
    pthread_create(&attacker_tid, NULL, attacker_thread, &(struct thread_args){.data=NULL});
    pin_thread(victim_tid, VICTIM_CPU_ID);
    pin_thread(attacker_tid, ATTACKER_CPU_ID);
    pthread_join(victim_tid, NULL);
    pthread_join(attacker_tid, NULL);
    printf("BTB - Alone (Predictable): %lu cycles\n", victim_result_cycles);
    fprintf(fp, "BTB,Alone,%lu\n", victim_result_cycles);

    // Contention Case
    stop_attacker = 0;
    pthread_create(&victim_tid, NULL, victim_thread, &victim_args);
    pthread_create(&attacker_tid, NULL, attacker_thread, &attacker_args);
    pin_thread(victim_tid, VICTIM_CPU_ID);
    pin_thread(attacker_tid, ATTACKER_CPU_ID);
    pthread_join(victim_tid, NULL);
    stop_attacker = 1;
    pthread_join(attacker_tid, NULL);
    printf("BTB - Contention:          %lu cycles\n", victim_result_cycles);
    fprintf(fp, "BTB,Contention,%lu\n", victim_result_cycles);
    
    pthread_barrier_destroy(&barrier);
    free(predictable_data);
    free(unpredictable_data);
    fclose(fp);
    printf("BTB results saved to btb_results.csv\n");

    return 0;
}