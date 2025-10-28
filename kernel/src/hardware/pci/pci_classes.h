#pragma once
#include <stdint.h>

static const char* get_pci_class_name(uint8_t class_code) {
    switch(class_code) {
        case 0x0: return "Unclassified";
        case 0x1: return "Mass Storage Controller";
        case 0x2: return "Network Controller";
        case 0x3: return "Display Controller";
        case 0x4: return "Multimedia Controller";
        case 0x5: return "Memory Controller";
        case 0x6: return "Bridge";
        case 0x7: return "Simple Communication Controller";
        case 0x8: return "Base System Peripheral";
        case 0x9: return "Input Device Controller";
        case 0xA: return "Docking Station";
        case 0xB: return "Processor";
        case 0xC: return "Serial Bus Controller";
        case 0xD: return "Wireless Controller";
        case 0xE: return "Intelligent Controller";
        case 0xF: return "Satellite Communication Controller";
        case 0x10: return "Encryption Controller";
        case 0x11: return "Signal Processing Controller";
        case 0x12: return "Processing Accelerator";
        case 0x13: return "Non-Essential Instrumentation";
        case 0x40: return "Co-Processor";
        default: return "Unknown Class";
    }
}

static const char* get_pci_subclass_name(uint8_t class_code, uint8_t subclass, uint8_t prog_if) {
    switch (class_code) {
        case 0x0:
            switch(subclass) {
                case 0x0: return "Non-VGA-Compatible Unclassified Device";
                case 0x1: return "VGA-Compatible Unclassified Device";
                default: return "Unknown Unclassified";
            }
            
        case 0x1:
            switch(subclass) {
                case 0x0: return "SCSI Bus Controller";
                case 0x1: return "IDE Controller";
                case 0x2: return "Floppy Disk Controller";
                case 0x3: return "IPI Bus Controller";
                case 0x4: return "RAID Controller";
                case 0x5: return "ATA Controller";
                case 0x6: return "Serial ATA Controller";
                case 0x80: return "Other Mass Storage Controller";
                default: return "Unknown Mass Storage Controller";
            }

        case 0x2:
            switch(subclass) {
                case 0x0: return "Ethernet Controller";
                case 0x1: return "Token Ring Controller";
                case 0x2: return "FDDI Controller";
                case 0x3: return "ATM Controller";
                case 0x4: return "ISDN Controller";
                case 0x5: return "WorldFip Controller";
                case 0x6: return "PICMG 2.14 Multi Computing Controller";
                case 0x7: return "Infiniband Controller";
                case 0x8: return "Fabric Controller";
                case 0x80: return "Other Network Controller";
                default: return "Unknown Network Controller";
            }

        case 0x3:
            switch(subclass) {
                case 0x0:
                    switch(prog_if) {
                        case 0x0: return "VGA Compatible Controller";
                        case 0x1: return "VGA 8514-Compatible Controller";
                    }
                case 0x1: return "XGA Controller";
                case 0x2: return "3D Controller (Not VGA-Compatible)";
                case 0x80: return "Other Display Controller";
                default: return "Unknown Display Controller";
            }

        case 0x4:
            switch(subclass) {
                case 0x0: return "Multimedia Video Controller";
                case 0x1: return "Multimedia Audio Controller";
                case 0x2: return "Computer Telephony Device";
                case 0x3: return "Audio Device";
                case 0x80: return "Other Multimedia Controller";
                default: return "Unknown Multimedia Controller";
            }

        case 0x5:
            switch(subclass) {
                case 0x0: return "RAM Controller";
                case 0x1: return "Flash Controller";
                case 0x80: return "Other Memory Controller";
                default: return "Unknown Memory Controller";
            }

        case 0x6:
            switch(subclass) {
                case 0x0: return "Host Bridge";
                case 0x1: return "ISA Bridge";
                case 0x2: return "EISA Bridge";
                case 0x3: return "MCA Bridge";
                case 0x4:
                    switch (prog_if) {
                        case 0x0: return "PCI-to-PCI Bridge (Normal)";
                        case 0x1: return "PCI-to-PCI Bridge (Subtractive)";
                    }
                case 0x5: return "PCMCIA Bridge";
                case 0x9:
                    switch (prog_if) {
                        case 0x40: return "PCI-to-PCI Bridge (Primary bus)";
                        case 0x80: return "Semi-Transparent, (Secondary bus)";
                    }
                case 0x0A: return "InfiniBand-to-PCI Host Bridge";
                case 0x80: return "Other Bridge";
                default: return "Unknown Bridge";
            }
        case 0x7:
            switch(subclass) {
                case 0x0: return "Serial Controller";
                case 0x1: return "Parallel Controller";
                case 0x2: return "Multiport Serial Controller";
                case 0x4: return "IEEE 488.1/2 (GPIB) Controller";
                case 0x5: return "Smart Card Controller";
                case 0x80: return "Other Simple Communication Controller";
                default: return "Unknown Simple Communication Controller";
            }

        case 0x8:
            switch(subclass) {
                case 0x0:
                    switch (prog_if) {
                        case 0x0: return "Generic 8259-Compatible Interrupt Controller";
                        case 0x1: return "ISA-Compatible Interrupt Controller";
                        case 0x2: return "EISA-Compatible Interrupt Controller";
                        case 0x10: return "I/O APIC Interrupt Controller";
                        case 0x20: return "I/O(x) APIC Interrupt Controller";
                    }
                case 0x01:
                    switch(prog_if) {
                        case 0x00: return "Generic 8237-Compatible DMA Controller";
                        case 0x01: return "ISA-Compatible DMA Controller";
                        case 0x02: return "EISA-Compatible DMA Controller";
                    }
                case 0x02:
                    switch(prog_if) {
                        case 0x00: return "Generic 8254-Compatible Timer";
                        case 0x01: return "ISA-Compatible Timer";
                        case 0x02: return "EISA-Compatible Timer";
                        case 0x03: return "HPET Timer";
                    }
                case 0x3:
                    switch(prog_if) {
                        case 0x0: return "RTC Controller (Generic)";
                        case 0x10: return "RTC Controller (ISA-Compatible)";
                    }
                case 0x4: return "PCI Hot-Plug Controller";
                case 0x5: return "SD Host controller";
                case 0x6: return "IOMMU";
                case 0x80: return "Other Base System Peripheral";
                default: return "Unknown Base System Peripheral";
            }
        case 0x9:
            switch(subclass) {
                case 0x0: return "Keyboard Controller";
                case 0x1: return "Digitizer Pen";
                case 0x2: return "Mouse Controller";
                case 0x3: return "Scanner Controller";
                case 0x4:
                    switch(prog_if) {
                        case 0x0: return "Gameport Controller (Generic)";
                        case 0x10: return "Gameport Controller (Extended)";
                    }
                case 0x80: return "Other Input Device Controller";
                default: return "Unknown Input Device Controller";
            }
        case 0xA:
            return "Generic Input Docking Station";
        case 0xC:             
            switch(subclass) {
                case 0x0: 
                    switch(prog_if) {
                        case 0x0: return "FireWire Controller (Generic)";
                        case 0x10: return "FireWire Controller (OHCI)";
                    }
                case 0x3:
                    switch(prog_if) {
                        case 0x0: return "USB UHCI Controller";
                        case 0x10: return "USB OHCI Controller";
                        case 0x20: return "USB EHCI (USB2) Controller";
                        case 0x30: return "USB XHCI (USB3) Controller";
                        case 0x80: return "USB Unspecified";
                        case 0xFE: return "USB Device (Not a host controller)";
                    }
                case 0x4: return "Fibre Channel";
                case 0x5: return "SMBus Controller";
                case 0x7:
                    switch(prog_if) {
                        case 0x0: return "IPMI SMIC";
                        case 0x1: return "IPMI Keyboard Controller Style";
                        case 0x2: return "IPMI Block Transfer";
                        case 0x8: return "IPMI SERCOS Interface (IEC 61491)";
                    }
                case 0x80: return "Other Serial Bus Controller";
                default: return "Unknown Serial Bus Controller";	
            }
        case 0xD:
            switch(subclass) {
                case 0x1: return "Consumer IR Controller";
                case 0x10: return "RF Controller";
                case 0x11: return "Bluetooth Controller";
                case 0x12: return "Broadband Controller";
                case 0x20: return "Ethernet Controller (802.1a)";
                case 0x21: return "Ethernet Controller (802.1b)";
                case 0x80: return "Other Wireless Controller";
                default: return "Unknown Wireless Controller";	
            }
        case 0x10:
            return "Encryption Controller";
        default: return "Reserved/Unassigned/Not Implemented";
    }
}

static const char* get_vendor_name(uint16_t vendor_id) {
    switch(vendor_id) {
        case 0x8086:
            return "Intel Corperation";
        case 0x1234:
            return "Hypervisor";
        case 0x1e0f:
            return "KIOXIA Corporation";
        case 0x10ec:
            return "Realtek Semiconductor Co., Ltd.";
        default:
            return "Unknown vendor";
    }
}

static const char* get_device_name(uint16_t vendor_id, uint16_t device_id) {

    return "Unknown device";
}