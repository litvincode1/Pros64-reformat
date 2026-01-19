#ifndef MSI_H
#define MSI_H

#include <stdint.h>
#include <stdbool.h>
#include <drivers/pci/pci.h>

extern volatile uint32_t msi_count;

bool pci_enable_msi(pci_device_t *dev, uint8_t vector);

#endif