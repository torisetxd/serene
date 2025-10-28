// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle


#pragma once
#include <stddef.h>
#include <stdint.h>

const char* platform_get_name();
void platform_catch_fire();

void platform_debug_putc(char c);
void platform_debug_puts(const char* s);

void platform_spin_sub_cores();

void platform_init();

uint32_t platform_get_current_core_id();

void* platform_allocate(size_t size);
void* platform_reallocate(void* ptr, size_t new_size);
void platform_free(void* ptr);

void* platform_allocate_physical(size_t size);
void platform_free_physical(void* ptr);

void platform_kpanic(const char* message);
void platform_pause();

void* platform_get_initramfs();