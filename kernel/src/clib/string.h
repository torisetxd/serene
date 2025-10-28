// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// GCC and Clang reserve the right to generate calls to the following
// 4 functions even if they are not directly called.
// Implement them as the C specification mandates.
// DO NOT remove or rename these functions, or stuff will eventually break!
// They CAN be moved to a different .c file.

void* memcpy(void* restrict dest, const void* restrict src, size_t n);
void* memset(void* s, int c, size_t n);
void* memmove(void* dest, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
size_t strlen(const char* s);
char* strncpy(char* dst, const char* src, size_t n);
char* strchr(const char* s, int c);
char* strdup(const char* s);