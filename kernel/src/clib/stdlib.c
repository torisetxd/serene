// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "stdlib.h"
#include <stddef.h>
#include <limits.h>

unsigned long long strtoull(const char *restrict str, char **restrict endptr, int base) {
    const char *s = str;
    unsigned long long acc = 0ULL;
    int neg = 0;
    int any = 0;
    unsigned long long cutoff;
    int cutlim;
    int digit;

    while (*s == ' ' || *s == '\f' || *s == '\n' || *s == '\r' || *s == '\t' || *s == '\v') {
        s++;
    }

    if (*s == '+') {
        s++;
    } else if (*s == '-') {
        neg = 1;
        s++;
    }

    if (base == 0) {
        if (*s == '0') {
            if (s[1] == 'x' || s[1] == 'X') {
                base = 16;
            } else {
                base = 8;
            }
        } else {
            base = 10;
        }
    } else if (base == 16) {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        }
    }

    if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        const char *t = s + 2;
        if ((*t >= '0' && *t <= '9') ||
            (*t >= 'a' && *t <= 'f') ||
            (*t >= 'A' && *t <= 'F')) {
            s = t;
        }
    }

    cutoff = ULLONG_MAX / (unsigned long long)base;
    cutlim = (int)(ULLONG_MAX % (unsigned long long)base);

    for ( ; *s != '\0'; s++ ) {
        unsigned char c = (unsigned char)*s;

        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'z') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'Z') {
            digit = c - 'A' + 10;
        } else {
            break;
        }

        if (digit >= base) {
            break;
        }

        if (acc > cutoff || (acc == cutoff && digit > cutlim)) {
            acc = ULLONG_MAX;
            any = 1;
            s++;
            for ( ; *s != '\0'; s++ ) {
                unsigned char cc = (unsigned char)*s;
                int dd;
                if (cc >= '0' && cc <= '9') dd = cc - '0';
                else if (cc >= 'a' && cc <= 'z') dd = cc - 'a' + 10;
                else if (cc >= 'A' && cc <= 'Z') dd = cc - 'A' + 10;
                else break;
                if (dd >= base) break;
            }
            if (endptr) {
                *endptr = (char *)s;
            }
            return neg ? (unsigned long long)(-acc) : acc;
        } else {
            acc = acc * (unsigned long long)base + (unsigned long long)digit;
            any = 1;
        }
    }

    if (!any) {
        if (endptr) {
            *endptr = (char *)str;
        }
        return 0ULL;
    }

    if (endptr) {
        *endptr = (char *)s;
    }

    if (neg) {
        acc = (unsigned long long)(- (long long) acc);
    }

    return acc;
}
