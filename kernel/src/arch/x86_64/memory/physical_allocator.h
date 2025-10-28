// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stddef.h>
#include "limine.h"

void mm_phys_init(struct limine_memmap_response* memory_map);
void* mm_phys_allocate(size_t size);
void* mm_phys_allocate_id(size_t size, uint32_t id);
void mm_phys_free(void* ptr);