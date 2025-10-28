// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

int printf(const char* __format, ...);
int vprintf(const char* __format, __builtin_va_list args);
int vsnprintf(char* dst, size_t maxlen, const char* fmt, __builtin_va_list args);