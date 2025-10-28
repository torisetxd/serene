// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "fs.h"

// TODO: Mount points
#define MAX_FILE_DESCRIPTORS 1024
file_t* open_file_descriptors[MAX_FILE_DESCRIPTORS] = { NULL };
fs_driver_t* initramfs_driver;

void __temp__fs_set_active_driver(fs_driver_t* driver) {
    initramfs_driver = driver;
}

fd_t fs_open(const char* path, mode_t mode) {
    file_t* file;
    status_t status = initramfs_driver->open(initramfs_driver, path, mode, &file);
    if (status != STATUS_SUCCESS)
        return status;

    for (size_t i = 0; i < MAX_FILE_DESCRIPTORS; i++) {
        if (open_file_descriptors[i] == NULL) {
            open_file_descriptors[i] = file;
            return (fd_t)i;
        }
    }
    return STATUS_REACHED_MAX_FILE_DESCRIPTORS;
}

void fs_close(fd_t fd) {
    if (fd < 0 || fd >= MAX_FILE_DESCRIPTORS)
        return;

    file_t* file = open_file_descriptors[fd];
    if (!file)
        return;

    fs_driver_t* driver = file->active_driver;
    driver->close(driver, file);
    open_file_descriptors[fd] = NULL;
}

status_t fs_listdir(const char* path, dir_entry_t** buffer, size_t* count) {
    if (!initramfs_driver)
        return STATUS_OPERATION_NOT_SUPPORTED;
    return initramfs_driver->listdir(initramfs_driver, path, buffer, count);
}

status_t fs_resolve_symlink(const char* path, const char* buffer, size_t size, int depth) {
    fd_t fd = fs_open(path, FS_MODE_READONLY | FS_MODE_NOSYMLINK_FOLLOW);
    if (fd < 0) {
        // fd is a status
        return fd;
    }

    // grab the file from the open file descriptors directly
    // the api does not support getting a file_t from the descriptor list
    file_t* file = open_file_descriptors[fd];
    if (!file)
        return STATUS_INVALID_FILE_DESCRIPTOR;

    fs_driver_t* driver = file->active_driver;
    fs_close(fd);
    return driver->resolve_symlink(driver, path, buffer, size, depth);
}

status_t fs_read(fd_t fd, char* buffer, size_t size) {
    if (fd < 0 || fd >= MAX_FILE_DESCRIPTORS)
        return STATUS_INVALID_FILE_DESCRIPTOR;

    file_t* file = open_file_descriptors[fd];
    if (!file)
        return STATUS_INVALID_FILE_DESCRIPTOR;

    fs_driver_t* driver = file->active_driver;
    return driver->read(driver, file, buffer, size);
}

status_t fs_write(fd_t fd, char* buffer, size_t size) {
    if (fd < 0 || fd >= MAX_FILE_DESCRIPTORS)
        return STATUS_INVALID_FILE_DESCRIPTOR;

    file_t* file = open_file_descriptors[fd];
    if (!file)
        return STATUS_INVALID_FILE_DESCRIPTOR;

    if((file->fd_access & 0b00000011) == FS_MODE_READONLY) {
        return STATUS_READ_ONLY_FILE;
    }
    fs_driver_t* driver = file->active_driver;
    return driver->write(driver, file, buffer, size);
}
