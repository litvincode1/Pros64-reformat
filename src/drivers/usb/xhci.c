#include "xhci.h"
#include <mm/mem.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static xhci_controller_t xhci_ctrl;

#define XHCI_READ32(offset) (*(volatile uint32_t*)((uintptr_t)xhci_ctrl.mmio + (offset)))
#define XHCI_WRITE32(offset, value) (*(volatile uint32_t*)((uintptr_t)xhci_ctrl.mmio + (offset)) = (value))

bool xhci_init(pci_device_t *dev) {
    printf("\n=== xHCI Full Initialization ===\n");

    uint32_t bar0_val = dev->bar[0];
    uintptr_t bar0 = bar0_val & ~0xF;
    printf("BAR0: 0x%x (raw: 0x%x)\n", bar0, bar0_val);

    printf("\n=== xHCI DEBUG START ===\n");
    printf("PCI BAR0 raw: 0x%x\n", dev->bar[0]);
    printf("PCI BAR0 type: %s\n", (dev->bar[0] & 1) ? "IO" : "MMIO");
    printf("PCI BAR0 prefetch: %s\n", (dev->bar[0] & 8) ? "yes" : "no");

    printf("Calling mmio_map_region(0x%lx, 0x10000)\n", bar0);
    volatile uint32_t *mmio = (uint32_t*)mmio_map_region(bar0, 0x10000);
    printf("mmio_map_region returned: %p\n", mmio);

    if (!mmio) {
        printf("Failed to map MMIO\n");
        return false;
    }

    printf("\nMMIO dump (first 64 bytes):\n");
    for (int i = 0; i < 16; i++) {
        printf("[%02x]: 0x%08x", i*4, mmio[i]);
        if ((i % 4) == 3) printf("\n");
        else printf("  ");
    }

    uint8_t *mmio8 = (uint8_t*)mmio;
    printf("\nParsing capability registers:\n");
    printf("CAPLENGTH [0x00]: 0x%02x\n", mmio8[0]);
    printf("RESERVED  [0x01]: 0x%02x\n", mmio8[1]);
    printf("HCIVERSION[0x02]: 0x%04x\n", *(uint16_t*)(mmio8 + 2));
    printf("HCSPARAMS1[0x04]: 0x%08x\n", *(uint32_t*)(mmio8 + 4));
    printf("HCSPARAMS2[0x08]: 0x%08x\n", *(uint32_t*)(mmio8 + 8));
    printf("HCSPARAMS3[0x0C]: 0x%08x\n", *(uint32_t*)(mmio8 + 12));
    printf("HCCPARAMS1[0x10]: 0x%08x\n", *(uint32_t*)(mmio8 + 16));

    uint8_t cap_len = mmio8[0];
    volatile uint32_t *op_regs = (volatile uint32_t*)(mmio8 + cap_len);
    printf("\nOperational registers at offset 0x%x:\n", cap_len);
    printf("USBCMD [0x%x]: 0x%08x\n", cap_len, op_regs[0]);
    printf("USBSTS [0x%x]: 0x%08x\n", cap_len + 4, op_regs[1]);
    printf("PAGESIZE[0x%x]: 0x%08x\n", cap_len + 8, op_regs[2]);

    printf("=== xHCI DEBUG END ===\n\n");

    uint16_t hciversion = *(volatile uint16_t*)(mmio8 + 2);
    uint32_t hcsparams1 = *(volatile uint32_t*)(mmio8 + 4);
    uint8_t max_slots = hcsparams1 & 0xFF;
    uint16_t max_intrs = (hcsparams1 >> 8) & 0x7FF;
    uint8_t max_ports = (hcsparams1 >> 24) & 0xFF;

    printf("xHCI Version: 0x%04x (xHCI %d.%d)\n", hciversion, hciversion >> 8, hciversion & 0xFF);
    printf("Max Slots: %d, Max Interrupts: %d, Max Ports: %d\n", max_slots, max_intrs, max_ports);

    printf("Resetting controller...\n");
    op_regs[0] |= (1 << 1); // USBCMD.HCRST

    uint32_t timeout = 1000000;
    while (op_regs[0] & (1 << 1)) {
        asm volatile("pause");
        if (--timeout == 0) {
            printf("Reset timeout\n");
            return false;
        }
    }
    printf("Reset complete\n");

    timeout = 1000000;
    while (op_regs[1] & (1 << 11)) { // USBSTS.CNR
        asm volatile("pause");
        if (--timeout == 0) {
            printf("CNR timeout\n");
            return false;
        }
    }
    printf("Controller ready\n");

    size_t dcbaa_size = (max_slots + 1) * sizeof(uint64_t);
    xhci_ctrl.dcbaa = (uint64_t*)kmalloc(dcbaa_size);
    if (!xhci_ctrl.dcbaa) {
        printf("Failed to allocate DCBAA\n");
        return false;
    }

    for (uint32_t i = 0; i <= max_slots; i++) {
        xhci_ctrl.dcbaa[i] = 0;
    }

    uintptr_t dcbaa_phys = virt_to_phys((uintptr_t)xhci_ctrl.dcbaa);
    *(volatile uint64_t*)(mmio8 + cap_len + 0x30) = dcbaa_phys; // DCBAAP

    printf("DCBAA: virt=%p, phys=0x%lx\n", xhci_ctrl.dcbaa, dcbaa_phys);

    xhci_ctrl.cmd_ring = (xhci_trb_t*)kmalloc(4096);
    if (!xhci_ctrl.cmd_ring) {
        printf("Failed to allocate Command Ring\n");
        return false;
    }

    memset(xhci_ctrl.cmd_ring, 0, 4096);
    xhci_ctrl.cmd_ring[0].control = (1 << 0); // Cycle bit = 1

    uintptr_t cmd_ring_phys = virt_to_phys((uintptr_t)xhci_ctrl.cmd_ring);
    *(volatile uint64_t*)(mmio8 + cap_len + 0x18) = cmd_ring_phys | (1 << 3); // CRCR.RCS = 1

    printf("Command Ring: virt=%p, phys=0x%lx\n", xhci_ctrl.cmd_ring, cmd_ring_phys);

    op_regs[0] |= (1 << 2);

    printf("Starting controller...\n");
    op_regs[0] |= (1 << 0);

    timeout = 1000000;
    while (op_regs[1] & (1 << 0)) {
        asm volatile("pause");
        if (--timeout == 0) {
            printf("Start timeout\n");
            return false;
        }
    }
    printf("Controller started\n");

    xhci_ctrl.event_ring = (xhci_trb_t*)kmalloc(4096);
    if (!xhci_ctrl.event_ring) {
        printf("Failed to allocate Event Ring\n");
        return false;
    }
    memset(xhci_ctrl.event_ring, 0, 4096);

    printf("xHCI fully initialized\n");
    return true;
}

void xhci_handle_interrupt(void) {
    if (!xhci_ctrl.mmio) return;
    
    volatile uint32_t *op_regs = (volatile uint32_t*)((uintptr_t)xhci_ctrl.mmio + *(volatile uint8_t*)xhci_ctrl.mmio);
    uint32_t usbsts = *(volatile uint32_t*)(op_regs + 4);
    
    if (usbsts & USBSTS_IP) {
        *(volatile uint32_t*)(op_regs + 4) = USBSTS_IP;
        
        static int count = 0;
        count++;
        if (count % 5 == 0) {
            console_puts("!");
        }
    }
}