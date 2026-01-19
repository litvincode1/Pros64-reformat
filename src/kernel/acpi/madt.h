#pragma once
#include <stdint.h>
#include "sdt.h"

#define MADT_IOAPIC                1
#define MADT_LAPIC_ADDR_OVERRIDE   5

struct madt {
    struct acpi_sdt_header header;
    uint32_t lapic_addr;
    uint32_t flags;
} __attribute__((packed));

struct madt_entry {
    uint8_t type;
    uint8_t length;
} __attribute__((packed));

struct madt_ioapic {
    uint8_t  type;
    uint8_t  length;
    uint8_t  ioapic_id;
    uint8_t  reserved;
    uint32_t ioapic_addr;
    uint32_t gsi_base;
} __attribute__((packed));

struct madt_lapic_addr_override {
    uint8_t  type;
    uint8_t  length;
    uint16_t reserved;
    uint64_t lapic_addr;
} __attribute__((packed));