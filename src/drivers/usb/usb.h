#ifndef USB_H
#define USB_H

#include "../pci/pci.h"
#include "../../kernel/mm/mem.h"
#include <stdint.h>
#include <stddef.h>
#include "../../kernel/idt/idt.h"

#define USB_CLASS    0x0C
#define USB_SUBCLASS 0x03
#define USB_PROGIF   0x30

#define XHCI_USB_CMD    0x00
#define XHCI_USB_STS    0x04
#define XHCI_CRCR       0x14
#define XHCI_DCBAAP     0x30
#define XHCI_PAGESIZE   0x08

#define TRB_TYPE_ENABLE_SLOT 9
#define TRB_TYPE_LINK        6

typedef struct __attribute__((packed, aligned(16))) {
    uint64_t ptr;
    uint32_t status;
    uint32_t control;
} xhci_trb_t;

typedef struct {
    uintptr_t mmio_base;
    uint32_t cap_length;
    
    xhci_trb_t* command_ring_virt;
    uint64_t command_ring_phys;
    uint32_t command_cycle_bit;
    size_t command_ring_size_bytes;

    uint64_t* dcbaap_virt;
    uint64_t dcbaap_phys;

} xhci_controller_t;

extern xhci_controller_t* g_xhci_ctrl;

void usb_init();
void xhci_setup(pci_device_t* dev);
//static void xhci_reset_controller();
//static void xhci_setup_command_ring();
//static void xhci_setup_dcbaap(uint8_t max_slots);
void xhci_handle_interrupt(struct registers* regs);

#endif