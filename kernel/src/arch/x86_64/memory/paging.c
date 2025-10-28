// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle


#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "limine.h"
#include "arch/x86_64/inline_asm.h"
#include "arch/limine_requests.h"
#include "arch/x86_64/memory/physical_allocator.h"
#include "arch/spinlock.h"
#include "serene_platform.h"
#include "clib/tiny_printf.h"
#include "paging.h"
#include "arch/x86_64/inline_asm.h"
#include "arch/x86_64/msr.h"

uintptr_t kernel_cr3;

uintptr_t paging_get_kernel_cr3() {
	return kernel_cr3;
}

inline void set_pat(uint8_t index, uint8_t type) {
    uint64_t pat = __rdmsr(IA32_PAT_MSR);
    pat &= ~(0xFFULL << (index * 8));
    pat |= ((uint64_t)type << (index * 8));
    __wrmsr(IA32_PAT_MSR, pat);
}


uint64_t* __paging_next_level(uint64_t* table, uint16_t idx, uint64_t flags, uint32_t allocation_id) {
    // If entry not present, allocate a frame for the page table.
    if (!(table[idx] & PTE_PRESENT)) {
        uintptr_t new_phys = (uintptr_t)mm_phys_allocate_id(4096, allocation_id);
        // zero the page table before use via its virtual mapping
        uint64_t* new_virt = (uint64_t*)resolve_hhdm_virt(new_phys);
        for (size_t i = 0; i < 512; ++i) new_virt[i] = 0;
        // store physical address with flags (ensure low bits are flags)
        table[idx] = ((uint64_t)new_phys & PTE_MASK_VALUE) | (flags & 0xFFF);
    }
    // Return virtual pointer to that table page
    return (uint64_t*)resolve_hhdm_virt(table[idx] & PTE_MASK_VALUE);
}

// Map a single 4KiB page. 'cr3' is the physical address of the a PML4.
void paging_map_page_id(uint64_t cr3, uint64_t physical_base, uint64_t virtual_base, uint64_t flags, uint32_t allocation_id) {
    uint64_t align_phys = ALIGN_DOWN(physical_base, 4096);
    uint64_t align_virt = ALIGN_DOWN(virtual_base, 4096);

    // cr3 is physical; convert to virtual via HHDM so we can walk
    uint64_t* virtual_cr3 = (uint64_t*)resolve_hhdm_virt(cr3);

    uint64_t* pml3 = __paging_next_level(virtual_cr3, (uint16_t)PTE_INDEX(align_virt, 39), PTE_PRESENT | PTE_RW, allocation_id);
    uint64_t* pml2 = __paging_next_level(pml3, (uint16_t)PTE_INDEX(align_virt, 30), PTE_PRESENT | PTE_RW, allocation_id);
    uint64_t* pml1 = __paging_next_level(pml2, (uint16_t)PTE_INDEX(align_virt, 21), PTE_PRESENT | PTE_RW, allocation_id);

    // final PTE: physical frame | flags (ensure present bit is set if caller requested)
    uint64_t entry = (align_phys & PTE_MASK_VALUE) | (flags & 0xFFF);
    pml1[PTE_INDEX(align_virt, 12)] = entry;
}

void paging_map_page(uint64_t cr3, uint64_t physical_base, uint64_t virtual_base, uint64_t flags) {
    paging_map_page_id(cr3, physical_base, virtual_base, flags, 0);
}

void paging_map_whole_range_id(uintptr_t cr3, uintptr_t physical_base, uintptr_t virtual_base, size_t bytes_to_map, uint64_t flags, uint32_t allocation_id) {
    if (bytes_to_map == 0) return;

    uintptr_t phys = ALIGN_DOWN(physical_base, 4096);
    uintptr_t virt = ALIGN_DOWN(virtual_base, 4096);
    size_t mapped = 0;
    while (mapped < bytes_to_map) {
        paging_map_page_id(cr3, phys + mapped, virt + mapped, flags, allocation_id);
        mapped += 4096;
    }
}

void paging_map_whole_range(uintptr_t cr3, uintptr_t physical_base, uintptr_t virtual_base, size_t bytes_to_map, uint64_t flags) {
    paging_map_whole_range_id(cr3, physical_base, virtual_base, bytes_to_map, flags, 0);
}

void map_kernel(uintptr_t cr3, uint32_t allocation_id) {
    extern uint64_t kernel_start;
    extern uint64_t kernel_end;
    struct limine_executable_address_response* kernel_mapping = get_kernel_virtual_response();

    uintptr_t start = ALIGN_DOWN((uintptr_t)&kernel_start, 4096);
    uintptr_t end = ALIGN_UP((uintptr_t)&kernel_end, 4096);
 
	// kernel_mapping->virtual_base is the source virtual base (where kernel is currently linked),
    // kernel_mapping->physical_base is the corresponding physical base. We map target virtual
    // addresses (the kernel's higher-half addresses) to the physical frames.
	printf("kernel_mapping->virtual_base=%p\n", kernel_mapping->virtual_base);
	printf("kernel_mapping->physical_base=%p\n", kernel_mapping->physical_base);
	printf("&kernel_start=%p &kernel_end=%p\n", &kernel_start, &kernel_end);
	
    for (uintptr_t va = start; va < end; va += 4096) {
        uintptr_t offset = va - kernel_mapping->virtual_base;
        uintptr_t phys = kernel_mapping->physical_base + offset;
        paging_map_page_id(cr3, phys, va, PTE_PRESENT | PTE_RW, allocation_id);
    }
}

void paging_init(void) {
    kernel_cr3 = (uintptr_t)mm_phys_allocate(4096);

    // zero that shit
    uint64_t* pml4_virt = (uint64_t*)resolve_hhdm_virt(kernel_cr3);
    for (size_t i = 0; i < 512; ++i) pml4_virt[i] = 0;

    // Set PAT entries we want
    set_pat(1, PAT_WRITE_COMBING);
    set_pat(2, PAT_UNCACHEABLE);

	// we might wanna use these
    struct limine_memmap_response* mmap = get_memmap_response();
    for (size_t i = 0; i < mmap->entry_count; i++) {
        struct limine_memmap_entry* current = mmap->entries[i];

        uintptr_t phys_base = current->base;
        uintptr_t virt_base = (uintptr_t)resolve_hhdm_virt(current->base);

        if (current->type == LIMINE_MEMMAP_USABLE ||
            current->type == LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE ||
            current->type == LIMINE_MEMMAP_EXECUTABLE_AND_MODULES) {
            paging_map_whole_range(kernel_cr3, phys_base, virt_base, current->length, PTE_PRESENT | PTE_RW);
        }

        if (current->type == LIMINE_MEMMAP_FRAMEBUFFER) {
            paging_map_whole_range(kernel_cr3, phys_base, virt_base, current->length, PTE_PRESENT | PTE_RW | PTE_WC);
        }

        if(current->type == LIMINE_MEMMAP_ACPI_RECLAIMABLE) {
            paging_map_whole_range(kernel_cr3, phys_base, virt_base, current->length, PTE_PRESENT | PTE_WC);
        }
    }

    // Map kernel code/data into the new PML4 so we don't page fault instantly
    map_kernel(kernel_cr3, 0);

    // Switch cr3's and watch everything go up in flames
    write_cr3(kernel_cr3);
}