// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once

#include <stdint.h>
#include <stddef.h>

void mm_init();

void* mm_allocate(size_t size);
void* mm_reallocate(void* ptr, size_t new_size);
void mm_free(void* ptr);