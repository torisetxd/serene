// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#undef __x86_64__
#undef __aarch64__
#define __aarch64__ 1

#include <stdint.h>
#include "serene_platform.h"
#include "arch/limine_requests.h"
#include "limine.h"

const char* platform_get_name() {
    return "aarch64";
}

void platform_catch_fire() {
    for(;;) {
        asm ("wfi");
    }
}

uint32_t platform_get_current_core_id(void) {
    uint64_t mpidr;
    asm volatile ("mrs %0, mpidr_el1" : "=r"(mpidr));
    // Bits [7:0] = Aff0 (core), [15:8] = Aff1 (cluster), [23:16] = Aff2, etc.
    return (uint32_t)(mpidr & 0xFF); // Aff0: core within cluster
}

void platform_debug_putc(char c) {}
void platform_debug_puts(const char* s) {}

void platform_spin_sub_cores() {
    if(get_multicore_response()->bsp_mpidr == platform_get_current_core_id()) {
        return;
    }

    platform_debug_puts("A Core will spin\n");
    while(1) {  
        
    }
}

void platform_init() {
    platform_debug_puts("BSP Core init\n");

    for (uint64_t i = 0; i < get_multicore_response()->cpu_count; i++) {
        struct limine_mp_info* cpu = get_multicore_response()->cpus[i];
        if (cpu->mpidr == get_multicore_response()->bsp_mpidr)
            continue; // skip BSP
        cpu->goto_address = platform_spin_sub_cores;
    }
}

void platform_pause() {
    __asm__ volatile ("yield");
}

void* platform_get_initramfs() {
    struct limine_module_request* request = get_module_request();
    for(size_t i = 0; i < request->response->module_count; i++) {
        if(strcmp(request->response->modules[i], "boot/initrd-aarch64.cpio") == 0) {
            return request->response->modules[i]->address;
        }
    }
    return NULL;
}