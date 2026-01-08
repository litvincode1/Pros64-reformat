#ifndef _STDIO_H
#define _STDIO_H

#include <stdint.h>
#include <string.h>

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t color;
} console_t;

void console_putchar(char c);
void console_puts(const char* str);

void printf(const char* fmt, ...);

#endif /* _STDIO_H */