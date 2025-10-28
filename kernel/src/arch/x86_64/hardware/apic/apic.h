// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once

#include <stdbool.h>
#include <stdint.h>

// APIC registers (for memory-mapped access)
#define APIC_ID                  0x20
#define APIC_VERSION            0x30
#define APIC_TPR               0x80
#define APIC_APR               0x90
#define APIC_PPR               0xA0
#define APIC_EOI               0xB0
#define APIC_RRD               0xC0
#define APIC_LDR               0xD0
#define APIC_DFR               0xE0
#define APIC_SPURIOUS          0xF0
#define APIC_ISR               0x100
#define APIC_TMR              0x180
#define APIC_IRR              0x200
#define APIC_ERROR_STATUS     0x280
#define APIC_ICR_LOW          0x300
#define APIC_ICR_HIGH         0x310
#define APIC_LVT_TIMER        0x320
#define APIC_LVT_THERMAL      0x330
#define APIC_LVT_PERF         0x340
#define APIC_LVT_LINT0        0x350
#define APIC_LVT_LINT1        0x360
#define APIC_LVT_ERROR        0x370
#define APIC_TIMER_INIT_COUNT 0x380
#define APIC_TIMER_CUR_COUNT  0x390
#define APIC_TIMER_DIV        0x3E0

// Delivery Mode
#define APIC_DELMODE_FIXED    0x000
#define APIC_DELMODE_LOWEST   0x100
#define APIC_DELMODE_SMI      0x200
#define APIC_DELMODE_NMI      0x400
#define APIC_DELMODE_INIT     0x500
#define APIC_DELMODE_STARTUP  0x600
#define APIC_DELMODE_EXTINT   0x700

// Destination Mode
#define APIC_DESTMODE_PHYSICAL 0x000
#define APIC_DESTMODE_LOGICAL  0x800

// Delivery Status
#define APIC_STATUS_IDLE       0x000
#define APIC_STATUS_PENDING    0x1000

// Level
#define APIC_LEVEL_DEASSERT    0x0000
#define APIC_LEVEL_ASSERT      0x4000

// Trigger Mode
#define APIC_TRIGGER_EDGE      0x0000
#define APIC_TRIGGER_LEVEL     0x8000

// Mask
#define APIC_MASK_UNMASKED     0x0000
#define APIC_MASK_MASKED       0x10000

void apic_init(void);
bool apic_is_x2apic_supported(void);
void apic_send_eoi(void);
uint32_t apic_read(uint32_t reg);
void apic_write(uint32_t reg, uint32_t value);
uint32_t apic_get_id(void);
void apic_enable(void);
void apic_disable(void);