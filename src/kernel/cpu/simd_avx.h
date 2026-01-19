#ifndef _SIMD_AVX_H
#define _SIMD_AVX_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

__attribute__((target("avx2")))
static inline void _avx2_memcpy(void* dest, const void* src, size_t n) {
    size_t blocks = n / 128;
    size_t remainder = n % 128;

    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    if (blocks > 0) {
        asm volatile (
            "1: \n\t"
            "vmovdqu (%1), %%ymm0 \n\t"
            "vmovdqu 32(%1), %%ymm1 \n\t"
            "vmovdqu 64(%1), %%ymm2 \n\t"
            "vmovdqu 96(%1), %%ymm3 \n\t"
            
            "vmovntdq %%ymm0, (%0) \n\t"
            "vmovntdq %%ymm1, 32(%0) \n\t"
            "vmovntdq %%ymm2, 64(%0) \n\t"
            "vmovntdq %%ymm3, 96(%0) \n\t"
            
            "add $128, %1 \n\t"
            "add $128, %0 \n\t"
            "dec %2 \n\t"
            "jnz 1b \n\t"
            "vzeroupper \n\t"
            "sfence \n\t"
            : "+r"(d), "+r"(s), "+r"(blocks)
            :
            : "ymm0", "ymm1", "ymm2", "ymm3", "memory"
        );
    }

    while (remainder--) {
        *d++ = *s++;
    }
}

__attribute__((target("avx2")))
static inline void _avx2_memset(void* dest, uint32_t color, size_t n) {
    size_t blocks = n / 128;
    size_t remainder = n % 128;

    uint8_t* d = (uint8_t*)dest;

    asm volatile (
        "vmovd %0, %%xmm0 \n\t"
        "vpbroadcastd %%xmm0, %%ymm0 \n\t"
        : : "r"(color) : "ymm0"
    );

    if (blocks > 0) {
        asm volatile (
            "1: \n\t"
            "vmovntdq %%ymm0, (%0) \n\t"
            "vmovntdq %%ymm0, 32(%0) \n\t"
            "vmovntdq %%ymm0, 64(%0) \n\t"
            "vmovntdq %%ymm0, 96(%0) \n\t"
            
            "add $128, %0 \n\t"
            "dec %1 \n\t"
            "jnz 1b \n\t"
            "vzeroupper \n\t"
            "sfence \n\t"
            : "+r"(d), "+r"(blocks)
            : 
            : "memory"
        );
    }

    uint32_t* d32 = (uint32_t*)d;
    for (size_t i = 0; i < remainder / 4; i++) {
        d32[i] = color;
    }
}

typedef struct {
    bool has_avx;
    bool has_avx2;
    bool has_avx512f;
} avx_support_t;

static inline void check_avx_support(avx_support_t* cfg) {
    uint32_t eax, ebx, ecx, edx;

    asm volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1));
    cfg->has_avx = (ecx & (1 << 28));
    bool has_xsave = (ecx & (1 << 26));

    if (has_xsave) {
        asm volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(7), "c"(0));
        cfg->has_avx2 = (ebx & (1 << 5));
        cfg->has_avx512f = (ebx & (1 << 16));
    } else {
        cfg->has_avx2 = false;
        cfg->has_avx512f = false;
    }
}

static inline void enable_avx_hardware() {
    uint64_t cr4;
    asm volatile ("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= (1 << 18); 
    asm volatile ("mov %0, %%cr4" : : "r"(cr4));

    uint32_t low, high;
    uint32_t xcr0_index = 0;
    
    asm volatile ("xgetbv" : "=a"(low), "=d"(high) : "c"(xcr0_index));

    low |= (1 << 1);
    low |= (1 << 2);

    asm volatile ("xsetbv" : : "a"(low), "d"(high), "c"(xcr0_index));
}

static inline void enable_avx512_hardware() {
    uint32_t low, high;
    asm volatile ("xgetbv" : "=a"(low), "=d"(high) : "c"(0));

    low |= (1 << 5);
    low |= (1 << 6);
    low |= (1 << 7);

    asm volatile ("xsetbv" : : "a"(low), "d"(high), "c"(0));
}

#endif