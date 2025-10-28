// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include <stddef.h>
#include <stdint.h>
#include "gdt.h"


// Useful sources VV
// https://osdev.wiki/wiki/Global_Descriptor_Table
// https://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-3a-part-1-manual.pdf#G8.651


typedef struct {
    uint16_t size;
    uint64_t address;
} __attribute__((packed)) gdt_descriptor_t;

_Static_assert(sizeof(gdt_descriptor_t) == 10, "gdt_descriptor_t must be 10 bytes");

typedef struct {
    uint16_t limit_low;
    
    uint16_t base_low;
    uint8_t base_mid;
    
    uint8_t accessByte;
    uint8_t flagsByte;

    uint8_t base_high;           
} __attribute__((packed)) gdt_segment_descriptor_t;

_Static_assert(sizeof(gdt_segment_descriptor_t) == 8, "gdt_segment_descriptor_t must be 8 bytes");

typedef struct {
    gdt_segment_descriptor_t nullEntry;
    gdt_segment_descriptor_t kernelCodeEntry;
    gdt_segment_descriptor_t kernelDataEntry;
} __attribute__((packed)) gdt_table_t;

_Static_assert(sizeof(gdt_table_t) == sizeof(gdt_segment_descriptor_t) * 3, "gdt_table_t must be sizeof(gdt_segment_descriptor_t) * entries");

static gdt_descriptor_t gdtr;
static gdt_table_t gdt;

extern void setGDT(gdt_descriptor_t* new_gdtr);
extern void reloadSegments(uint16_t code_segment, uint16_t data_segment);

#define FLAGS_BYTE_GRANULARITY 0b00000000
#define FLAGS_PAGE_GRANULARITY 0b10000000

#define FLAGS_16_BIT_SEGMENT   0b00000000
#define FLAGS_32_BIT_SEGMENT   0b01000000

#define FLAGS_LONG_MODE        0b00100000


#define ACCESS_PRESENT              0b10000000

#define ACCESS_KERNEL_MODE          0b00000000
#define ACCESS_USER_MODE            0b01100000

#define ACCESS_SYSTEM_DESCRIPTOR    0b00000000
#define ACCESS_CODE_DATA_DESCRIPTOR 0b00010000

#define ACCESS_EXECUTABLE           0b00001000

#define ACCESS_DIRECTION_UP         0b00000000
#define ACCESS_DIRECTION_DOWN       0b00000100

#define ACCESS_NON_CONFORMING       0b00000000
#define ACCESS_CONFORMING           0b00000100

#define ACCESS_READ_WRITE           0b00000010

#define ACCESS_CPU_ACCESSED         0b00000001

void gdt_init() {
    gdt.nullEntry = (gdt_segment_descriptor_t){0};

    // Kernel Code Segment (0x08)
    gdt.kernelCodeEntry = (gdt_segment_descriptor_t){
        .limit_low = 0xffff,
        .base_low = 0,
        .base_mid = 0,
        .accessByte = ACCESS_PRESENT | ACCESS_KERNEL_MODE | ACCESS_CODE_DATA_DESCRIPTOR | ACCESS_EXECUTABLE | ACCESS_READ_WRITE | ACCESS_CPU_ACCESSED,
        .flagsByte = FLAGS_PAGE_GRANULARITY | FLAGS_LONG_MODE | 0x0f,
        .base_high = 0
    };

    // Kernel Data Segment (0x10)
    gdt.kernelDataEntry = (gdt_segment_descriptor_t){
        .limit_low = 0xffff,
        .base_low = 0,
        .base_mid = 0,
        .accessByte = ACCESS_PRESENT | ACCESS_KERNEL_MODE | ACCESS_CODE_DATA_DESCRIPTOR | ACCESS_READ_WRITE | ACCESS_CPU_ACCESSED,
        .flagsByte = FLAGS_PAGE_GRANULARITY | FLAGS_LONG_MODE | 0x0f,
        .base_high = 0
    };

    gdtr.size = sizeof(gdt_table_t) - 1;
    gdtr.address = (uint64_t)&gdt;

    setGDT(&gdtr);
    reloadSegments(0x8, 0x10);
}