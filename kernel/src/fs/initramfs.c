// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "initramfs.h"
#include "clib/string.h"
#include "clib/stdlib.h"

typedef struct {
    char c_magic[6];
    char c_ino[8];
    char c_mode[8];
    char c_uid[8];
    char c_gid[8];
    char c_nlink[8];
    char c_mtime[8];
    char c_filesize[8];
    char c_devmajor[8];
    char c_devminor[8];
    char c_rdevmajor[8];
    char c_rdevminor[8];
    char c_namesize[8];
    char c_check[8];
} __attribute__((packed)) cpio_newc_header_ascii_t;

typedef struct {
    uint32_t c_ino;
    uint32_t c_mode;
    uint32_t c_uid;
    uint32_t c_gid;
    uint32_t c_nlink;
    uint32_t c_mtime;
    uint32_t c_filesize;
    uint32_t c_devmajor;
    uint32_t c_devminor;
    uint32_t c_rdevmajor;
    uint32_t c_rdevminor;
    uint32_t c_namesize;
    uint32_t c_check;
    const char *filename;
    const void *filedata;
} cpio_newc_entry_t;

#define S_IFMT  0170000
#define S_IFREG 0100000
#define S_IFDIR 0040000
#define S_IFLNK 0120000

typedef struct initramfs_file_t {
    const void* data;
} initramfs_file_t;


// Helpers
static uint64_t parse_field(const char *field, size_t size) {
    char buf[17];
    memcpy(buf, field, size);
    buf[size] = '\0';
    return strtoull(buf, NULL, 16);
}

static size_t align4(size_t x) {
    return (x + 3) & ~3;
}

// =============================
// Initramfs driver
// =============================

static const cpio_newc_entry_t* cpio_find_entry(const uint8_t* archive, const char* path) {
    const uint8_t* p = archive;

    while (1) {
        const cpio_newc_header_ascii_t* hdr = (const cpio_newc_header_ascii_t*)p;
        if (memcmp(hdr->c_magic, "070701", 6) != 0)
            return NULL;

        uint32_t namesize = parse_field(hdr->c_namesize, 8);
        uint32_t filesize = parse_field(hdr->c_filesize, 8);
        uint32_t mode = parse_field(hdr->c_mode, 8);

        const char* name = (const char*)(p + sizeof(cpio_newc_header_ascii_t));
        const uint8_t* name_end = (const uint8_t*)align4((uintptr_t)(name + namesize));
        const void* filedata = name_end;
        const uint8_t* next_entry = (const uint8_t*)align4((uintptr_t)(filedata + filesize));

        if (strcmp(name, "TRAILER!!!") == 0)
            break;

        if (strcmp(name, path) == 0) {
            static cpio_newc_entry_t entry;
            entry.c_mode = mode;
            entry.c_filesize = filesize;
            entry.filename = name;
            entry.filedata = filedata;
            return &entry;
        }

        p = next_entry;
    }

    return NULL;
}

static status_t cpio_resolve_symlink(const uint8_t* archive, const char* path, char* buffer, size_t size, int depth) {
    if (depth == 0)
        return STATUS_OPERATION_NOT_SUPPORTED; // recursion limit reached

    const cpio_newc_entry_t* entry = cpio_find_entry(archive, path);
    if (!entry)
        return STATUS_NOT_FOUND;

    if ((entry->c_mode & S_IFMT) != S_IFLNK) {
        // Not a symlink, copy nothing
        return STATUS_OPERATION_NOT_SUPPORTED;
    }

    size_t link_len = entry->c_filesize;
    if (link_len >= size)
        link_len = size - 1;

    memcpy(buffer, entry->filedata, link_len);
    buffer[link_len] = '\0';

    if (depth > 0) {
        // Recursively resolve
        char next_buffer[256];
        strncpy(next_buffer, buffer, sizeof(next_buffer));
        next_buffer[sizeof(next_buffer)-1] = '\0';

        const cpio_newc_entry_t* next_entry = cpio_find_entry(archive, next_buffer);
        if (next_entry && (next_entry->c_mode & S_IFMT) == S_IFLNK) {
            if (depth != -1)
                depth--;
            return cpio_resolve_symlink(archive, next_buffer, buffer, size, depth);
        }
    }

    return STATUS_SUCCESS;
}

status_t driver_initramfs_open(fs_driver_t* driver, const char* path, mode_t mode, file_t** file_out) {
    const cpio_newc_entry_t* entry = cpio_find_entry((const uint8_t*)driver->__internal_ptr, path);
    if (!entry)
        return STATUS_NOT_FOUND;

    uint32_t mode_bits = entry->c_mode & S_IFMT;

    // If not NOSYMLINK_FOLLOW, automatically resolve symlink
    char resolved_path[256];
    if ((mode & FS_MODE_NOSYMLINK_FOLLOW) == 0 && mode_bits == S_IFLNK) {
        status_t res = cpio_resolve_symlink((const uint8_t*)driver->__internal_ptr, path, resolved_path, sizeof(resolved_path), -1);
        if (res != STATUS_SUCCESS)
            return res;
        entry = cpio_find_entry((const uint8_t*)driver->__internal_ptr, resolved_path);
        if (!entry)
            return STATUS_NOT_FOUND;
    }

    mode_bits = entry->c_mode & S_IFMT;

    if (mode_bits == S_IFDIR)
        return STATUS_OPERATION_NOT_SUPPORTED;

    initramfs_file_t* internal_file = platform_allocate(sizeof(initramfs_file_t));
    if (!internal_file)
        return STATUS_OPERATION_NOT_SUPPORTED;

    internal_file->data = entry->filedata;

    file_t* file = platform_allocate(sizeof(file_t));
    if (!file) {
        platform_free(internal_file);
        return STATUS_OPERATION_NOT_SUPPORTED;
    }

    file->path = ((mode & FS_MODE_NOSYMLINK_FOLLOW) == 0 && mode_bits == S_IFLNK) ? strdup(resolved_path) : path;
    file->active_driver = driver;
    file->size = entry->c_filesize;
    file->mode = entry->c_mode;
    file->fd_access = mode;
    file->__internal_ptr = internal_file;

    *file_out = file;
    return STATUS_SUCCESS;
}

void driver_initramfs_close(fs_driver_t* driver, file_t* file) {
    (void)driver;
    platform_free(file);
}

status_t driver_initramfs_read(fs_driver_t* driver, file_t* file, char* buffer, size_t size) {
    (void)driver;

    if ((file->mode & S_IFMT) == S_IFDIR)
        return STATUS_OPERATION_NOT_SUPPORTED;

    size_t to_read = (size < file->size) ? size : file->size;
    memcpy(buffer, ((initramfs_file_t*)file->__internal_ptr)->data, to_read);
    return (status_t)to_read;
}

status_t driver_initramfs_write(fs_driver_t* driver, file_t* file, const char* buffer, size_t size) {
    (void)driver;
    (void)file;
    (void)buffer;
    (void)size;
    return STATUS_OPERATION_NOT_SUPPORTED;
}


status_t driver_initramfs_listdir(fs_driver_t* driver, const char* path, dir_entry_t** buffer, size_t* count) {
    const uint8_t* archive = (const uint8_t*)driver->__internal_ptr;
    const uint8_t* p = archive;

    size_t capacity = 256;
    size_t found = 0;
    dir_entry_t* entries = platform_allocate(capacity * sizeof(dir_entry_t));
    if (!entries)
        return STATUS_OPERATION_NOT_SUPPORTED;

    int is_root = (strcmp(path, "/") == 0 || strcmp(path, "") == 0);

    while (1) {
        const cpio_newc_header_ascii_t* hdr = (const cpio_newc_header_ascii_t*)p;
        if (memcmp(hdr->c_magic, "070701", 6) != 0)
            break;

        uint32_t namesize = parse_field(hdr->c_namesize, 8);
        uint32_t filesize = parse_field(hdr->c_filesize, 8);
        uint32_t mode = parse_field(hdr->c_mode, 8);

        const char* name = (const char*)(p + sizeof(cpio_newc_header_ascii_t));
        const uint8_t* name_end = (const uint8_t*)align4((uintptr_t)(name + namesize));
        const uint8_t* next_entry = (const uint8_t*)align4((uintptr_t)(name_end + filesize));

        if (strcmp(name, "TRAILER!!!") == 0)
            break;

        // Skip leading slashes for normalization
        while (*name == '/')
            name++;

        // Skip entries outside the target directory
        if (!is_root) {
            size_t prefix_len = strlen(path);
            if (strncmp(name, path, prefix_len) != 0)
                goto next;
            if (name[prefix_len] != '/' && name[prefix_len] != '\0')
                goto next;
            name += prefix_len;
            if (*name == '/')
                name++;
        }

        // Ignore empty results (e.g. exact directory path)
        if (*name == '\0')
            goto next;

        // Extract first component before next '/'
        const char* slash = strchr(name, '/');
        size_t name_len = slash ? (size_t)(slash - name) : strlen(name);

        // Create temporary name copy
        char entry_name[256];
        memcpy(entry_name, name, name_len);
        entry_name[name_len] = '\0';

        // Check duplicates
        int duplicate = 0;
        for (size_t i = 0; i < found; i++) {
            if (strcmp(entries[i].filename, entry_name) == 0) {
                duplicate = 1;
                break;
            }
        }
        if (duplicate)
            goto next;

        // Grow list
        if (found >= capacity) {
            capacity *= 2;
            dir_entry_t* new_entries = platform_reallocate(entries, capacity * sizeof(dir_entry_t));
            if (!new_entries) {
                platform_free(entries);
                return STATUS_OPERATION_NOT_SUPPORTED;
            }
            entries = new_entries;
        }

        // Allocate and store entry
        entries[found].filename = strdup(entry_name);
        entries[found].mode = mode;
        entries[found].size = filesize;
        found++;

    next:
        p = next_entry;
    }

    *buffer = entries;
    *count = found;
    return STATUS_SUCCESS;
}

status_t driver_initramfs_resolve_symlink(fs_driver_t* driver, const char* path, const char* buffer, size_t size, int depth) {
    return cpio_resolve_symlink((const uint8_t*)driver->__internal_ptr, path, (char*)buffer, size, depth);
}

void driver_initramfs_exit(fs_driver_t* driver) {
    platform_free(driver->__internal_ptr);
    platform_free(driver);
}

fs_driver_t* driver_initramfs_entry(void* cpio_archive) {
    fs_driver_t* ptr = platform_allocate(sizeof(fs_driver_t));
    ptr->open = driver_initramfs_open;
    ptr->read = driver_initramfs_read;
    ptr->write = driver_initramfs_write;
    ptr->close = driver_initramfs_close;
    ptr->listdir = driver_initramfs_listdir;
    ptr->exit = driver_initramfs_exit;
    ptr->resolve_symlink = driver_initramfs_resolve_symlink;
    ptr->__internal_ptr = cpio_archive;
    return ptr;
}