#include "include/stdio.h"
#include "../drivers/gop/gop.h"
#include <stdarg.h>

static console_t g_console = {0, 0, 0xFFFFFF};

void console_putchar(char c) {
    if (c == '\n') {
        g_console.x = 0;
        g_console.y += 16;
    } 
    else if (c == '\r') {
        if (g_console.x >= 16) {
            g_console.x -= 16; 
        } else {
            g_console.x = 0;
        }
    }

    else {
        draw_char(g_console.x, g_console.y, c, g_console.color);
        g_console.x += 8;
    }

    if (g_console.x >= g_lfb.screen_width) {
        g_console.x = 0;
        g_console.y += 16;
    }

    if (g_console.y + 16 >= g_lfb.screen_height) {
        size_t line_bytes = g_lfb.screen_pitch * 16;
        size_t total_bytes = g_lfb.screen_pitch * g_lfb.screen_height;
        
        uint8_t *buffer = (uint8_t *)g_lfb.back_buffer;

        memcpy(buffer, buffer + line_bytes, total_bytes - line_bytes);
        memset(buffer + total_bytes - line_bytes, 0, line_bytes);

        g_console.y -= 16;
    }
}

void console_puts(const char* str) {
    while (*str) {
        console_putchar(*str++);
    }
}

static void print_int(long p_val, int p_base) {
    static char buffer[64];
    const char* digits = "0123456789ABCDEF";
    int i = 0;
    unsigned long val;

    if (p_base == 10 && p_val < 0) {
        console_putchar('-');
        val = -p_val;
    } else {
        val = (unsigned long)p_val;
    }

    if (val == 0) {
        console_putchar('0');
        return;
    }

    while (val > 0) {
        buffer[i++] = digits[val % p_base];
        val /= p_base;
    }

    while (i > 0) {
        console_putchar(buffer[--i]);
    }
}

void printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's': {
                    char* s = va_arg(args, char*);
                    if (!s) s = "(null)";
                    console_puts(s);
                    break;
                }
                case 'c': {
                    char c = (char)va_arg(args, int);
                    console_putchar(c);
                    break;
                }
                case 'd': {
                    print_int(va_arg(args, int), 10);
                    break;
                }
                case 'x': 
                case 'X':
                case 'p': {
                    if (*fmt == 'p') console_puts("0x");
                    print_int(va_arg(args, unsigned long), 16);
                    break;
                }
                case '%': {
                    console_putchar('%');
                    break;
                }
                default:
                    console_putchar(*fmt);
                    break;
            }
        } else {
            console_putchar(*fmt);
        }
        fmt++;
    }

    va_end(args);
}