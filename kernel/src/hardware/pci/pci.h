#pragma once

#include <stdint.h>

typedef struct {
    // Register 0
    uint16_t device_id;
    uint16_t vendor_id;

    // Register 1
    uint16_t command;
    uint16_t status;

    // Register 2
    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;
    uint8_t revision_id;
    
    // Register 3
    uint8_t bist;
    uint8_t header_type;
    uint8_t latency_timer;
    uint8_t cache_line_size;
} pci_device_config_t;

typedef struct {
    uint8_t bus;
    uint8_t device;
    
    uint8_t num_functions;
    pci_device_config_t* functions[8];
} pci_device_t;

void pci_init();