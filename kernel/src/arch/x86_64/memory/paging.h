// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once

#include <stdint.h>
#include <stddef.h>

#define PAGE_SIZE 4096

#define PAT_UNCACHEABLE   (1 << 0)
#define PAT_WRITE_COMBING (1 << 1)
#define PAT_WRITE_THROUGH (1 << 4)
#define PAT_WRITE_PROTECT (1 << 5)
#define PAT_WRITE_BACK    (1 << 6)
#define PAT_UNCACHED      (1 << 7)

#define PTE_MASK_VALUE 0x000ffffffffff000ULL

#define PTE_PRESENT (1ULL << 0)
#define PTE_RW      (1ULL << 1)
#define PTE_USER    (1ULL << 2)
#define PTE_WC      (1ULL << 3)
#define PTE_MMIO    (1ULL << 4)

#define PTE_INDEX(address, bit) (((address) & ((uintptr_t)0x1FF << (bit))) >> (bit))

void paging_init(void);

void paging_map_page_id(uint64_t cr3, uint64_t physical_base, uint64_t virtual_base, uint64_t flags, uint32_t allocation_id);
void paging_map_page(uint64_t cr3, uint64_t physical_base, uint64_t virtual_base, uint64_t flags);
void paging_map_whole_range_id(uintptr_t cr3, uintptr_t physical_base, uintptr_t virtual_base, size_t bytes_to_map, uint64_t flags, uint32_t allocation_id);
void paging_map_whole_range(uintptr_t cr3, uintptr_t physical_base, uintptr_t virtual_base, size_t bytes_to_map, uint64_t flags);

uintptr_t paging_get_kernel_cr3();

static inline void paging_flush_tlb(uintptr_t addr) {
   asm volatile("invlpg (%0)" ::"r" (addr) : "memory");
}