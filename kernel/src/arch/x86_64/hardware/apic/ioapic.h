// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include <stdint.h>

// I/O APIC registers
#define IOAPIC_REG_ID           0x00
#define IOAPIC_REG_VER          0x01
#define IOAPIC_REG_ARBITRATION  0x02
#define IOAPIC_REG_REDTBL_BASE  0x10

// I/O APIC Redirection Entry flags
#define IOAPIC_DEST_SHIFT       56
#define IOAPIC_DEST_MASK        0xFF00000000000000
#define IOAPIC_MASKED           (1 << 16)
#define IOAPIC_TRIGGER_LEVEL    (1 << 15)
#define IOAPIC_REMOTE_IRR       (1 << 14)
#define IOAPIC_PIN_POLARITY     (1 << 13)
#define IOAPIC_DELIVERY_STATUS  (1 << 12)
#define IOAPIC_DEST_MODE_LOG    (1 << 11)
#define IOAPIC_DELIVERY_MODE    (0x700)
#define IOAPIC_VECTOR_MASK      0xFF

// Delivery modes
#define IOAPIC_DELIVERY_FIXED   0x000
#define IOAPIC_DELIVERY_LOWEST  0x100
#define IOAPIC_DELIVERY_SMI     0x200
#define IOAPIC_DELIVERY_NMI     0x400
#define IOAPIC_DELIVERY_INIT    0x500
#define IOAPIC_DELIVERY_EXTINT  0x700

// Initialize the I/O APIC
void ioapic_init(void);

// Map an IRQ to an interrupt vector
void ioapic_map_irq(uint8_t irq, uint8_t vector, uint8_t destination);