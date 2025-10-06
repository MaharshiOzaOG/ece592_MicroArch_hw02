#include <stdio.h>
#include <stdint.h>
#include <cpuid.h>
#include <x86intrin.h>

int main() {
    unsigned int eax, ebx, ecx, edx;

    // CPUID leaf 0x1D, subleaf 0: AMX-TILE
    if (__get_cpuid_count(0x1D, 0, &eax, &ebx, &ecx, &edx)) {
        if (eax & (1 << 24)) {
            printf("✅ AMX-TILE is supported by CPU.\n");
        } else {
            printf("❌ AMX-TILE NOT supported by CPU.\n");
        }
    } else {
        printf("CPUID leaf 0x1D not available.\n");
    }

    // CPUID leaf 0x1D, subleaf 1: AMX-INT8
    if (__get_cpuid_count(0x1D, 1, &eax, &ebx, &ecx, &edx)) {
        if (eax & (1 << 25)) {
            printf("✅ AMX-INT8 is supported.\n");
        } else {
            printf("❌ AMX-INT8 NOT supported.\n");
        }
    }

    // CPUID leaf 0x1D, subleaf 2: AMX-BF16
    if (__get_cpuid_count(0x1D, 2, &eax, &ebx, &ecx, &edx)) {
        if (eax & (1 << 22)) {
            printf("✅ AMX-BF16 is supported.\n");
        } else {
            printf("❌ AMX-BF16 NOT supported.\n");
        }
    }

    return 0;
}
