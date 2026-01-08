#ifndef _IO_H
#define _IO_H

#include <stdint.h>

#define PS2_STATUS_PORT 0x64
#define PS2_DATA_PORT   0x60
#define PS2_BUF_FULL    0x01
#define PS2_IN_EMPTY    0x02

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void kb_wait_write() {
    while (inb(PS2_STATUS_PORT) & PS2_IN_EMPTY);
}

static inline void kb_wait_read() {
    while (!(inb(PS2_STATUS_PORT) & PS2_BUF_FULL));
}

#endif /* _IO_H */