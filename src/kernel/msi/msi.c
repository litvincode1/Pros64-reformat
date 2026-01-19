#include "msi.h"
#include <stdio.h>
#include <io/io.h>
#include <acpi/lapic/lapic.h>

volatile uint32_t msi_count = 0;

static inline uint8_t pci_read8(pci_device_t *d, uint16_t off) {
    uint32_t v = pci_config_read32(
        d->bus, d->device, d->function, off & ~3);
    return (v >> ((off & 3) * 8)) & 0xFF;
}

static inline uint16_t pci_read16(pci_device_t *d, uint16_t off) {
    return pci_config_read16(
        d->bus, d->device, d->function, off);
}

static inline void pci_write16(pci_device_t *d, uint16_t off, uint16_t val) {
    uint32_t reg = pci_config_read32(
        d->bus, d->device, d->function, off & ~3);

    uint32_t shift = (off & 2) * 8;
    reg &= ~(0xFFFFu << shift);
    reg |= ((uint32_t)val << shift);

    outl(0xCF8,
        0x80000000 |
        (d->bus << 16) |
        (d->device << 11) |
        (d->function << 8) |
        (off & 0xFC));

    outl(0xCFC, reg);
}

static inline void pci_write32(pci_device_t *d, uint16_t off, uint32_t val) {
    outl(0xCF8,
        0x80000000 |
        (d->bus << 16) |
        (d->device << 11) |
        (d->function << 8) |
        (off & 0xFC));
    outl(0xCFC, val);
}

static int pci_find_capability(pci_device_t *dev, uint8_t cap_id) {
    uint16_t status = pci_read16(dev, 0x06);
    if (!(status & (1 << 4)))
        return -1;

    uint8_t cap = pci_read8(dev, 0x34);
    while (cap) {
        if (pci_read8(dev, cap) == cap_id)
            return cap;
        cap = pci_read8(dev, cap + 1);
    }
    return -1;
}

bool pci_enable_msi(pci_device_t *dev, uint8_t vector) {
    int cap = pci_find_capability(dev, 0x05); // MSI
    if (cap < 0) {
        printf("MSI: device %02x:%02x.%u has no MSI\n",
               dev->bus, dev->device, dev->function);
        return false;
    }

    uint16_t ctrl = pci_read16(dev, cap + 2);

    uint32_t msg_addr = 0xFEE00000;
    uint16_t msg_data = vector;

    pci_write32(dev, cap + 4, msg_addr);

    if (ctrl & (1 << 7)) {
        pci_write32(dev, cap + 8, 0);
        pci_write16(dev, cap + 12, msg_data);
    } else {
        pci_write16(dev, cap + 8, msg_data);
    }

    ctrl |= 1;
    pci_write16(dev, cap + 2, ctrl);

    printf("MSI: enabled %02x:%02x.%u vector=0x%02x\n",
        dev->bus & 0xFF, 
        dev->device & 0xFF, 
        dev->function,
        vector & 0xFF);

    return true;
}

