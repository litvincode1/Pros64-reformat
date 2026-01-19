#ifndef _XHCI_H
#define _XHCI_H

#include <pci/pci.h>
#include <stdbool.h>
#include <stdint.h>

#define XHCI_USBCMD     0x00
#define XHCI_USBSTS     0x04
#define XHCI_PAGESIZE   0x08
#define XHCI_CRCR       0x18
#define XHCI_DCBAAP     0x30

#define USBCMD_HCRST    (1 << 1)
#define USBCMD_RS       (1 << 0)
#define USBCMD_INTE     (1 << 2)
#define USBSTS_HCH      (1 << 0)
#define USBSTS_CNR      (1 << 11)
#define USBSTS_IP       (1 << 3)

typedef struct {
    uint64_t slot_context;
    uint64_t endpoint_context[31];
} __attribute__((packed)) xhci_device_context_t;

typedef struct {
    uint64_t parameter;
    uint32_t status;
    uint32_t control;
} __attribute__((packed)) xhci_trb_t;

typedef struct {
    volatile uint32_t *mmio;
    uintptr_t phys_base;
    uint64_t *dcbaa;
    xhci_trb_t *cmd_ring;
    xhci_trb_t *event_ring;
    uint32_t max_slots;
    uint32_t max_intrs;
    uint32_t doorbell_offset;
    uint32_t runtime_offset;
} xhci_controller_t;

bool xhci_init(pci_device_t *dev);
void xhci_handle_interrupt(void);

#endif /* _XHCI_H */