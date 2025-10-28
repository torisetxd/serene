// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "string.h"
#include "serene_platform.h"

// GCC and Clang reserve the right to generate calls to the following
// 4 functions even if they are not directly called.
// Implement them as the C specification mandates.
// DO NOT remove or rename these functions, or stuff will eventually break!
// They CAN be moved to a different .c file.

void* memcpy(void* restrict dest, const void* restrict src, size_t n) {
    uint8_t* restrict pdest = (uint8_t* restrict)dest;
    const uint8_t* restrict psrc = (const uint8_t* restrict)src;

    for (size_t i = 0; i < n; i++) {
        pdest[i] = psrc[i];
    }

    return dest;
}

void* memset(void* s, int c, size_t n) {
    uint8_t* p = (uint8_t* )s;

    for (size_t i = 0; i < n; i++) {
        p[i] = (uint8_t)c;
    }

    return s;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    if (n == 0)
        return 0;

    while (n-- > 0) {
        unsigned char c1 = (unsigned char)*s1++;
        unsigned char c2 = (unsigned char)*s2++;

        if (c1 != c2)
            return (int)c1 - (int)c2;

        if (c1 == '\0')
            break;
    }

    return 0;
}

void* memmove(void* dest, const void* src, size_t n) {
    uint8_t* pdest = (uint8_t* )dest;
    const uint8_t* psrc = (const uint8_t* )src;

    if (src > dest) {
        for (size_t i = 0; i < n; i++) {
            pdest[i] = psrc[i];
        }
    } else if (src < dest) {
        for (size_t i = n; i > 0; i--) {
            pdest[i-1] = psrc[i-1];
        }
    }

    return dest;
}

int memcmp(const void* s1, const void* s2, size_t n) {
    const uint8_t* p1 = (const uint8_t* )s1;
    const uint8_t* p2 = (const uint8_t* )s2;

    for (size_t i = 0; i < n; i++) {
        if (p1[i] != p2[i]) {
            return p1[i] < p2[i] ? -1 : 1;
        }
    }

    return 0;
}


int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) { s1++; s2++; }
    return (unsigned char)*s1 - (unsigned char)*s2;
}


size_t strlen(const char* s) {
    const char* p = s;
    while (*p) {
        p++;
    }
    return (size_t)(p - s);
}

char* strncpy(char* dst, const char* src, size_t n) {
    size_t i = 0;

    for (; i < n && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    
    for (; i < n; i++) {
        dst[i] = '\0';
    }

    return dst;
}

char* strchr(const char* s, int c) {
    unsigned char uc = (unsigned char)c;

    for (;;) {
        if ((unsigned char)*s == uc) {
            return (char* )s;
        }
        if (*s == '\0') {
            return NULL;
        }
        s++;
    }
}

char* strdup(const char* s) {
    size_t len = strlen(s);
    size_t total = len + 1; 

    void *mem = platform_allocate(total);
    if (mem == NULL) {
        return NULL;
    }
    
    char* dst = (char*)mem;
    for (size_t i = 0; i < total; i++) {
        dst[i] = s[i];
    }

    return dst;
}