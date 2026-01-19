#ifndef _SIMD_H
#define _SIMD_H

#include <stddef.h>
#include <stdint.h>
#include "simd_sse.h"
#include "simd_avx.h"

// Используем uint32_t для цвета (ARGB), а не int
typedef void (*_memcpy_ptr)(void* dest, const void* src, size_t n);
typedef void (*_memset_ptr)(void* dest, uint32_t c, size_t n);

// Только объявление
extern _memcpy_ptr _memcpy;
extern _memset_ptr _memset;

void simd_init();

#endif