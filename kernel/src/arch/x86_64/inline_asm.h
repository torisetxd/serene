// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

static inline uint64_t __read_cr2(void) {
    uint64_t value;
    __asm__ volatile ("mov %%cr2, %0" : "=r"(value));
    return value;
}

static inline uintptr_t read_cr3(void) {
    uintptr_t value;
    __asm__ volatile ("mov %%cr3, %0" : "=r" (value));
    return value;
}

static inline void write_cr3(uintptr_t value) {
    __asm__ volatile ("mov %0, %%cr3" :: "r" (value) : "memory");
}

inline uint64_t __rdmsr(uint32_t msr) {
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

inline void __wrmsr(uint32_t msr, uint64_t value) {
    uint32_t lo = (uint32_t)(value & 0xFFFFFFFF);
    uint32_t hi = (uint32_t)(value >> 32);
    __asm__ volatile ("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
}

#define ALIGN_UP(x, align)   ((((uintptr_t)(x)) + ((align) - 1)) & ~((uintptr_t)((align) - 1)))
#define ALIGN_DOWN(x, align) (((uintptr_t)(x)) & ~((uintptr_t)((align) - 1)))

#define __cpuid(__leaf, __eax, __ebx, __ecx, __edx) \
    __asm("  xchgq  %%rbx,%q1\n" \
          "  cpuid\n" \
          "  xchgq  %%rbx,%q1" \
        : "=a"(__eax), "=r" (__ebx), "=c"(__ecx), "=d"(__edx) \
        : "0"(__leaf))


