#include "rsdp.h"
#include "xsdt.h"
#include "madt.h"

#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <mm/mem.h>
#include <limine.h>

struct {
    uint8_t  id;
    uint64_t phys;
    uint32_t gsi_base;
} acpi_ioapics[8];

static struct madt *madt_table = NULL;
int acpi_ioapic_count = 0;
uint64_t acpi_lapic_phys = 0;

static bool acpi_checksum(void *table, size_t len) {
    uint8_t sum = 0;
    uint8_t *p = table;

    for (size_t i = 0; i < len; i++)
        sum += p[i];

    return sum == 0;
}

static void parse_madt(struct madt *m) {
    uint8_t *ptr = (uint8_t *)(m + 1);
    uint8_t *end = (uint8_t *)m + m->header.length;

    acpi_lapic_phys = m->lapic_addr;

    while (ptr < end) {
        struct madt_entry *e = (struct madt_entry *)ptr;

        switch (e->type) {
            case MADT_IOAPIC: {
                struct madt_ioapic *io = (void *)e;

                if (acpi_ioapic_count < 8) {
                    acpi_ioapics[acpi_ioapic_count].id = io->ioapic_id;
                    acpi_ioapics[acpi_ioapic_count].phys = io->ioapic_addr;
                    acpi_ioapics[acpi_ioapic_count].gsi_base = io->gsi_base;
                    acpi_ioapic_count++;
                }
                break;
            }

            case MADT_LAPIC_ADDR_OVERRIDE: {
                struct madt_lapic_addr_override *o = (void *)e;
                acpi_lapic_phys = o->lapic_addr;
                break;
            }

            default:
                break;
        }

        ptr += e->length;
    }
}

void acpi_init(const volatile struct limine_rsdp_request *rsdp_req,
               const volatile struct limine_hhdm_request *hhdm_req)
{
    if (!rsdp_req || !rsdp_req->response) {
        printf("ACPI: RSDP not provided\n");
        return;
    }

    if (!hhdm_req || !hhdm_req->response) {
        printf("ACPI: HHDM not provided\n");
        return;
    }

    uint64_t hhdm_offset = hhdm_req->response->offset;
    #define PHYS_TO_VIRT(p) ((void *)((uintptr_t)(p) + hhdm_offset))
    struct acpi_rsdp *rsdp =
        (struct acpi_rsdp *)rsdp_req->response->address;

    if (memcmp(rsdp->signature, "RSD PTR ", 8) != 0) {
        printf("ACPI: Invalid RSDP signature\n");
        return;
    }

    if (!acpi_checksum(rsdp, rsdp->revision >= 2 ? rsdp->length : 20)) {
        printf("ACPI: Bad RSDP checksum\n");
        return;
    }

    printf("ACPI: RSDP revision %d\n", rsdp->revision);

    if (rsdp->revision < 2 || rsdp->xsdt_address == 0) {
        printf("ACPI: No XSDT, RSDT not supported\n");
        return;
    }

    struct acpi_xsdt *xsdt =
        (struct acpi_xsdt *)PHYS_TO_VIRT(rsdp->xsdt_address);

    if (memcmp(xsdt->header.signature, "XSDT", 4) != 0) {
        printf("ACPI: Invalid XSDT signature\n");
        return;
    }

    if (!acpi_checksum(xsdt, xsdt->header.length)) {
        printf("ACPI: Bad XSDT checksum\n");
        return;
    }

    size_t entries =
        (xsdt->header.length - sizeof(struct acpi_sdt_header)) / 8;

    printf("ACPI: XSDT entries: %zu\n", entries);

    /* --- Parse tables --- */
    for (size_t i = 0; i < entries; i++) {
        uintptr_t entry_phys = xsdt->entries[i];
        struct acpi_sdt_header *hdr =
            (struct acpi_sdt_header *)PHYS_TO_VIRT(entry_phys);

        if (!acpi_checksum(hdr, hdr->length)) {
            printf("ACPI: Bad checksum for %.4s\n", hdr->signature);
            continue;
        }

        if (memcmp(hdr->signature, "APIC", 4) == 0) {
            printf("ACPI: Found MADT\n");
            madt_table = (struct madt *)hdr;
            parse_madt(madt_table);
        }
    }

    printf("RSDP @ %p\n", rsdp);
    printf("XSDT phys = %lx\n", rsdp->xsdt_address);
    printf("ACPI: Initialized successfully\n");
}
