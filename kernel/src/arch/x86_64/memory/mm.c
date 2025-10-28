// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "limine.h"
#include "arch/limine_requests.h"
#include "arch/x86_64/memory/physical_allocator.h"
#include "arch/spinlock.h"
#include "serene_platform.h"
#include "clib/tiny_printf.h"
#include "paging.h"
#include "arch/x86_64/inline_asm.h"
#include "mm.h"

typedef struct mm_header {
   uint32_t size;
   uint8_t free;
   struct mm_header* pNext;
} mm_header_t;

#define HEAP_SIZE 1024 * 1024

uint8_t* heap_pool;
mm_header_t* heap_end;
mm_header_t* current;

spinlock_t memory_lock = { 0 };

void mm_init() {
    heap_pool = (uint8_t*)resolve_hhdm_virt((uintptr_t)mm_phys_allocate(HEAP_SIZE));
    mm_header_t* block = (mm_header_t*)heap_pool;

    block->size = HEAP_SIZE - sizeof(mm_header_t);
    block->free = 1;
    block->pNext = NULL;

    current = (mm_header_t*)heap_pool;
    heap_end = (mm_header_t*)heap_pool;
}

void* mm_allocate(size_t size) {
    spinlock_lock(&memory_lock);

    size_t total_size = size + sizeof(mm_header_t);
    if ((uint64_t)heap_end + total_size <= (uint64_t)heap_pool + HEAP_SIZE) {
        mm_header_t* block = heap_end;
        block->size = size;
        block->free = 0;
        block->pNext = NULL;

        heap_end = (mm_header_t*)((uint64_t)heap_end + total_size);

        spinlock_unlock(&memory_lock);
        return (void*)((uint64_t)block + sizeof(mm_header_t));
    }

    mm_header_t* start = current;
    do {
            if (current->free && current->size >= size) {
            if (current->size > size + sizeof(mm_header_t)) {

                mm_header_t* new_block = (mm_header_t*)((char*)current + sizeof(mm_header_t) + size);


                new_block->size = current->size - size - sizeof(mm_header_t);
                new_block->free = 1;
                new_block->pNext = current->pNext;

                current->size = size;
                current->pNext = new_block;
            }

            current->free = 0;
            void* allocated = (void*)((char*)current + sizeof(mm_header_t));
            current = current->pNext ? current->pNext : (mm_header_t*)heap_pool;
            spinlock_unlock(&memory_lock);
            return allocated;
        }

        current = current->pNext ? current->pNext : (mm_header_t*)heap_pool;
    } while (current != start);

    spinlock_unlock(&memory_lock);
    return NULL;
}

void* mm_reallocate(void* ptr, size_t new_size) {
    if (ptr == NULL)
        return mm_allocate(new_size);

    if (new_size == 0) {
        mm_free(ptr);
        return NULL;
    }

    spinlock_lock(&memory_lock);

    mm_header_t* block = (mm_header_t*)((uint64_t)ptr - sizeof(mm_header_t));
    size_t old_size = block->size;

    // --- Case 1: shrinking the block ---
    if (new_size <= old_size) {
        size_t remaining = old_size - new_size;
        if (remaining > sizeof(mm_header_t)) {
            mm_header_t* new_block = (mm_header_t*)((char*)block + sizeof(mm_header_t) + new_size);
            new_block->size = remaining - sizeof(mm_header_t);
            new_block->free = 1;
            new_block->pNext = block->pNext;
            block->size = new_size;
            block->pNext = new_block;
        }

        spinlock_unlock(&memory_lock);
        return ptr;
    }

    // --- Case 2: try to expand in place ---
    if (block->pNext && block->pNext->free &&
        block->size + sizeof(mm_header_t) + block->pNext->size >= new_size) {

        // Merge with next
        block->size += sizeof(mm_header_t) + block->pNext->size;
        block->pNext = block->pNext->pNext;

        // Split if still large enough
        size_t remaining = block->size - new_size;
        if (remaining > sizeof(mm_header_t)) {
            mm_header_t* new_block = (mm_header_t*)((char*)block + sizeof(mm_header_t) + new_size);
            new_block->size = remaining - sizeof(mm_header_t);
            new_block->free = 1;
            new_block->pNext = block->pNext;
            block->size = new_size;
            block->pNext = new_block;
        }

        spinlock_unlock(&memory_lock);
        return ptr;
    }

    // --- Case 3: need to allocate new block ---
    spinlock_unlock(&memory_lock);
    void* new_ptr = mm_allocate(new_size);
    if (!new_ptr)
        return NULL;

    // Copy old data
    uint8_t* dst = (uint8_t*)new_ptr;
    uint8_t* src = (uint8_t*)ptr;
    size_t copy_size = (old_size < new_size) ? old_size : new_size;
    for (size_t i = 0; i < copy_size; i++)
        dst[i] = src[i];

    mm_free(ptr);
    return new_ptr;
}

void mm_free(void* ptr) {
    if(ptr == 0)
         return;
    spinlock_lock(&memory_lock);

    mm_header_t* block = (mm_header_t*)((uint64_t)ptr - sizeof(mm_header_t)); 
    block->free = 1;
    if (block->pNext && block->pNext->free) {

        block->size += block->pNext->size + sizeof(mm_header_t);
        block->pNext = block->pNext->pNext;
    }

    spinlock_unlock(&memory_lock);
}