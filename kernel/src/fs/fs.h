// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "serene_platform.h"
#include "status.h"

#define FS_MODE_READONLY         0b00000000
#define FS_MODE_READWRITE        0b00000001
#define FS_MODE_NOSYMLINK_FOLLOW 0b00000010

typedef uint32_t mode_t;
typedef int32_t fd_t;

struct fs_driver;
struct file_t;
struct dir_entry_t;

typedef status_t (*fn_open)(struct fs_driver* driver, const char* path, mode_t mode, struct file_t** file_out);
typedef void (*fn_close)(struct fs_driver* driver, struct file_t* file);
typedef status_t (*fn_read)(struct fs_driver* driver, struct file_t* file, char* buffer, size_t size);
typedef status_t (*fn_write)(struct fs_driver* driver, struct file_t* file, const char* buffer, size_t size);
typedef status_t (*fn_listdir)(struct fs_driver* driver, const char* path, struct dir_entry_t** buffer, size_t* size);
typedef status_t (*fn_resolve_symlink)(struct fs_driver* driver, const char* path, const char* buffer, size_t size, int depth);
typedef void (*fn_exit)(struct fs_driver* driver);

typedef struct fs_driver {
    fn_open open;
    fn_close close;
    fn_read read;
    fn_write write;
    fn_resolve_symlink resolve_symlink;
    fn_listdir listdir;
    fn_exit exit;
    void* __internal_ptr;
} fs_driver_t;

typedef struct file_t {
    const char* path;
    fs_driver_t* active_driver;
    size_t size;
    uint32_t mode;
    mode_t fd_access;

    void* __internal_ptr;
} file_t;

typedef struct dir_entry_t {
    const char* filename;
    size_t size;
    uint32_t mode;
} dir_entry_t;

void __temp__fs_set_active_driver(fs_driver_t* driver);

fd_t fs_open(const char* path, mode_t mode);
void fs_close(fd_t fd);

status_t fs_listdir(const char* path, dir_entry_t** buffer, size_t* count);
status_t fs_resolve_symlink(const char* path, const char* buffer, size_t size, int depth);

status_t fs_read(fd_t fd, char* buffer, size_t size);
status_t fs_write(fd_t fd, char* buffer, size_t size);