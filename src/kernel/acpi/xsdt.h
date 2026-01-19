#pragma once
#include <stdint.h>
#include "sdt.h"

struct acpi_xsdt {
    struct acpi_sdt_header header;
    uint64_t entries[];
} __attribute__((packed));
