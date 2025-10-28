// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stdint.h>
#include "limine.h"
#include <stdbool.h>
#include "elf/elf.h"
#include "clib/tiny_printf.h"
#include "arch/spinlock.h"
#include "port.h"
#include "gdt/gdt.h"
#include "idt/idt.h"
#include "hardware/pic/pic.h"
#include "hardware/ps2/ps2kbd.h"
#include "memory/physical_allocator.h"
#include "firmware/acpi/acpi.h"
#include "hardware/pci/pci.h"
#include "arch/limine_requests.h"
#include "serene_platform.h"
#include "arch/x86_64/memory/paging.h"
#include "arch/x86_64/memory/mm.h"
#include "hardware/apic/apic.h"
#include "arch/x86_64/inline_asm.h"
#include "clib/string.h"

const char* platform_get_name() {
    return "x86_64";
}

void platform_catch_fire() {
    for(;;) {
        asm ("cli");
        // __builtin_ia32_pause();
        asm ("hlt");
    }
}

uint32_t platform_get_current_core_id() {
    uint32_t eax, ebx, ecx, edx;
    __cpuid(1, eax, ebx, ecx, edx);
    return (ebx >> 24) & 0xFF;
}

void platform_debug_putc(char c) {
    outb(0xE9, (uint8_t)c);
}

void platform_debug_puts(const char* s) {
    static spinlock_t spinlock = 0;
    spinlock_lock(&spinlock);

    while (*s)
        platform_debug_putc(*s++);

    spinlock_unlock(&spinlock);
}

bool should_sub_cores_spin = true;

void platform_spin_sub_cores() {
    if(get_multicore_response()->bsp_lapic_id == platform_get_current_core_id()) {
        return;
    }

    platform_debug_puts("A Core will spin\n");
    while(should_sub_cores_spin) {  
        // __builtin_ia32_pause();
    }

    gdt_init();
    idt_init();

    while(1) {  
        // __builtin_ia32_pause();
    }
}

void platform_init() {
    platform_debug_puts("BSP Core init\n");

    for (uint64_t i = 0; i < get_multicore_response()->cpu_count; i++) {
        struct limine_mp_info* cpu = get_multicore_response()->cpus[i];
        if (cpu->lapic_id == get_multicore_response()->bsp_lapic_id)
            continue; // skip BSP
        cpu->goto_address = platform_spin_sub_cores;
    }

    mm_phys_init(get_memmap_response());
    mm_init();
    paging_init();

    printf("so uh are we still alive?\n");

    gdt_init();
    idt_init();
    
    acpi_init((void*)(get_rsdp_response()->address));
    
    // This will also disable the PIC
    apic_init();

    pci_init();
    should_sub_cores_spin = false;

    ps2kbd_init();
}

void* platform_allocate_physical(size_t size) {
    return mm_phys_allocate(size);
}

void platform_free_physical(void* ptr) {
    return mm_phys_free(ptr);
}

void* platform_allocate(size_t size) {
    return mm_allocate(size);
}

void* platform_reallocate(void* ptr, size_t new_size) {
    return mm_reallocate(ptr, new_size);
}

void platform_free(void* ptr) {
    return mm_free(ptr);
}

__attribute__((noreturn)) void platform_kpanic(const char* message) {
    printf("=== Serene kernel panic ===\n");
    printf("%s\n\n", message);
    printf("todo: add more info\n");

    void **rbp;
    asm("movq %%rbp, %0" : "=r"(rbp));

    printf("Stack trace:\n");
    for (int i = 0; rbp && i < 32; i++) {
        void *rip = *(rbp + 1);
        printf("  [%p] <%s>\n", rip, resolve_symbol((uint64_t)rip));
        rbp = (void **)*rbp;
    }

    platform_catch_fire();
    __builtin_unreachable(); 
}

void platform_pause() {
    // __builtin_ia32_pause();
}

void* platform_get_initramfs() {
    struct limine_module_response* response = get_module_response();
    for(size_t i = 0; i < response->module_count; i++) {
        printf("module: %s\n", response->modules[i]->path);
        if(strcmp(response->modules[i]->path, "/boot/initrd-x86_64.cpio") == 0) {
            return response->modules[i]->address;
        }
    }
    return NULL;
}