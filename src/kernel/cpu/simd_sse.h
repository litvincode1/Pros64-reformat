#ifndef _SIMD_SSE_H
#define _SIMD_SSE_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

__attribute__((target("sse2")))
static inline void _sse2_memcpy(void* dest, const void* src, size_t n) {
    size_t blocks = n / 64;
    size_t remainder = n % 64;

    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    if (blocks > 0) {
        __asm__ __volatile__ (
            "1: \n\t"
            "movdqu (%1), %%xmm0 \n\t"
            "movdqu 16(%1), %%xmm1 \n\t"
            "movdqu 32(%1), %%xmm2 \n\t"
            "movdqu 48(%1), %%xmm3 \n\t"
            
            "movntdq %%xmm0, (%0) \n\t"
            "movntdq %%xmm1, 16(%0) \n\t"
            "movntdq %%xmm2, 32(%0) \n\t"
            "movntdq %%xmm3, 48(%0) \n\t"
            
            "add $64, %1 \n\t"
            "add $64, %0 \n\t"
            "dec %2 \n\t"
            "jnz 1b \n\t"
            "sfence \n\t"
            : "+r"(d), "+r"(s), "+r"(blocks)
            :
            : "xmm0", "xmm1", "xmm2", "xmm3", "memory"
        );
    }

    while (remainder--) {
        *d++ = *s++;
    }
}

__attribute__((target("sse2")))
static inline void _sse2_memset(void* dest, uint32_t color, size_t n) {
    size_t blocks = n / 64;
    size_t remainder = n % 64;

    uint8_t* d = (uint8_t*)dest;

    __asm__ __volatile__ (
        "movd %0, %%xmm0 \n\t"
        "pshufd $0, %%xmm0, %%xmm0 \n\t"
        : : "r"(color) : "xmm0"
    );

    if (blocks > 0) {
        __asm__ __volatile__ (
            "1: \n\t"
            "movntdq %%xmm0, (%0) \n\t"
            "movntdq %%xmm0, 16(%0) \n\t"
            "movntdq %%xmm0, 32(%0) \n\t"
            "movntdq %%xmm0, 48(%0) \n\t"
            
            "add $64, %0 \n\t"
            "dec %1 \n\t"
            "jnz 1b \n\t"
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
    bool has_sse2;
    bool has_sse3;
    bool has_ssse3;
    bool has_sse41;
    bool has_sse42;
} sse_support_t;

static inline void check_sse_support(sse_support_t* cfg) {
    uint32_t eax, ebx, ecx, edx;
    asm volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1));

    cfg->has_sse3  = (ecx & (1 << 0));
    cfg->has_ssse3 = (ecx & (1 << 9));
    cfg->has_sse41 = (ecx & (1 << 19));
    cfg->has_sse42 = (ecx & (1 << 20));
}

static inline void enable_sse_hardware() {
    uint64_t cr0;
    asm volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 &= ~(1 << 2);
    cr0 |= (1 << 1);
    asm volatile ("mov %0, %%cr0" : : "r"(cr0));

    uint64_t cr4;
    asm volatile ("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= (3 << 9);
    asm volatile ("mov %0, %%cr4" : : "r"(cr4));
}

#endif