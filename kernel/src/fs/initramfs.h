// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "status.h"
#include "fs.h"

fs_driver_t* driver_initramfs_entry(void* cpio_archive);