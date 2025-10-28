// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include "limine.h"

void limine_init();


struct limine_framebuffer* get_framebuffer();
struct limine_mp_response* get_multicore_response();
struct limine_memmap_response* get_memmap_response();
struct limine_hhdm_response* get_hhdm_response();
struct limine_rsdp_response* get_rsdp_response();
struct limine_executable_file_response* get_kernel_executable();
struct limine_executable_address_response* get_kernel_virtual_response();
struct limine_module_response* get_module_response();

void* resolve_hhdm_virt(uintptr_t ptr);
uintptr_t resolve_hhdm_phys(uintptr_t ptr);

