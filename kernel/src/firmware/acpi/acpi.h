#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

void acpi_init(void* rsdp_address);
void* acpi_table_get(uint32_t sig);