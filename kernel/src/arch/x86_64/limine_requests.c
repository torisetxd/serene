// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stddef.h>
#include "limine.h"
#include "arch/limine_requests.h"
#include "serene_platform.h"
#include "clib/tiny_printf.h"

__attribute__((used, section(".limine_requests")))
static volatile LIMINE_BASE_REVISION(4);


__attribute__((used, section(".limine_requests_start")))
static volatile LIMINE_REQUESTS_START_MARKER;


__attribute__((used, section(".limine_requests")))
static volatile struct limine_mp_request mp_request = {
    .id = LIMINE_MP_REQUEST,
    .revision = 0,
    .flags = LIMINE_MP_X2APIC
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request mem_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};


__attribute__((used, section(".limine_requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_file_request exec_file_request = {
    .id = LIMINE_EXECUTABLE_FILE_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_address_request address_request = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST,
    .revision = 0
};


__attribute__((used, section(".limine_requests")))
static volatile struct limine_internal_module initrd_module = {
    .string = "initrd",
    .path = "initrd-x86_64.cpio",
    .flags = LIMINE_INTERNAL_MODULE_REQUIRED
};

__attribute__((used, section(".limine_requests")))
static struct limine_internal_module *internal_module_ptrs[] = {
    &initrd_module
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_module_request module_request = {
    .id = LIMINE_MODULE_REQUEST,
    .revision = 1,
    .internal_module_count = 1,
    .internal_modules = internal_module_ptrs,
};


__attribute__((used, section(".limine_requests_end")))
static volatile LIMINE_REQUESTS_END_MARKER;

void limine_init() {
    if (framebuffer_request.response == NULL
     || framebuffer_request.response->framebuffer_count < 1) {
        platform_catch_fire();
    }

    if (mp_request.response == NULL) {
        platform_catch_fire();
    }
}

struct limine_framebuffer* get_framebuffer() {
    return framebuffer_request.response->framebuffers[0];
}

struct limine_mp_response* get_multicore_response() {
    return mp_request.response;
}

struct limine_memmap_response* get_memmap_response() {
    return mem_request.response;
}

struct limine_hhdm_response* get_hhdm_response() {
    return hhdm_request.response;
}

struct limine_rsdp_response* get_rsdp_response() {
    return rsdp_request.response;
}

struct limine_executable_file_response* get_kernel_executable() {
    return exec_file_request.response;
}

struct limine_executable_address_response* get_kernel_virtual_response() {
    return address_request.response;
}

struct limine_module_response* get_module_response() {
    return module_request.response;
}

void* resolve_hhdm_virt(uintptr_t ptr) {
    return (void*)(get_hhdm_response()->offset + ptr);
}

uintptr_t resolve_hhdm_phys(uintptr_t ptr) {
    return (uintptr_t)(ptr - (get_hhdm_response()->offset));
}

