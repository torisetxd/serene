// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle


#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "serene_platform.h"
#include "arch/limine_requests.h"
#include "arch/x86_64/hardware/ps2/ps2kbd.h"
#include "fs/fs.h"
#include "fs/initramfs.h"
#include "clib/tiny_printf.h"

void kmain(void) {
    limine_init();    
    platform_spin_sub_cores();

    platform_init();

    void* buffer = platform_get_initramfs();
    if(!buffer) {
        platform_kpanic("Platform doesn't have an initrd.cpio");
    }

    fs_driver_t* initramfs_driver = driver_initramfs_entry(buffer);
    __temp__fs_set_active_driver(initramfs_driver);

    dir_entry_t* entries = NULL;
    size_t count = 0;
    if (fs_listdir("/", &entries, &count) == STATUS_SUCCESS) {
        printf("Root directory entries (%llu):\n", count);
        for (size_t i = 0; i < count; i++) {
            printf("  %s (mode=%o size=%llu)\n", entries[i].filename, entries[i].mode, entries[i].size);
            platform_free((void*)entries[i].filename);
        }
        platform_free(entries);
    } else {
        printf("Failed to list directory\n");
    }

    fd_t fd = fs_open("symlinked", FS_MODE_READONLY);
    if (fd >= 0) {
        char tmp[128] = {0};
        int read = fs_read(fd, tmp, sizeof(tmp) - 1);
        if (read > 0)
            printf("Read %d bytes:\n%s\n", read, tmp);
        fs_close(fd);
    } else {
        printf("File not found or error: 0x%x\n", fd);
    }

    fd = fs_open("symlinked", FS_MODE_NOSYMLINK_FOLLOW);
    if (fd >= 0) {
        char tmp[128] = {0};
        int read = fs_read(fd, tmp, sizeof(tmp) - 1);
        if (read > 0)
            printf("Read %d bytes:\n%s\n", read, tmp);
        fs_close(fd);
    } else {
        printf("File not found or error: 0x%x\n", fd);
    }


    while(1) {
        // __builtin_ia32_pause();
        __asm__("hlt");
    }
}
