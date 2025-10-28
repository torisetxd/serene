// SPDX-License-Identifier: MIT
/*
 * kernel/main.c - Kernel entry point
 // Copyright (c) 2025 Water bottle
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "serene_platform.h"
#include "psf/psf.h"
#include "arch/limine_requests.h"
#include "arch/x86_64/hardware/ps2/ps2kbd.h"


void kmain(void) {
    limine_init();    
    platform_spin_sub_cores();

    platform_init();
    
    while(1) {
        // __builtin_ia32_pause();
        __asm__("hlt");
    }
}
