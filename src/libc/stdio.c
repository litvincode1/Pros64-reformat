#include "include/stdio.h"
#include "../drivers/gop/gop.h"
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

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

    swap_buffers();
}

#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>

// Вспомогательные функции
static void print_unsigned(uint64_t val, int base, int width, char pad, int uppercase, int precision) {
    static const char digits_lower[] = "0123456789abcdef";
    static const char digits_upper[] = "0123456789ABCDEF";
    const char* digits = uppercase ? digits_upper : digits_lower;
    
    char buffer[64];
    int i = 0;
    
    // Обработка нуля с учетом точности
    if (val == 0) {
        if (precision == 0) {
            // Не выводим цифры, только заполнение ширины
            for (int j = 0; j < width; j++) {
                console_putchar(pad);
            }
            return;
        } else {
            buffer[i++] = '0';
        }
    } else {
        while (val > 0) {
            buffer[i++] = digits[val % base];
            val /= base;
        }
    }
    
    // Дополнение нулями для точности
    int num_digits = i;
    while (i < precision) {
        buffer[i++] = '0';
    }
    
    // Вычисляем фактическое количество цифр для вывода
    int actual_digits = (precision > num_digits) ? precision : num_digits;
    
    // Для pad == '0' и precision < 0 (точность не задана) заполняем нулями слева
    if (pad == '0' && precision < 0) {
        if (width > actual_digits) {
            for (int j = 0; j < width - actual_digits; j++) {
                console_putchar('0');
            }
        }
        // Выводим цифры
        for (int j = num_digits - 1; j >= 0; j--) {
            console_putchar(buffer[j]);
        }
    } 
    // Для pad == ' ' или заданной точности
    else {
        // Заполнение пробелами слева
        if (width > actual_digits) {
            for (int j = 0; j < width - actual_digits; j++) {
                console_putchar(' ');
            }
        }
        // Дополнение нулями для точности (если precision > num_digits)
        for (int j = i - 1; j >= num_digits; j--) {
            console_putchar(buffer[j]);
        }
        // Выводим цифры
        for (int j = num_digits - 1; j >= 0; j--) {
            console_putchar(buffer[j]);
        }
    }
}

static void print_signed(int64_t val, int base, int width, char pad, int uppercase, int precision, 
                        int sign_always, int space_sign, int left_align) {
    int is_negative = 0;
    uint64_t uval;
    
    // Обработка INT64_MIN
    if (val == INT64_MIN) {
        is_negative = 1;
        uval = (uint64_t)INT64_MAX + 1;
    } else if (val < 0) {
        is_negative = 1;
        uval = -val;
    } else {
        uval = val;
    }
    
    // Определяем знак
    char sign_char = 0;
    if (is_negative) {
        sign_char = '-';
    } else if (sign_always) {
        sign_char = '+';
    } else if (space_sign) {
        sign_char = ' ';
    }
    
    // Подсчет количества цифр
    int num_digits = 0;
    uint64_t temp = uval;
    do {
        num_digits++;
        temp /= base;
    } while (temp > 0);
    
    if (precision == 0 && uval == 0) {
        num_digits = 0;
    }
    
    int actual_precision = (precision > num_digits) ? precision : num_digits;
    int total_len = actual_precision + (sign_char ? 1 : 0);
    
    if (left_align) {
        // Вывод знака
        if (sign_char) {
            console_putchar(sign_char);
        }
        
        // Вывод числа с учетом точности
        if (uval == 0 && precision == 0) {
            // Ничего не выводим
        } else {
            print_unsigned(uval, base, 0, ' ', uppercase, precision);
        }
        
        // Заполнение пробелами справа
        if (width > total_len) {
            for (int i = 0; i < width - total_len; i++) {
                console_putchar(' ');
            }
        }
    } else {
        // Для pad == '0' и precision < 0 - особый случай
        if (pad == '0' && precision < 0) {
            // Вывод знака
            if (sign_char) {
                console_putchar(sign_char);
            }
            // Заполнение нулями
            if (width > total_len) {
                for (int i = 0; i < width - total_len; i++) {
                    console_putchar('0');
                }
            }
            // Вывод числа
            if (uval == 0 && precision == 0) {
                // Ничего не выводим
            } else {
                print_unsigned(uval, base, 0, ' ', uppercase, -1);
            }
        } else {
            // Заполнение пробелами слева
            if (width > total_len) {
                for (int i = 0; i < width - total_len; i++) {
                    console_putchar(' ');
                }
            }
            // Вывод знака
            if (sign_char) {
                console_putchar(sign_char);
            }
            // Вывод числа с учетом точности
            if (uval == 0 && precision == 0) {
                // Ничего не выводим
            } else {
                print_unsigned(uval, base, 0, ' ', uppercase, precision);
            }
        }
    }
}

static int count_digits(uint64_t val, int base) {
    if (val == 0) return 1;
    int count = 0;
    while (val > 0) {
        count++;
        val /= base;
    }
    return count;
}

static int format_string_length(const char* str, int precision) {
    if (!str) return 0;
    int len = 0;
    while (str[len] && (precision < 0 || len < precision)) {
        len++;
    }
    return len;
}

void printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            
            if (*fmt == '%') {
                console_putchar('%');
                fmt++;
                continue;
            }
            
            int left_align = 0;
            int sign_always = 0;
            int space_sign = 0;
            int alternate_form = 0;
            char pad_char = ' ';
            int width = 0;
            int precision = -1;
            
            // Парсинг флагов
            while (1) {
                if (*fmt == '-') left_align = 1;
                else if (*fmt == '+') sign_always = 1;
                else if (*fmt == ' ') space_sign = 1;
                else if (*fmt == '#') alternate_form = 1;
                else if (*fmt == '0' && !left_align) pad_char = '0';
                else break;
                fmt++;
            }
            
            // Парсинг ширины
            if (*fmt >= '0' && *fmt <= '9') {
                width = 0;
                while (*fmt >= '0' && *fmt <= '9') {
                    width = width * 10 + (*fmt - '0');
                    fmt++;
                }
            } else if (*fmt == '*') {
                width = va_arg(args, int);
                fmt++;
                if (width < 0) {
                    width = -width;
                    left_align = 1;
                }
            }
            
            // Парсинг точности
            if (*fmt == '.') {
                fmt++;
                precision = 0;
                if (*fmt >= '0' && *fmt <= '9') {
                    while (*fmt >= '0' && *fmt <= '9') {
                        precision = precision * 10 + (*fmt - '0');
                        fmt++;
                    }
                } else if (*fmt == '*') {
                    precision = va_arg(args, int);
                    fmt++;
                    if (precision < 0) precision = -1;
                }
            }
            
            // Парсинг модификаторов размера
            int is_long = 0;
            int is_long_long = 0;
            int is_short = 0;
            int is_char = 0;
            
            if (*fmt == 'h') {
                fmt++;
                if (*fmt == 'h') {
                    is_char = 1;
                    fmt++;
                } else {
                    is_short = 1;
                }
            } else if (*fmt == 'l') {
                fmt++;
                if (*fmt == 'l') {
                    is_long_long = 1;
                    fmt++;
                } else {
                    is_long = 1;
                }
            } else if (*fmt == 'j') {
                is_long_long = 1;
                fmt++;
            } else if (*fmt == 'z') {
                #ifdef __x86_64__
                is_long_long = 1;
                #else
                is_long = 1;
                #endif
                fmt++;
            } else if (*fmt == 't') {
                #ifdef __x86_64__
                is_long_long = 1;
                #else
                is_long = 1;
                #endif
                fmt++;
            }
            
            switch (*fmt) {
                case 's': {
                    char* s = va_arg(args, char*);
                    if (!s) s = "(null)";
                    
                    int len = format_string_length(s, precision);
                    
                    if (!left_align && width > len) {
                        for (int i = len; i < width; i++) {
                            console_putchar(' ');
                        }
                    }
                    
                    const char* p = s;
                    for (int i = 0; i < len && *p; i++) {
                        console_putchar(*p++);
                    }
                    
                    if (left_align && width > len) {
                        for (int i = len; i < width; i++) {
                            console_putchar(' ');
                        }
                    }
                    break;
                }
                
                case 'c': {
                    char c = (char)va_arg(args, int);
                    
                    if (!left_align && width > 1) {
                        for (int i = 1; i < width; i++) {
                            console_putchar(' ');
                        }
                    }
                    
                    console_putchar(c);
                    
                    if (left_align && width > 1) {
                        for (int i = 1; i < width; i++) {
                            console_putchar(' ');
                        }
                    }
                    break;
                }
                
                case 'd':
                case 'i': {
                    int64_t val;
                    if (is_long_long) {
                        val = va_arg(args, int64_t);
                    } else if (is_long) {
                        val = va_arg(args, long);
                    } else if (is_short) {
                        val = (int16_t)va_arg(args, int);
                    } else if (is_char) {
                        val = (int8_t)va_arg(args, int);
                    } else {
                        val = va_arg(args, int);
                    }
                    
                    print_signed(val, 10, width, pad_char, 0, precision, 
                                sign_always, space_sign, left_align);
                    break;
                }
                
                case 'u': {
                    uint64_t val;
                    if (is_long_long) {
                        val = va_arg(args, uint64_t);
                    } else if (is_long) {
                        val = va_arg(args, unsigned long);
                    } else if (is_short) {
                        val = (uint16_t)va_arg(args, unsigned int);
                    } else if (is_char) {
                        val = (uint8_t)va_arg(args, unsigned int);
                    } else {
                        val = va_arg(args, unsigned int);
                    }
                    
                    if (left_align) {
                        print_unsigned(val, 10, 0, ' ', 0, precision);
                        int num_digits = count_digits(val, 10);
                        if (val == 0 && precision <= 0) num_digits = 1;
                        if (precision > num_digits) num_digits = precision;
                        for (int i = num_digits; i < width; i++) {
                            console_putchar(' ');
                        }
                    } else {
                        print_unsigned(val, 10, width, pad_char, 0, precision);
                    }
                    break;
                }
                
                case 'x':
                case 'X': {
                    uint64_t val;
                    if (is_long_long) {
                        val = va_arg(args, uint64_t);
                    } else if (is_long) {
                        val = va_arg(args, unsigned long);
                    } else if (is_short) {
                        val = (uint16_t)va_arg(args, unsigned int);
                    } else if (is_char) {
                        val = (uint8_t)va_arg(args, unsigned int);
                    } else {
                        val = va_arg(args, unsigned int);
                    }
                    
                    if (left_align) {
                        if (alternate_form && val != 0) {
                            console_putchar('0');
                            console_putchar(*fmt == 'X' ? 'X' : 'x');
                        }
                        print_unsigned(val, 16, 0, ' ', (*fmt == 'X'), precision);
                        int num_digits = count_digits(val, 16);
                        if (val == 0 && precision <= 0) num_digits = 1;
                        if (precision > num_digits) num_digits = precision;
                        if (alternate_form && val != 0) num_digits += 2;
                        for (int i = num_digits; i < width; i++) {
                            console_putchar(' ');
                        }
                    } else {
                        if (alternate_form && val != 0 && pad_char == '0' && precision < 0) {
                            // Для %#0x выводим префикс перед нулями
                            console_putchar('0');
                            console_putchar(*fmt == 'X' ? 'X' : 'x');
                            if (width > 2) {
                                print_unsigned(val, 16, width - 2, '0', (*fmt == 'X'), -1);
                            } else {
                                print_unsigned(val, 16, 0, ' ', (*fmt == 'X'), -1);
                            }
                        } else if (alternate_form && val != 0) {
                            // Обычный случай с префиксом
                            int num_digits = count_digits(val, 16);
                            if (val == 0 && precision <= 0) num_digits = 1;
                            if (precision > num_digits) num_digits = precision;
                            int total_len = num_digits + 2;
                            if (width > total_len && pad_char == ' ') {
                                for (int i = 0; i < width - total_len; i++) {
                                    console_putchar(' ');
                                }
                            }
                            console_putchar('0');
                            console_putchar(*fmt == 'X' ? 'X' : 'x');
                            print_unsigned(val, 16, 0, ' ', (*fmt == 'X'), precision);
                            if (width > total_len && pad_char != ' ') {
                                for (int i = 0; i < width - total_len; i++) {
                                    console_putchar(' ');
                                }
                            }
                        } else {
                            // Без префикса
                            print_unsigned(val, 16, width, pad_char, (*fmt == 'X'), precision);
                        }
                    }
                    break;
                }
                
                case 'o': {
                    uint64_t val;
                    if (is_long_long) {
                        val = va_arg(args, uint64_t);
                    } else if (is_long) {
                        val = (uint64_t)va_arg(args, unsigned long);
                    } else if (is_short) {
                        val = (uint16_t)va_arg(args, unsigned int);
                    } else if (is_char) {
                        val = (uint8_t)va_arg(args, unsigned int);
                    } else {
                        val = va_arg(args, unsigned int);
                    }
                    
                    if (left_align) {
                        if (alternate_form && val != 0) {
                            console_putchar('0');
                        }
                        print_unsigned(val, 8, 0, ' ', 0, precision);
                        int num_digits = count_digits(val, 8);
                        if (val == 0 && precision <= 0) num_digits = 1;
                        if (precision > num_digits) num_digits = precision;
                        if (alternate_form && val != 0) num_digits += 1;
                        for (int i = num_digits; i < width; i++) {
                            console_putchar(' ');
                        }
                    } else {
                        if (alternate_form && val != 0) {
                            int num_digits = count_digits(val, 8);
                            if (val == 0 && precision <= 0) num_digits = 1;
                            if (precision > num_digits) num_digits = precision;
                            int total_len = num_digits + 1;
                            if (width > total_len) {
                                for (int i = 0; i < width - total_len; i++) {
                                    console_putchar(pad_char);
                                }
                            }
                            console_putchar('0');
                            print_unsigned(val, 8, 0, ' ', 0, precision);
                        } else {
                            print_unsigned(val, 8, width, pad_char, 0, precision);
                        }
                    }
                    break;
                }
                
                case 'p': {
                    void* ptr = va_arg(args, void*);
                    console_putchar('0');
                    console_putchar('x');
                    
                    #ifdef __x86_64__
                    uint64_t addr = (uint64_t)ptr;
                    int digits = count_digits(addr, 16);
                    if (digits < 16) {
                        for (int i = 0; i < 16 - digits; i++) {
                            console_putchar('0');
                        }
                    }
                    print_unsigned(addr, 16, 0, ' ', 0, -1);
                    #else
                    uint32_t addr = (uint32_t)ptr;
                    int digits = count_digits(addr, 16);
                    if (digits < 8) {
                        for (int i = 0; i < 8 - digits; i++) {
                            console_putchar('0');
                        }
                    }
                    print_unsigned(addr, 16, 0, ' ', 0, -1);
                    #endif
                    break;
                }
                
                case 'b': {
                    uint64_t val;
                    if (is_long_long) {
                        val = va_arg(args, uint64_t);
                    } else if (is_long) {
                        val = (uint64_t)va_arg(args, unsigned long);
                    } else if (is_short) {
                        val = (uint16_t)va_arg(args, unsigned int);
                    } else if (is_char) {
                        val = (uint8_t)va_arg(args, unsigned int);
                    } else {
                        val = va_arg(args, unsigned int);
                    }
                    
                    if (left_align) {
                        if (alternate_form && val != 0) {
                            console_putchar('0');
                            console_putchar('b');
                        }
                        print_unsigned(val, 2, 0, ' ', 0, precision);
                        int num_digits = count_digits(val, 2);
                        if (val == 0 && precision <= 0) num_digits = 1;
                        if (precision > num_digits) num_digits = precision;
                        if (alternate_form && val != 0) num_digits += 2;
                        for (int i = num_digits; i < width; i++) {
                            console_putchar(' ');
                        }
                    } else {
                        if (alternate_form && val != 0) {
                            int num_digits = count_digits(val, 2);
                            if (val == 0 && precision <= 0) num_digits = 1;
                            if (precision > num_digits) num_digits = precision;
                            int total_len = num_digits + 2;
                            if (width > total_len) {
                                for (int i = 0; i < width - total_len; i++) {
                                    console_putchar(pad_char);
                                }
                            }
                            console_putchar('0');
                            console_putchar('b');
                            print_unsigned(val, 2, 0, ' ', 0, precision);
                        } else {
                            print_unsigned(val, 2, width, pad_char, 0, precision);
                        }
                    }
                    break;
                }
                
                default:
                    console_putchar('%');
                    console_putchar(*fmt);
                    break;
            }
            
            if (*fmt != '\0') {
                fmt++;
            }
        } else {
            console_putchar(*fmt);
            fmt++;
        }
    }
    
    va_end(args);
}

static int vsnprintf_internal(char* buffer, size_t size, const char* fmt, va_list args) {
    size_t pos = 0;
    
    while (*fmt && pos < size - 1) {
        if (*fmt == '%') {
            fmt++;
            
            if (*fmt == '%') {
                if (buffer) buffer[pos] = '%';
                pos++;
                fmt++;
                continue;
            }
            
            // Упрощенная обработка для буфера
            switch (*fmt) {
                case 's': {
                    char* s = va_arg(args, char*);
                    if (!s) s = "(null)";
                    
                    while (*s && pos < size - 1) {
                        if (buffer) buffer[pos] = *s;
                        pos++;
                        s++;
                    }
                    break;
                }
                case 'c': {
                    char c = (char)va_arg(args, int);
                    if (buffer) buffer[pos] = c;
                    pos++;
                    break;
                }
                case 'd':
                case 'i': {
                    int val = va_arg(args, int);
                    char num_buf[32];
                    
                    if (val < 0) {
                        if (buffer && pos < size - 1) buffer[pos] = '-';
                        pos++;
                        val = -val;
                    }
                    
                    int i = 0;
                    do {
                        num_buf[i++] = '0' + (val % 10);
                        val /= 10;
                    } while (val > 0);
                    
                    while (i > 0 && pos < size - 1) {
                        if (buffer) buffer[pos] = num_buf[--i];
                        pos++;
                    }
                    break;
                }
                case 'x':
                case 'X': {
                    unsigned int val = va_arg(args, unsigned int);
                    const char* hex_digits = (*fmt == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";
                    char num_buf[32];
                    int i = 0;
                    
                    do {
                        num_buf[i++] = hex_digits[val % 16];
                        val /= 16;
                    } while (val > 0);
                    
                    while (i > 0 && pos < size - 1) {
                        if (buffer) buffer[pos] = num_buf[--i];
                        pos++;
                    }
                    break;
                }
                default:
                    // Просто копируем символы
                    if (buffer && pos < size - 1) buffer[pos] = '%';
                    pos++;
                    if (buffer && pos < size - 1) buffer[pos] = *fmt;
                    pos++;
                    break;
            }
            fmt++;
        } else {
            if (buffer) buffer[pos] = *fmt;
            pos++;
            fmt++;
        }
    }
    
    if (buffer && size > 0) {
        buffer[(pos < size) ? pos : size - 1] = '\0';
    }
    
    swap_buffers();
    return (int)pos;
}

int vsnprintf(char* buffer, size_t size, const char* fmt, va_list args) {
    return vsnprintf_internal(buffer, size, fmt, args);
    swap_buffers();
}

int snprintf(char* buffer, size_t size, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsnprintf(buffer, size, fmt, args);
    va_end(args);
    return result;
}

int sprintf(char* buffer, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int result = vsnprintf(buffer, SIZE_MAX, fmt, args);
    va_end(args);
    return result;
}
