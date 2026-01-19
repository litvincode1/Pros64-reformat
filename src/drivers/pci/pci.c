#include "pci.h"
#include <stdlib.h>
#include <stdio.h>
#include <io/io.h>

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

pci_device_t* pci_devices = NULL;
size_t pci_device_count = 0;

uint32_t pci_config_read32(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset) {
    uint32_t address = (uint32_t)((bus << 16) | (device << 11) |
                       (func << 8) | (offset & 0xFC) | ((uint32_t)0x80000000));
    outl(PCI_CONFIG_ADDRESS, address);
    return inl(PCI_CONFIG_DATA);
}

uint16_t pci_config_read16(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset) {
    uint32_t reg = pci_config_read32(bus, device, func, offset);
    return (uint16_t)((reg >> ((offset & 2) * 8)) & 0xFFFF);
}

void pci_add_device(uint8_t bus, uint8_t device, uint8_t func) {
    uint16_t vendor = pci_config_read16(bus, device, func, 0);
    if (vendor == 0xFFFF) return;

    pci_device_count++;
    pci_device_t* new_list = realloc(pci_devices, sizeof(pci_device_t) * pci_device_count);
    if (!new_list) return;
    pci_devices = new_list;
    
    pci_device_t* dev = &pci_devices[pci_device_count - 1];
    dev->bus = bus;
    dev->device = device;
    dev->function = func;
    dev->vendor_id = vendor;
    dev->device_id = pci_config_read16(bus, device, func, 2);
    
    uint32_t class_reg = pci_config_read32(bus, device, func, 8);
    dev->class_code = (class_reg >> 24) & 0xFF;
    dev->subclass = (class_reg >> 16) & 0xFF;

    for (int i = 0; i < 6; i++) {
        dev->bar[i] = pci_config_read32(bus, device, func, 0x10 + (i * 4));
    }

    uint8_t interface = (class_reg >> 8) & 0xFF;
    if (dev->class_code == 0x0C && dev->subclass == 0x03 && interface == 0x30) {
        printf("[PCI] Found USB 3.0 (xHCI) Controller at %x:%x.%d\n", bus, device, func);
    }

    // В pci.c в функции pci_add_device():
    printf("[PCI] Device %02x:%02x.%d: ", bus, device, func);
    printf("Vendor: 0x%04x, Device: 0x%04x\n", vendor, dev->device_id);
    printf("[PCI] Class: 0x%02x, Subclass: 0x%02x\n", dev->class_code, dev->subclass);
    
    // Вывод всех BAR
    for (int i = 0; i < 6; i++) {
        if (dev->bar[i] != 0) {
            printf("[PCI] BAR%d: 0x%08x\n", i, dev->bar[i]);
        }
    }
}

void pci_init() {
    console_puts("PCI: Scanning bus...\n");
    
    for (uint32_t bus = 0; bus < 256; bus++) {
        for (uint8_t dev = 0; dev < 32; dev++) {
            uint16_t vendor = pci_config_read16((uint8_t)bus, dev, 0, 0);
            if (vendor != 0xFFFF) {
                pci_add_device((uint8_t)bus, dev, 0);
                
                uint8_t header_type = (uint8_t)(pci_config_read32((uint8_t)bus, dev, 0, 0x0C) >> 16);
                if (header_type & 0x80) {
                    for (uint8_t func = 1; func < 8; func++) {
                        if (pci_config_read16((uint8_t)bus, dev, func, 0) != 0xFFFF) {
                            pci_add_device((uint8_t)bus, dev, func);
                        }
                    }
                }
            }
        }
    }

    printf("PCI: Total devices found: %d\n", (int)pci_device_count);
}