#ifndef PCI_H
#define PCI_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t class_code;
    uint8_t subclass;
    uint32_t bar[6];
} pci_device_t;

extern pci_device_t* pci_devices;
extern size_t pci_device_count;

void pci_init();
uint32_t pci_config_read32(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset);
uint16_t pci_config_read16(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset);

#endif