// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once

// MSR numbers
#define IA32_APIC_BASE_MSR        0x1B
#define IA32_X2APIC_BASE_MSR      0x800
#define IA32_PAT_MSR              0x277

// APIC Base MSR flags
#define APIC_BASE_BSP             (1 << 8)  // Is this the Bootstrap Processor?
#define APIC_BASE_ENABLE          (1 << 11) // Global enable/disable APIC
#define APIC_BASE_X2APIC          (1 << 10) // Enable x2APIC mode