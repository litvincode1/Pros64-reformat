#include "simd.h"
#include <stdio.h>

void _generic_memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    while(n--) *d++ = *s++;
}

void _generic_memset(void* dest, uint32_t c, size_t n) {
    uint32_t* d = (uint32_t*)dest;
    size_t count = n / 4;
    while(count--) {
        *d++ = c;
    }
}

void (*_memcpy)(void* dest, const void* src, size_t n) = _generic_memcpy;
void (*_memset)(void* dest, uint32_t c, size_t n) = _generic_memset;

void simd_init() {
    avx_support_t avx;
    sse_support_t sse;

    check_sse_support(&sse);
    check_avx_support(&avx);

    if (avx.has_avx2) {
        enable_avx_hardware();

        _memcpy = _avx2_memcpy;
        _memset = _avx2_memset;
        console_puts("Avx used\n");
    } else {
        enable_sse_hardware();

        _memcpy = _sse2_memcpy;
        _memset = _sse2_memset;
        console_puts("Sse used\n");
    }
}
