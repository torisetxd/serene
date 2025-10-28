// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "acpi.h"
#include "clib/tiny_printf.h"
#include "arch/limine_requests.h"
#include "serene_platform.h"
#include "tables/common.h"
#include "tables/rsdt.h"

#define ACPI_MAX_TABLES 64

typedef struct {
    uint32_t signature;
    void *ptr;
} acpi_entry_t;

typedef struct {
    acpi_entry_t entries[ACPI_MAX_TABLES];
    size_t count;
} acpi_table_map_t;

static acpi_table_map_t acpi_tables_map = { 0 };

uint8_t calculate_checksum(void* ptr, size_t size) {
    uint8_t* mem = (uint8_t*)ptr;
    uint8_t sum = 0;

    for(size_t i = 0; i < size; i++) {
        sum += mem[i];
    }

    return sum;
}

bool acpi_table_add(acpi_sdt_header_t* ptr) {
    if (!ptr) {
        printf("[acpi_table_add] invalid pointer\n");
        return false;
    }

    if(calculate_checksum(ptr, ptr->length) != 0) {
        printf("[acpi_table_add] bad checksum\n");
        return false;
    }

    // check for existing entry
    for (size_t i = 0; i < acpi_tables_map.count; i++) {
        if (acpi_tables_map.entries[i].signature == (uint32_t)ptr->signature) {
            acpi_tables_map.entries[i].ptr = ptr;
            return true;
        }
    }

    // check for capacity
    if (acpi_tables_map.count >= ACPI_MAX_TABLES) {
        platform_kpanic("[ACPI]: acpi table count in excess of ACPI_MAX_TABLES");
        return false;
    }

    // add new entry
    acpi_tables_map.entries[acpi_tables_map.count].signature = (uint32_t)ptr->signature;
    acpi_tables_map.entries[acpi_tables_map.count].ptr = ptr;
    acpi_tables_map.count++;

    return true;
}

void* acpi_table_get(uint32_t sig) {
    for (size_t i = 0; i < acpi_tables_map.count; i++) {
        if (acpi_tables_map.entries[i].signature == sig)
            return acpi_tables_map.entries[i].ptr;
    }
    return NULL;
}

void acpi_dump_table(acpi_sdt_header_t* header) {
#if __DEBUG == 1
    printf("\n");
    printf("[%4s] signature: %4s\n", header->signature, header->signature);
    printf("[%4s] length: 0x%x\n", header->signature, header->length);
    printf("[%4s] revision: 0x%x\n", header->signature, header->revision);
    printf("[%4s] checksum: 0x%x\n", header->signature, header->checksum);
    printf("[%4s] oem_id: %6s\n", header->signature, header->oem_id);
    printf("[%4s] oem_table_id: %8s\n", header->signature, header->oem_table_id);
    printf("[%4s] oem_revision: 0x%x\n", header->signature, header->oem_revision);
    printf("[%4s] creator_id: 0x%x\n", header->signature, header->creator_id);
    printf("[%4s] creator_revision: 0x%x\n", header->signature, header->creator_revision);
    printf("\n");
    printf("[%4s] ACPI Table will not be parsed futher\n", header->signature);
#endif
}

void find_tables_rsdt(acpi_table_rsdt_t* rsdt) {
    int entries = (rsdt->header.length - sizeof(acpi_sdt_header_t)) / 4;

    for (int i = 0; i < entries; i++) {
        acpi_sdt_header_t* header = (acpi_sdt_header_t*) rsdt->sdt_array[i];
        acpi_dump_table(header);
        if(acpi_table_add(header)) {
            printf("[%4s]: Added table\n", header->signature);
        } else {
            printf("[%4s]: Failed to add table?\n", header->signature);
        }
    }
}

void find_tables_xsdt(acpi_table_xsdt_t* xsdt) {
    int entries = (xsdt->header.length - sizeof(acpi_sdt_header_t)) / 8;

    for (int i = 0; i < entries; i++) {
        acpi_sdt_header_t* header = (acpi_sdt_header_t*)resolve_hhdm_virt(xsdt->sdt_array[i]);
        acpi_dump_table(header);
        if(acpi_table_add(header)) {
            printf("[%4s]: Added table\n", header->signature);
        } else {
            printf("[%4s]: Failed to add table?\n", header->signature);
        }
    }
}

void acpi_init(void* rsdp_address) {
    acpi_rsdp_t* rsdp = rsdp_address;
    
#if __DEBUG == 1
    printf("[ACPI (RSDP)] rsdp_address: 0x%llx\n", rsdp_address);

    printf("[ACPI (RSDP)] signature: %8s\n", rsdp->signature);
    printf("[ACPI (RSDP)] checksum: 0x%x\n", rsdp->checksum);
    printf("[ACPI (RSDP)] oemid: %6s\n", rsdp->oemid);
    printf("[ACPI (RSDP)] revision: 0x%x\n", rsdp->revision);
    printf("[ACPI (RSDP)] rsdt_address: 0x%x\n", rsdp->rsdt_address);
#endif

    if(rsdp->revision == 2) {
        acpi_xsdp_t* xsdp = rsdp_address;
#if __DEBUG == 1
        printf("[ACPI (XSDP)] length: 0x%x\n", xsdp->length);
        printf("[ACPI (XSDP)] xsdtAddress: 0x%llx\n", xsdp->xsdtAddress);
        printf("[ACPI (XSDP)] extendedChecksum: 0x%x\n", xsdp->extendedChecksum);
#endif

        if(calculate_checksum(xsdp, sizeof(acpi_xsdp_t)) != 0) {
            platform_kpanic("[ACPI]: XSDP Checksum is invalid??");
        } else {
            printf("[ACPI]: XSDP Checksum valid\n");
        }

        find_tables_xsdt((acpi_table_xsdt_t*)resolve_hhdm_virt(xsdp->xsdtAddress));
    } else {
        if(calculate_checksum(rsdp, sizeof(acpi_rsdp_t)) != 0) {
            platform_kpanic("[ACPI]: RSDP Checksum is invalid??");
        } else {
            printf("[ACPI]: RSDP Checksum valid\n");
        }

        find_tables_rsdt((acpi_table_rsdt_t*)(rsdp->rsdt_address));
    }
}
