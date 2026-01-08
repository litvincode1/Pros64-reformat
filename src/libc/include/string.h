#ifndef _STRING_H
#define _STRING_H

#include <stdint.h>
#include <stddef.h>

void* memset(void* dest, int c, size_t n);
void* memcpy(void* dest, const void* src, size_t n);

char* strncpy(char* dest, const char* src, size_t n);

void _sse2_memcpy(void* dest, const void* src, size_t n);
void _sse2_memset(void* dest, uint32_t color, size_t n);

#endif /* _STRING_H */