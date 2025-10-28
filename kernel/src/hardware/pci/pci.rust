#include "arch/x86_64/port.h"
#include "serene_platform.h"
#include "pci.h"
#include "clib/tiny_printf.h"
#include "pci_classes.h"
#include <stdbool.h>

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_DATA_ADDRESS   0xCFC

uint32_t pci_make_address(uint8_t bus, uint8_t device, uint8_t func, uint8_t reg) {
    uint32_t address = 0;

    // enable bit
    address |= (uint32_t)(1u << 31);

    address |= (((uint32_t)bus) << 16);
    address |= (((uint32_t)device) << 11);
    address |= (((uint32_t)func) << 8);

    address |= (reg * 4);

    return address;
}

uint32_t pci_config_read_dword(uint8_t bus, uint8_t device, uint8_t func, uint8_t reg) {
    uint32_t address = pci_make_address(bus, device, func, reg);
    outl(PCI_CONFIG_ADDRESS, address);
    return inl(PCI_DATA_ADDRESS);
}

void pci_config_read(pci_device_t* device, uint8_t func) {
    pci_device_config_t* config = (pci_device_config_t*)platform_allocate(sizeof(pci_device_config_t));
    
    uint32_t reg1 = pci_config_read_dword(device->bus, device->device, func, 0);
    config->device_id       = (uint16_t)(reg1 >> 16);
    config->vendor_id       = (uint16_t)reg1;
    
    uint32_t reg2 = pci_config_read_dword(device->bus, device->device, func, 1);
    config->command         = (uint16_t)(reg2 >> 16);
    config->status          = (uint16_t)reg2;
    
    uint32_t reg3 = pci_config_read_dword(device->bus, device->device, func, 2);
    config->class_code      = (uint8_t)(reg3 >> 24);
    config->subclass        = (uint8_t)(reg3 >> 16);
    config->prog_if         = (uint8_t)(reg3 >> 8);
    config->revision_id     = (uint8_t)reg3;
    
    uint32_t reg4 = pci_config_read_dword(device->bus, device->device, func, 3);
    config->bist            = (uint8_t)(reg4 >> 24);
    config->header_type     = (uint8_t)(reg4 >> 16);
    config->latency_timer   = (uint8_t)(reg4 >> 8);
    config->cache_line_size = (uint8_t)reg4;

    device->functions[func] = config;
}


void pci_device_dump(pci_device_t* config) {
    printf("\n");
    printf("[PCI Device: %x.%x] number of functions: %d\n", config->bus, config->device, config->num_functions);
    printf("\n");

    for(size_t i = 0; i < config->num_functions; i++) {
        printf("[PCI Device: %x.%x.%d]: device_id: %x\n", config->bus, config->device, i, config->functions[i]->device_id);
        printf("[PCI Device: %x.%x.%d]: vendor_id: %x\n", config->bus, config->device, i, config->functions[i]->vendor_id);
        printf("[PCI Device: %x.%x.%d]: command: %x\n", config->bus, config->device, i, config->functions[i]->command);
        printf("[PCI Device: %x.%x.%d]: status: %x\n", config->bus, config->device, i, config->functions[i]->status);
        printf("[PCI Device: %x.%x.%d]: class_code: %x\n", config->bus, config->device, i, config->functions[i]->class_code);
        printf("[PCI Device: %x.%x.%d]: subclass: %x\n", config->bus, config->device, i, config->functions[i]->subclass);
        printf("[PCI Device: %x.%x.%d]: prog_if: %x\n", config->bus, config->device, i, config->functions[i]->prog_if);
        printf("[PCI Device: %x.%x.%d]: revision_id: %x\n", config->bus, config->device, i, config->functions[i]->revision_id);
        printf("[PCI Device: %x.%x.%d]: bist: %x\n", config->bus, config->device, i, config->functions[i]->bist);
        printf("[PCI Device: %x.%x.%d]: header_type: %x\n", config->bus, config->device, i, config->functions[i]->header_type);
        printf("[PCI Device: %x.%x.%d]: latency_timer: %x\n", config->bus, config->device, i, config->functions[i]->latency_timer);
        printf("[PCI Device: %x.%x.%d]: cache_line_size: %x\n", config->bus, config->device, i, config->functions[i]->cache_line_size);
        printf("\n");
    }
}

uint16_t num_pci_devices = 0;
pci_device_t* pci_devices[256 * 32];

void pci_check_bus(uint8_t bus);
bool pci_check_device(pci_device_t* device);
void pci_check_function(pci_device_t* device, uint8_t function);

void pci_check_bus(uint8_t bus) {
    uint8_t device;
    
    for (device = 0; device < 32; device++) {
        pci_device_t* pci_device = (pci_device_t*)platform_allocate(sizeof(pci_device_t));
        pci_device->bus = bus;
        pci_device->device = device;
        
        if(pci_check_device(pci_device)) {
            pci_devices[num_pci_devices++] = pci_device;
        } else {
            platform_free(pci_device);
        }
    }
}

bool pci_check_device(pci_device_t* device) {
    uint8_t function = 0;

    uint16_t vendor_id = (uint16_t)pci_config_read_dword(device->bus, device->device, function, 0);
    if (vendor_id == 0xFFFF) return false; // Device doesn't exist

    pci_config_read(device, function);
    device->num_functions++;
    
    pci_check_function(device, function);

    if((device->functions[function]->header_type & 0x80) != 0) {
        // It's a multi-function device, so check remaining functions
        for (function = 1; function < 8; function++) {
            // Likewise, check dword 0 for function presence.
            if (((uint16_t)pci_config_read_dword(device->bus, device->device, function, 0)) != 0xFFFF) {
                pci_config_read(device, function);
                device->num_functions++;
                
                pci_check_function(device, function);
            } else {
                device->num_functions = function;
                break;
            }
        }
    }

    return true;
}

void pci_check_function(pci_device_t* pci_device, uint8_t function) {
    pci_device_config_t* pci_function = pci_device->functions[function];
    if ((pci_function->class_code == 0x6) && (pci_function->subclass == 0x4)) {
        uint8_t secondary_bus = (uint8_t)(pci_config_read_dword(pci_device->bus, pci_device->device, function, 6) >> 8);
        pci_check_bus(secondary_bus);
    }
}

void pci_init() {
    uint8_t function;
    uint8_t bus;

    uint8_t headerType = (uint8_t)(pci_config_read_dword(0, 0, 0, 3) >> 16);
    if ((headerType & 0x80) == 0) {
        // Single PCI host controller
        pci_check_bus(0);
    } else {
        // Multiple PCI host controllers
        for (function = 0; function < 8; function++) {
            uint16_t vendor_id = (uint16_t)pci_config_read_dword(0, 0, function, 0);
            if (vendor_id == 0xffff) break;
            bus = function;
            pci_check_bus(bus);
        }
    }

    printf("[PCI]: Found %d devices\n", num_pci_devices);

#if __DEBUG == 1
    for(int i = 0; i < num_pci_devices; i++) {
        pci_device_dump(pci_devices[i]);
    }
#endif

    printf("[PCI]: Device overview\n");
    for(int i = 0; i < num_pci_devices; i++) {
        pci_device_t* pci_device = pci_devices[i];
        for(int j = 0; j < pci_devices[i]->num_functions; j++) {
            pci_device_config_t* pci_function = pci_device->functions[j];
            printf("[PCI]: %2x:%2x.%d %s: %s \"%s\" (%4x:%4x) (rev %2x)\n", pci_device->bus, pci_device->device, j, get_pci_subclass_name(pci_function->class_code, pci_function->subclass, pci_function->prog_if), get_vendor_name(pci_function->vendor_id), get_device_name(pci_function->vendor_id, pci_function->device_id), pci_function->vendor_id, pci_function->device_id, pci_function->revision_id);
        }
    }
    printf("\n");
}