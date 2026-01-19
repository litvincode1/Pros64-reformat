#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <simd.h>
#include <limine.h>
#include <acpi/acpi.h>
#include <acpi/lapic/lapic.h>

#include <idt/idt.h>
#include <mm/mem.h>
#include <gdt/gdt.h>
#include <msi/msi.h>
#include <gop/gop.h>
#include <pci/pci.h>
#include <usb/xhci.h>

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(4);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

void kmain(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) for(;;);
    if (!framebuffer_request.response || framebuffer_request.response->framebuffer_count < 1) for(;;);

    struct limine_framebuffer *framebuffer = framebuffer_request.response->framebuffers[0];
    init_lfb(framebuffer);
    clear_screen(0);
    console_puts("Lfb loaded\n");

    simd_init();
    console_puts("Simd manager init\n");

    gdt_init();
    console_puts("Gdt manager init\n");

    init_idt();
    console_puts("Idt manager init\n");

    init_mm(&hhdm_request, &memmap_request);
    console_puts("Memory Manager init\n");

    pci_init();
    console_puts("Pci manager init\n");

    acpi_init(&rsdp_request, &hhdm_request);
    console_puts("Acpi init\n");

    lapic_init();
    lapic_timer_init(100);
    console_puts("LAPIC timer configured\n");

    disable_pic();
    console_puts("PIC disabled\n");

    // === USB 3.0 xHCI SETUP ===
    console_puts("\n=== USB 3.0 Setup ===\n");
    
    pci_device_t *xhci_dev = NULL;
    for (size_t i = 0; i < pci_device_count; i++) {
        pci_device_t *dev = &pci_devices[i];
        if (dev->class_code == 0x0C && dev->subclass == 0x03) {
            uint32_t class_reg = pci_config_read32(dev->bus, dev->device, dev->function, 0x08);
            uint8_t prog_if = (class_reg >> 8) & 0xFF;
            if (prog_if == 0x30) {
                xhci_dev = dev;
                break;
            }
        }
    }

    if (xhci_dev) {
        pci_enable_msi(xhci_dev, 0x30);
            asm volatile("sti");
        xhci_init(xhci_dev);
    }

    console_puts("\n=== SYSTEM READY ===\n");

    
    while (true) {
        swap_buffers();
    }
}