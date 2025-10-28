// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stdint.h>

#define STATUS_SUCCESS                      0x00000000
#define STATUS_OPERATION_NOT_SUPPORTED      0x80000001
#define STATUS_REACHED_MAX_FILE_DESCRIPTORS 0x80000010
#define STATUS_INVALID_FILE_DESCRIPTOR      0x80000011
#define STATUS_READ_ONLY_FILE               0x80000021
#define STATUS_NOT_FOUND                    0x80000030

typedef int32_t status_t;