#ifndef ACPI_H
#define ACPI_H

#include <stdint.h>
#include <stdbool.h>
#include <limine.h>

extern uint64_t acpi_lapic_phys;

struct acpi_ioapic {
    uint8_t  id;
    uint64_t phys;
    uint32_t gsi_base;
};

extern struct acpi_ioapic acpi_ioapics[8];
extern int acpi_ioapic_count;

void acpi_init(const volatile struct limine_rsdp_request *rsdp, const volatile struct limine_hhdm_request *hhdm);

#endif /* ACPI_H */
