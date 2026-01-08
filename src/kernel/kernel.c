#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>
#include <stdio.h>
#include <stdlib.h>

#include "idt/idt.h"
#include "mm/mem.h"
#include "gdt/gdt.h"

#include "drivers/gop/gop.h"
#include "drivers/pci/pci.h"
#include "drivers/usb/usb.h"

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(4);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

void enable_sse(void) {
    uint64_t cr0, cr4;
    __asm__ __volatile__ ("mov %%cr0, %0" : "=r"(cr0));
    cr0 &= ~(1ULL << 2);
    cr0 |= (1ULL << 1);
    __asm__ __volatile__ ("mov %0, %%cr0" : : "r"(cr0));

    __asm__ __volatile__ ("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= (1ULL << 9);
    cr4 |= (1ULL << 10);
    __asm__ __volatile__ ("mov %0, %%cr4" : : "r"(cr4));
}

static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

void kmain(void) {
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) for (;;);
    if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) for (;;);

    struct limine_framebuffer *framebuffer = framebuffer_request.response->framebuffers[0];
    init_lfb(framebuffer);
    enable_sse();    
    clear_screen(0);
    console_puts("Lfb loaded\n");
    console_puts("sse2 enabled and clear screen\n");

    gdt_init();
    console_puts("Gdt manager init\n");

    init_idt();
    console_puts("Idt manager init\n");

    init_mm();
    console_puts("Memory Manager init\n");

    //pci_init();
    //console_puts("Pci manager init\n");

    //usb_init();
    //console_puts("Ubs Xhci usb 3.0 init\n");

    //int i = 5;
    //i = i / (10 - 10);

    while (true) {
        swap_buffers();
    }
}