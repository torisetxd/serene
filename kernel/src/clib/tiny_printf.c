// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdbool.h>
#include "clib/string.h"
#include "arch/spinlock.h"
#include "serene_platform.h"
#include "tiny_printf.h"

void copy_string(char* dst, size_t maxlen, const char* str, size_t length) {
    if(length != 0) {
        for(size_t i = 0; i < length; i++) {
            *dst++ = *str++;
        }
    } else {
        while(*str) {
            *dst++ = *str++;
        }
    }
    *dst = '\0';
}

void handle_hex_numbers(char* dst, size_t maxlen, uint64_t value, bool upper, int length) {
    char tmpstr[24];
    int i = 16;        

    tmpstr[i] = 0;
    do {
        int n = value & 0x0f;
        if(n > 9) {
            if(upper) {
                tmpstr[--i] = n + 0x37;
            } else {
                tmpstr[--i] = n + 0x57;
            }
        } else {
            tmpstr[--i] = n + 0x30;
        }
        value >>= 4;
    } while(value != 0 && i > 0);


    if (length > 0 && length <= 16) {
        while(i && i > 16 - length) {
            tmpstr[--i] = '0';
        }
    }

    copy_string(dst, maxlen, &tmpstr[i], 0);
}

void handle_decimal_numbers(char* dst, size_t maxlen, uint64_t value, bool is_signed, int length, int intlength) {
    char tmpstr[24];
    int i = 23;        

    int64_t signed_value = (int64_t)value;
    if(intlength == 0) {
        signed_value = (int32_t)value;
    }
    int sign = 0;
    if(is_signed == true && signed_value < 0) {
        value = -signed_value;
        sign++;
    }

    tmpstr[i] = 0;
    do {
        tmpstr[--i] = '0' + (value % 10);
        value /= 10;
    } while(value != 0 && i > 0);

    if(sign) {
        tmpstr[--i] = '-';
    }

    copy_string(dst, maxlen, &tmpstr[i], 0);
}

void handle_octal_numbers(char* dst, size_t maxlen, uint64_t value, int length, int intlength) {
    char tmpstr[24];
    int i = 23;

    tmpstr[i] = 0;
    do {
        tmpstr[--i] = '0' + (value & 7);
        value >>= 3;
    } while (value != 0 && i > 0);

    copy_string(dst, maxlen, &tmpstr[i], 0);
}

void handle_numbers(char* dst, size_t maxlen, char** __format, __builtin_va_list args, int length, int intlength) {
    const char* fmt = *__format;

    uint64_t unsigned_value;
    // int64_t signed_value;

    if(intlength == 0) {
        unsigned_value = (((uint64_t)__builtin_va_arg(args, uint32_t)) & 0x00000000ffffffff);
    } else {
        unsigned_value = __builtin_va_arg(args, uint64_t);
    }

    if(*fmt == 'x' || *fmt == 'p') {
        handle_hex_numbers(dst, maxlen, unsigned_value, false, length);
    }

    if(*fmt == 'X' || *fmt == 'P') {
        handle_hex_numbers(dst, maxlen, unsigned_value, true, length);
    }

    if(*fmt == 'd') {
        handle_decimal_numbers(dst, maxlen, unsigned_value, true, length, intlength);
    }

    if(*fmt == 'o' || *fmt == 'O') {
        handle_octal_numbers(dst, maxlen, unsigned_value, length, intlength);
    }

    if(*fmt == 'u') {
        handle_decimal_numbers(dst, maxlen, unsigned_value, false, length, intlength);
    }

    *__format = fmt;
}

void handle_format(char* dst, size_t maxlen, char** __format, __builtin_va_list args) {
    const char* fmt = *__format;
    fmt++;

    int length = 0;
    int intlength = 0;
    
    while (*fmt >= '0' && *fmt <= '9') {
        length *= 10;
        length += *fmt - '0';
        fmt++;
    }


    while (*fmt == 'l') {
        intlength++;
        fmt++;
    }

    switch(*fmt) {
        case 's': {
            const char* ptr = __builtin_va_arg(args, const char*);
            copy_string(dst, maxlen, ptr, length);
            break;
        }
        case 'c': {
            char c = __builtin_va_arg(args, int);
            *dst++ = c;
            break;
        }
        case 'o':
        case 'O':
            handle_numbers(dst, maxlen, &fmt, args, length, intlength);
            break;
        case 'u':
        case 'd':
        case 'x':
        case 'X':
            handle_numbers(dst, maxlen, &fmt, args, length, intlength);
            break;
        case 'p':
        case 'P':
            handle_numbers(dst, maxlen, &fmt, args, 16, 1);
            break;
            
        default: break;
    }

    fmt++;
    *__format = fmt;
}

int vsnprintf(char* dst, size_t maxlen, const char* __format, __builtin_va_list args) {
    char* orig = dst;
    char* fmt = (char*)__format;

    while(*fmt) {
        if(*fmt == '%') {
            handle_format(dst, maxlen, &fmt, args);
            while(*dst) dst++;
        } else {
            *dst++ = *fmt;
            fmt++;
        }
    }
    
    *dst = 0;
    return (int)(dst - orig);
}

int vprintf(const char* __format, __builtin_va_list args) {
    static spinlock_t spinlock = 0;
    spinlock_lock(&spinlock);

    char dst[1024 * 8];
    memset(dst, 0, 1024 * 8);

    int ret = vsnprintf(dst, 1024 * 8, __format, args);
    platform_debug_puts((char*)&dst);

    spinlock_unlock(&spinlock);
    return ret;
}

int printf(const char* __format, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, __format);
    int ret = vprintf(__format, args);
    __builtin_va_end(args);
    return ret;
}