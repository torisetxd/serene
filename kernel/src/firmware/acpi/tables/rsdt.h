// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#pragma once
#include "common.h"

typedef struct {
    char signature[8];
    uint8_t checksum;
    char oemid[6];
    uint8_t revision;
    uint32_t rsdt_address;
} __attribute__((packed)) acpi_rsdp_t;

typedef struct {
    acpi_sdt_header_t header;
    uint32_t sdt_array[];
} __attribute__((packed)) acpi_table_rsdt_t;


typedef struct {
    char signature[8];
    uint8_t checksum;
    char oemid[6];
    uint8_t revision;
    uint32_t _deprecated_rsdt_address;

    uint32_t length;
    uintptr_t xsdtAddress;
    uint8_t extendedChecksum;
    uint8_t reserved[3];
} __attribute__((packed)) acpi_xsdp_t;

typedef struct {
    acpi_sdt_header_t header;
    uintptr_t sdt_array[];
} __attribute__((packed)) acpi_table_xsdt_t;
