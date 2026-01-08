#include "usb.h"
#include <stdio.h>
#include <stdlib.h> 
#include <string.h>

xhci_controller_t* g_xhci_ctrl = NULL;

// Вспомогательные функции чтения/записи MMIO (адрес теперь виртуальный)
static inline uint32_t mmio_read32(uintptr_t addr) {
    return *(volatile uint32_t*)addr;
}

static inline void mmio_write32(uintptr_t addr, uint32_t val) {
    *(volatile uint32_t*)addr = val;
}

static inline uint64_t mmio_read64(uintptr_t addr) {
    return *(volatile uint64_t*)addr;
}

static inline void mmio_write64(uintptr_t addr, uint64_t val) {
    *(volatile uint64_t*)addr = val;
}

static void xhci_reset_controller() {
    uintptr_t op_regs = g_xhci_ctrl->mmio_base + g_xhci_ctrl->cap_length;
    
    uint32_t cmd = mmio_read32(op_regs + XHCI_USB_CMD);
    mmio_write32(op_regs + XHCI_USB_CMD, cmd | 0x02);

    while (mmio_read32(op_regs + XHCI_USB_CMD) & 0x02) {
        asm("pause");
    }
    
    while (mmio_read32(op_regs + XHCI_USB_STS) & 0x800) {
        asm("pause");
    }

    printf("USB: xHCI Controller Reset Complete.\n");
}

static void xhci_setup_command_ring() {
    g_xhci_ctrl->command_ring_size_bytes = 32 * sizeof(xhci_trb_t);
    // xHCI требует 64-байтовое выравнивание для колец.
    // malloc не гарантирует выравнивание > 16 байт, но мы используем ALIGN_UP
    void* buffer = malloc(g_xhci_ctrl->command_ring_size_bytes + 64); 
    uintptr_t aligned_virt_addr = ALIGN_UP((uintptr_t)buffer, 64);

    g_xhci_ctrl->command_ring_virt = (xhci_trb_t*)aligned_virt_addr;
    memset(g_xhci_ctrl->command_ring_virt, 0, g_xhci_ctrl->command_ring_size_bytes);
    
    // Предполагаем, что virt_to_phys определена и работает корректно
    g_xhci_ctrl->command_ring_phys = virt_to_phys((uintptr_t)g_xhci_ctrl->command_ring_virt);
    g_xhci_ctrl->command_cycle_bit = 1;

    uintptr_t op_regs = g_xhci_ctrl->mmio_base + g_xhci_ctrl->cap_length;
    mmio_write64(op_regs + XHCI_CRCR, g_xhci_ctrl->command_ring_phys | 0x1); 
    
    printf("USB: Command Ring setup at P: %p V: %p\n", (void*)g_xhci_ctrl->command_ring_phys, (void*)g_xhci_ctrl->command_ring_virt);
}

static void xhci_setup_dcbaap(uint8_t max_slots) {
    // DCBAAP требует 32-байтовое выравнивание
    size_t dcbaap_size = (max_slots + 1) * sizeof(uint64_t); 
    void* buffer = malloc(dcbaap_size + 32);

    uintptr_t aligned_virt_addr = ALIGN_UP((uintptr_t)buffer, 32);
    g_xhci_ctrl->dcbaap_virt = (uint64_t*)aligned_virt_addr;
    memset(g_xhci_ctrl->dcbaap_virt, 0, dcbaap_size);
    g_xhci_ctrl->dcbaap_phys = virt_to_phys((uintptr_t)g_xhci_ctrl->dcbaap_virt);

    uintptr_t op_regs = g_xhci_ctrl->mmio_base + g_xhci_ctrl->cap_length;
    mmio_write64(op_regs + XHCI_DCBAAP, g_xhci_ctrl->dcbaap_phys);
    
    printf("USB: DCBAAP setup at P: %p V: %p\n", (void*)g_xhci_ctrl->dcbaap_phys, (void*)g_xhci_ctrl->dcbaap_virt);
}


void xhci_setup(pci_device_t* dev) {
    g_xhci_ctrl = (xhci_controller_t*)malloc(sizeof(xhci_controller_t));
    if (!g_xhci_ctrl) return; 

    // ИСПРАВЛЕНИЕ ОШИБКИ КОМПИЛЯЦИИ: dev->bar является массивом, обращаемся через индекс 0
    uintptr_t physical_bar = (uintptr_t)(dev->bar[0] & ~0xF);

    // CRITICAL: Отображаем физический BAR в виртуальное пространство ядра
    // Вызов map_pages из mem.h: 
    // map_pages(physical_bar, physical_bar, 1, PAGE_PRESENT | PAGE_WRITABLE);
    g_xhci_ctrl->mmio_base = physical_bar; // Используем identity mapping как пример

    // Вам нужно добавить реализацию pci_config_write16 в pci.c, если ее нет
    // uint16_t pci_cmd = pci_config_read16(dev->bus, dev->device, dev->function, 0x04);
    // pci_config_write16(dev->bus, dev->device, dev->function, 0x04, pci_cmd | 0x04);

    uintptr_t cap_regs = g_xhci_ctrl->mmio_base;
    g_xhci_ctrl->cap_length = mmio_read32(cap_regs) & 0xFF;
    uint8_t max_slots = (mmio_read32(cap_regs + 0x04) >> 27) & 0xFF;
    
    printf("USB: xHCI Max Slots: %d\n", (int)max_slots);

    xhci_reset_controller();
    
    xhci_setup_dcbaap(max_slots);
    xhci_setup_command_ring();
    
    uintptr_t op_regs = g_xhci_ctrl->mmio_base + g_xhci_ctrl->cap_length;
    uint32_t cmd = mmio_read32(op_regs + XHCI_USB_CMD);
    mmio_write32(op_regs + XHCI_USB_CMD, cmd | 0x01); // Set Run bit

    printf("USB: xHCI Controller Started.\n");
}

void usb_init() {
    printf("USB: Searching for xHCI controllers...\n");

    if (pci_devices == NULL) {
        printf("USB: PCI bus not scanned yet! Call pci_init() first.\n");
        return;
    }
    
    for (size_t i = 0; i < pci_device_count; i++) {
        pci_device_t* dev = &pci_devices[i];

        if (dev->class_code == USB_CLASS && dev->subclass == USB_SUBCLASS) {
            uint8_t prog_if = (pci_config_read32(dev->bus, dev->device, dev->function, 0x08) >> 8) & 0xFF;

            if (prog_if == USB_PROGIF) {
                printf("USB: Found xHCI controller at %x:%x.%d\n", dev->bus, dev->device, dev->function);
                xhci_setup(dev);
                return; 
            }
        }
    }
    printf("USB: No xHCI controller found.\n");
}

// Устранение ошибки компилятора 'unused parameter regs'
void xhci_handle_interrupt(struct registers* regs) {
    (void)regs; // Помечаем параметр как намеренно неиспользуемый

    // Здесь должна быть логика обработки Event Ring'ов
    // console_puts("USB: xHCI Interrupt received!\n");
}