#include "include/string.h"

void* memset(void* dest, int c, size_t n) {
    unsigned char* p = (unsigned char*)dest;
    unsigned char value = (unsigned char)c;

    for (size_t i = 0; i < n; i++) {
        p[i] = value;
    }

    return dest;
}

void* memcpy(void* dest, const void* src, size_t n) {
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;

    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }

    return dest;
}

char* strncpy(char* dest, const char* src, size_t n) {
    size_t i = 0;

    while (i < n && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    while (i < n) {
        dest[i] = '\0';
        i++;
    }

    return dest;
}

__attribute__((target("sse2")))
void _sse2_memcpy(void* dest, const void* src, size_t n) {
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
void _sse2_memset(void* dest, uint32_t color, size_t n) {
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

