#include "lapic.h"
#include <acpi/acpi.h>
#include <mm/mem.h>
#include <stdint.h>
#include <stdio.h>

#define IA32_APIC_BASE_MSR 0x1B
#define IA32_APIC_ENABLE  (1 << 11)

#define LAPIC_REG_ID        0x020
#define LAPIC_REG_EOI       0x0B0
#define LAPIC_REG_SVR       0x0F0

#define LAPIC_SVR_ENABLE    (1 << 8)
#define LAPIC_SPURIOUS_VEC  0xFF

static volatile uint32_t *lapic = NULL;

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

static inline void wrmsr(uint32_t msr, uint64_t val) {
    uint32_t lo = val & 0xFFFFFFFF;
    uint32_t hi = val >> 32;
    __asm__ volatile ("wrmsr" :: "c"(msr), "a"(lo), "d"(hi));
}

void lapic_write(uint32_t reg, uint32_t val) {
    lapic[reg / 4] = val;
}

uint32_t lapic_read(uint32_t reg) {
    return lapic[reg / 4];
}

void lapic_init(void) {
    uintptr_t lapic_phys = acpi_lapic_phys;
    lapic = (volatile uint32_t*)mmio_map_region(lapic_phys, 0x1000);

    if (!lapic) {
        printf("Error: dont mapping LAPIC!\n");
        return;
    }

    uint64_t apic_base = rdmsr(IA32_APIC_BASE_MSR);
    apic_base |= IA32_APIC_ENABLE;
    wrmsr(IA32_APIC_BASE_MSR, apic_base);

    lapic_write(LAPIC_REG_SVR, LAPIC_SVR_ENABLE | LAPIC_SPURIOUS_VEC);

    printf("LAPIC enabled (ID: %d)\n", lapic_id());
}

void lapic_timer_init(uint32_t frequency_hz) {
    lapic_write(0x3E0, 3);
    
    uint32_t lapic_freq = 200000000; // 200 MHz
    uint32_t initial_count = lapic_freq / (16 * frequency_hz);
    
    lapic_write(0x320, 0x20 | 0x20000);
    lapic_write(0x380, initial_count);
    
    printf("LAPIC timer: %u Hz (initial count: %u)\n", frequency_hz, initial_count);
}

void lapic_eoi(void) {
    lapic_write(LAPIC_REG_EOI, 0);
}

uint32_t lapic_id(void) {
    return lapic_read(LAPIC_REG_ID) >> 24;
}
