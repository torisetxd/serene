// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "ioapic.h"
#include "apic.h"
#include "firmware/acpi/acpi.h"
#include "arch/x86_64/memory/paging.h"
#include "clib/tiny_printf.h"

#define IOAPIC_DEFAULT_BASE 0xFEC00000

static volatile uint32_t* ioapic_ptr = (volatile uint32_t*)0xfffffffffffff000;
static uint32_t max_redirection_entry = 0;

static uint32_t ioapic_read(uint32_t reg) {
    ioapic_ptr[0] = reg;
    return ioapic_ptr[4];
}

static void ioapic_write(uint32_t reg, uint32_t value) {
    ioapic_ptr[0] = reg;
    ioapic_ptr[4] = value;
}

static void ioapic_set_entry(uint8_t index, uint64_t data) {
    ioapic_write(IOAPIC_REG_REDTBL_BASE + index * 2, (uint32_t)data);
    ioapic_write(IOAPIC_REG_REDTBL_BASE + index * 2 + 1, (uint32_t)(data >> 32));
}

void ioapic_map_irq(uint8_t irq, uint8_t vector, uint8_t destination) {
    uint64_t redirect = vector;
    
    // Set delivery mode to Fixed
    redirect |= IOAPIC_DELIVERY_FIXED;
    
    // Set destination APIC ID
    redirect |= ((uint64_t)destination << IOAPIC_DEST_SHIFT);
    
    ioapic_set_entry(irq, redirect);
}

void ioapic_init(void) {
    // Map I/O APIC at a fixed virtual address
    paging_map_page(paging_get_kernel_cr3(), IOAPIC_DEFAULT_BASE, (uintptr_t)ioapic_ptr, PTE_PRESENT | PTE_RW);
    
    // Read I/O APIC version register
    uint32_t ver = ioapic_read(IOAPIC_REG_VER);
    max_redirection_entry = ((ver >> 16) & 0xFF) + 1;
    
    printf("[IOAPIC] Version: %x, Max Redirection Entries: %d\n", ver & 0xFF, max_redirection_entry);
    
    // Mask all entries initially
    for (uint32_t i = 0; i < max_redirection_entry; i++) {
        ioapic_set_entry(i, IOAPIC_MASKED);
    }
    
    // Map the PS/2 keyboard IRQ (legacy IRQ 1) to vector 0x21
    // Get the current processor's APIC ID for the destination
    uint8_t bsp_apic_id = apic_get_id();
    ioapic_map_irq(1, 0x21, bsp_apic_id);
    
    printf("[IOAPIC] PS/2 Keyboard IRQ mapped to vector 0x21\n");
}