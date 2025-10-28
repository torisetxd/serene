// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "clib/string.h"
#include "arch/limine_requests.h"
#include "arch/spinlock.h"
#include "clib/tiny_printf.h"
#include "serene_platform.h"

#define ALIGN_UP(x, align) ((x + align - 1) & ~(align - 1))
#define ALIGN_DOWN(x, align) ((x / align) * align)

const char* typeToString(uint64_t num) {
    switch (num) {
        case LIMINE_MEMMAP_USABLE: return "LIMINE_MEMMAP_USABLE";
        case LIMINE_MEMMAP_RESERVED: return "LIMINE_MEMMAP_RESERVED";
        case LIMINE_MEMMAP_ACPI_RECLAIMABLE: return "LIMINE_MEMMAP_ACPI_RECLAIMABLE";
        case LIMINE_MEMMAP_ACPI_NVS: return "LIMINE_MEMMAP_ACPI_NVS";
        case LIMINE_MEMMAP_BAD_MEMORY: return "LIMINE_MEMMAP_BAD_MEMORY";
        case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE: return "LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE";
        case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES: return "LIMINE_MEMMAP_EXECUTABLE_AND_MODULES";
        case LIMINE_MEMMAP_FRAMEBUFFER: return "LIMINE_MEMMAP_FRAMEBUFFER";
        default: return "Unknown type";
    }
}

static spinlock_t memory_spinlock;

#define LEVEL_TO_SIZE(x) (1U << (x))
#define MAX_LEVEL 32

typedef struct buddy_info {
    union {
        struct {
            uint64_t level     : 8;
            uint64_t was_split : 1;
            uint64_t is_split  : 1;
            uint64_t free      : 1;
            uint64_t split_x   : 1;
            uint64_t parent_id : 48;
        };
        uint64_t raw;
    };
    uint32_t id;
    uintptr_t phys;
} __attribute__((packed)) mm_phys_info_t;

typedef struct {
    mm_phys_info_t* first;
    mm_phys_info_t* second;
} mm_phys_split_t;

typedef struct {
    uint64_t queue;
    uint64_t total_size;
    mm_phys_info_t* info;
} __attribute__((packed)) mm_phys_entry_t;

mm_phys_entry_t allocation_memory;

int __mm_phys_align_power(uint64_t number) {
    if (number == 0) return 0; 

    uint64_t power = 12; 

    while (LEVEL_TO_SIZE(power) <= number && power < MAX_LEVEL) {
        power++;
    }

    return power - 1; 
}

mm_phys_info_t* mm_phys_find_by_parent(uint64_t parent_id,char split_x) {
    if(split_x) {
        for(size_t i = 0;i < allocation_memory.queue;i++) {
            if(allocation_memory.info[i].parent_id == parent_id && allocation_memory.info[i].split_x)
                return &allocation_memory.info[i];
        }
    } else {
        for(size_t i = 0;i < allocation_memory.queue;i++) {
            if(allocation_memory.info[i].parent_id == parent_id && !allocation_memory.info[i].split_x)
                return &allocation_memory.info[i];
        }
    }
}

mm_phys_info_t* mm_phys_put(uintptr_t phys, uint8_t level) {
    mm_phys_info_t* info = &allocation_memory.info[allocation_memory.queue++];
    info->level = level;
    info->phys = phys;
    info->free = 1;
    info->is_split = 0;
    info->was_split = 0;
    info->parent_id = 0;
    info->split_x = 0;
    return info;
}

mm_phys_info_t* mm_phys_find_phys(uintptr_t phys) {
    for (size_t i = 0; i < allocation_memory.queue; i++) {
        if (allocation_memory.info[i].phys == phys) {
            return &allocation_memory.info[i];
        }
    }
    return NULL;
}

mm_phys_info_t* mm_phys_find_phys_no_split(uintptr_t phys) {
    for (size_t i = 0; i < allocation_memory.queue; i++) {
        if (allocation_memory.info[i].phys == phys && !allocation_memory.info[i].is_split) {
            return &allocation_memory.info[i];
        }
    }
    return NULL;
}

void mm_phys_merge(uint64_t parent_id) {
    mm_phys_info_t* leaf1 = mm_phys_find_by_parent(parent_id, 0);
    mm_phys_info_t* leaf2 = mm_phys_find_by_parent(parent_id, 1);

    if(!leaf1 || !leaf2 || !leaf1->free || !leaf2->free)
        return;

    mm_phys_info_t* leaf = &allocation_memory.info[parent_id];

    leaf1->free = 0;
    leaf2->free = 0;

    leaf->is_split = 0;
    leaf->was_split = 1;

    leaf->free = 1;
    leaf->id = 0;

    leaf1->id = 0;
    leaf2->id = 0;

    if(leaf->parent_id)
        mm_phys_merge(leaf->parent_id);

    return;
}

mm_phys_split_t mm_phys_split(mm_phys_info_t* info) {
    if(!info || LEVEL_TO_SIZE(info->level) == 4096 || !info->free)
        return (mm_phys_split_t){ .first = info, .second = info };

    uintptr_t parent = ((uintptr_t)info - (uintptr_t)allocation_memory.info) / sizeof(mm_phys_info_t);
    mm_phys_info_t* leaf_1 = 0;
    mm_phys_info_t* leaf_2 = 0;

    if(!info->was_split) {
        leaf_1 = mm_phys_put(info->phys,info->level - 1);
        leaf_2 = mm_phys_put(info->phys + LEVEL_TO_SIZE(info->level - 1), info->level - 1);
        
        leaf_1->split_x = 0;
        leaf_1->free = 1;

        leaf_2->split_x = 1;
        leaf_2->free = 1;

        leaf_1->parent_id = parent;
        leaf_2->parent_id = parent;
    } else {
        leaf_1 = mm_phys_find_by_parent(parent,0);
        leaf_2 = mm_phys_find_by_parent(parent,1);
        
        leaf_1->free = 1;
        leaf_2->free = 1;
    }

    info->is_split = 1;
    info->free = 0;
    info->was_split = 1;
    return (mm_phys_split_t){ .first = leaf_1, .second = leaf_2 };
}

mm_phys_info_t* mm_phys_split_maximum(mm_phys_info_t* leaf, uint64_t size) {
    if((size <= LEVEL_TO_SIZE(leaf->level) && LEVEL_TO_SIZE(leaf->level - 1) < size) || LEVEL_TO_SIZE(leaf->level) == 4096)
        return leaf;

    return mm_phys_split_maximum(mm_phys_split(leaf).first,size);
}


void mm_phys_init(struct limine_memmap_response* memory_map) {
    spinlock_lock(&memory_spinlock);

    struct limine_memmap_entry* largest = NULL;
    uint64_t total_pages = 0;
    

    for(size_t i = 0;i < memory_map->entry_count; i++) {
        struct limine_memmap_entry* entry = memory_map->entries[i];

        printf("[mm_phys_init]: mem: 0x%16llx - 0x%16llx (0x%llx): %s\n", entry->base, entry->base + entry->length, entry->length, typeToString(entry->type));

        if(entry->type == LIMINE_MEMMAP_USABLE) {
            total_pages += entry->length / 4096;
            if(largest == NULL) {
                largest = entry;
                continue;
            }
            if(entry->length > largest->length) {
                largest = entry;
            }
        }
    }
    
    printf("\n");
    printf("[mm_phys_init]: mem: 0x%16llx - 0x%16llx (0x%llx): %s\n", largest->base, largest->base + largest->length, largest->length, typeToString(largest->type));

    uint64_t buddy_size = (total_pages * sizeof(mm_phys_info_t));

    memset(&allocation_memory, 0,sizeof(mm_phys_entry_t));
    allocation_memory.info = (mm_phys_info_t*)resolve_hhdm_virt(largest->base);
    memset(allocation_memory.info, 0, buddy_size);

    allocation_memory.queue = 0;

    for(size_t i = 0; i < memory_map->entry_count; i++) {
        struct limine_memmap_entry* entry = memory_map->entries[i];

        if(entry->type == LIMINE_MEMMAP_USABLE) {
            int64_t new_len = new_len = entry->length;
            uintptr_t new_base = new_base = entry->base;
            
            if(new_base == largest->base) {
                new_len = entry->length - buddy_size;
                new_base = ALIGN_UP(entry->base + buddy_size, 4096);
            }

            while(new_len > 4096) {
                (void)mm_phys_put(new_base, __mm_phys_align_power(new_len));
                new_base += LEVEL_TO_SIZE(__mm_phys_align_power(new_len));
                new_len -= LEVEL_TO_SIZE(__mm_phys_align_power(new_len));
            }
        }
    }

    spinlock_unlock(&memory_spinlock);
}

int64_t mm_phys_allocate(size_t size) {
    spinlock_lock(&memory_spinlock);
    uint64_t top_size = UINT64_MAX;
    mm_phys_info_t* nearest_info = 0;

    if(size < 4096)
        size = 4096;

    for(uint64_t i = 0;i < allocation_memory.queue; i++) {
        if(LEVEL_TO_SIZE(allocation_memory.info[i].level) >= size && LEVEL_TO_SIZE(allocation_memory.info[i].level) < top_size && allocation_memory.info[i].free) {
            top_size = LEVEL_TO_SIZE(allocation_memory.info[i].level);
            nearest_info = &allocation_memory.info[i];
        }
    }

    if(nearest_info) {
        mm_phys_info_t* leaf = mm_phys_split_maximum(nearest_info,size);
        leaf->free = 0;
        memset(resolve_hhdm_virt(leaf->phys), 0, LEVEL_TO_SIZE(leaf->level));
        spinlock_unlock(&memory_spinlock);
        return leaf->phys;
    }

    spinlock_unlock(&memory_spinlock);
    return 0;
}

int64_t mm_phys_allocate_id(size_t size, uint32_t id) {
    spinlock_lock(&memory_spinlock);

    uint64_t top_size = UINT64_MAX;
    mm_phys_info_t* nearest_info = 0;

    if(size < 4096)
        size = 4096;

    for(uint64_t i = 0;i < allocation_memory.queue; i++) {
        if(LEVEL_TO_SIZE(allocation_memory.info[i].level) >= size && LEVEL_TO_SIZE(allocation_memory.info[i].level) < top_size && allocation_memory.info[i].free) {
            top_size = LEVEL_TO_SIZE(allocation_memory.info[i].level);
            nearest_info = &allocation_memory.info[i];
        }
    }

    if(nearest_info) {
        mm_phys_info_t* leaf = mm_phys_split_maximum(nearest_info,size);
        leaf->free = 0;
        leaf->id = id;
        memset(resolve_hhdm_virt(leaf->phys), 0, LEVEL_TO_SIZE(leaf->level));
        spinlock_unlock(&memory_spinlock);
        return leaf->phys;
    }

    spinlock_unlock(&memory_spinlock);
    return 0;
}

void mm_phys_free(void* ptr) {
    spinlock_lock(&memory_spinlock);

    mm_phys_info_t* info = mm_phys_find_phys_no_split((uint64_t)ptr);
    if (info == NULL || info->was_split) {
        spinlock_unlock(&memory_spinlock);
        return;
    }
    
    info->id = 1;
    info->free = 1;

    if(info->parent_id) {
        mm_phys_merge(info->parent_id);
    }

    spinlock_unlock(&memory_spinlock);
}