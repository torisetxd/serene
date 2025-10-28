// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "apic.h"
#include "firmware/acpi/acpi.h"
#include "arch/x86_64/inline_asm.h"
#include "arch/x86_64/msr.h"
#include "arch/x86_64/port.h"
#include "arch/x86_64/hardware/pic/pic.h"
#include "clib/tiny_printf.h"
#include "arch/limine_requests.h"
#include "arch/x86_64/memory/paging.h"
#include "ioapic.h"

static bool x2apic_mode = false;
static uintptr_t apic_base = 0;

// BAD BAD BAD
static uintptr_t apic_virtual_base = 0xffffffffffff0000;

bool apic_is_x2apic_supported(void) {
    uint32_t eax, ebx, ecx, edx;
    __cpuid(1, eax, ebx, ecx, edx);
      // Check for x2APIC support bit
    return (ecx & (1 << 21)) != 0;
}

// Enable APIC in x2APIC or xAPIC mode
static void apic_enable_mode(void) {
    uint64_t msr = __rdmsr(IA32_APIC_BASE_MSR);
    
    // Set APIC global enable bit
    msr |= (1 << 11);
    
    if (x2apic_mode) {
        // Set x2APIC mode bit
        msr |= (1 << 10);
    }
    
    __wrmsr(IA32_APIC_BASE_MSR, msr);
}
// In x2APIC mode, we use the MSRs
// In xAPIC mode, we use memory-mapped I/O
uint32_t apic_read(uint32_t reg) {
    if (x2apic_mode) {
        return (uint32_t)__rdmsr(IA32_X2APIC_BASE_MSR + (reg >> 4));
    } else {
        return *((volatile uint32_t*)(apic_virtual_base + reg));
    }
}

void apic_write(uint32_t reg, uint32_t value) {
    if (x2apic_mode) {
        __wrmsr(IA32_X2APIC_BASE_MSR + (reg >> 4), value);
    } else {
        *((volatile uint32_t*)(apic_virtual_base + reg)) = value;
    }
}

uint32_t apic_get_id(void) {
    if (x2apic_mode) {
        return apic_read(APIC_ID);
    } else {
        return (apic_read(APIC_ID) >> 24) & 0xFF;
    }
}

void apic_send_eoi(void) {
    apic_write(APIC_EOI, 0);
}

void apic_enable(void) {
    uint32_t spurious = apic_read(APIC_SPURIOUS);
    spurious |= (1 << 8);    // Enable APIC
    spurious |= 0xFF;        // Set spurious vector to 0xFF
    apic_write(APIC_SPURIOUS, spurious);
}

void apic_disable(void) {
    uint32_t spurious = apic_read(APIC_SPURIOUS);
    spurious &= ~(1 << 8);   // Disable APIC
    apic_write(APIC_SPURIOUS, spurious);
}

// Initialize Local APIC
void apic_init(void) {
    x2apic_mode = apic_is_x2apic_supported();

    // Get the APIC base address from MSR
    uint64_t msr = __rdmsr(IA32_APIC_BASE_MSR);
    
    apic_base = msr & 0xFFFFF000;
    paging_map_page(paging_get_kernel_cr3(), apic_base, apic_virtual_base, PTE_PRESENT | PTE_RW);
    apic_enable_mode();

    // Initialize APIC
    apic_write(APIC_TPR, 0);               // Set Task Priority to 0
    if(!x2apic_mode) {
        apic_write(APIC_DFR, 0xF0000000);  // Set Destination Format Register for flat mode
        apic_write(APIC_LDR, 0x01000000);  // Set Logical Destination Register
    }

    // Setup LVT entries
    apic_write(APIC_LVT_TIMER, APIC_MASK_MASKED);
    apic_write(APIC_LVT_THERMAL, APIC_MASK_MASKED);
    apic_write(APIC_LVT_PERF, APIC_MASK_MASKED);
    apic_write(APIC_LVT_LINT0, APIC_MASK_MASKED);
    apic_write(APIC_LVT_LINT1, APIC_MASK_MASKED);
    apic_write(APIC_LVT_ERROR, APIC_MASK_MASKED);

    // Disable legacy PIC
    pic_remap_and_disable(0x20, 0x28);

    // Initialize I/O APIC before enabling local APIC
    ioapic_init();

    apic_enable();

    printf("[APIC] Initialized in %s mode\n", x2apic_mode ? "x2APIC" : "xAPIC");
}