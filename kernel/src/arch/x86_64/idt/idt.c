// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle


#include <stddef.h>
#include <stdint.h>
#include "idt.h"
#include "serene_platform.h"
#include "clib/tiny_printf.h"
#include "arch/x86_64/hardware/pic/pic.h"
#include "arch/x86_64/hardware/apic/apic.h"
#include "arch/x86_64/hardware/ps2/ps2kbd.h"
#include "arch/x86_64/inline_asm.h"

typedef struct {
    uint16_t size;
    uint64_t address;
} __attribute__((packed)) idt_descriptor_t;

_Static_assert(sizeof(idt_descriptor_t) == 10, "idt_descriptor_t must be 10 bytes");

typedef struct {
    uint16_t base_low;
    
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    
    uint16_t base_mid;
    uint32_t base_high;           
    uint32_t zero;
} __attribute__((packed)) idt_entry_t;

_Static_assert(sizeof(idt_entry_t) == 16, "idt_entry_t must be 16 bytes");

static idt_descriptor_t idtr;

typedef struct {
    idt_entry_t entries[255];
} __attribute__((packed)) idt_t;

static idt_t idt;

extern void setIDT(idt_descriptor_t* new_idtr);
extern void reloadSegments(uint16_t code_segment, uint16_t data_segment);

extern void* isr_stub_table[256];  // defined in idt_stub_table.asm

void handle_apic(int vector, struct interrupt_frame* frame) {
    // Vector offset for APIC interrupts typically starts at 32 (0x20)
    printf("[isr_dispatch] APIC interrupt: Vector 0x%x\n", vector);

    // Handle specific APIC interrupts here
    switch(vector) {
        case 0x20: // Timer interrupt
            break;
        case 0x21: // Keyboard interrupt
            ps2kbd_on_interrupt();
            break;
        // Add more APIC interrupt handlers as needed
    }

    apic_send_eoi();
}

void isr_dispatch(int vector, int errorCode, struct interrupt_frame* frame) {
    // Check for APIC interrupts first (APIC is primary when enabled)
    if (vector >= 0x20) {
        handle_apic(vector, frame);
        return;
    }
    
    printf("[isr_dispatch] 0x%x (%d)\n", vector, errorCode);

    printf("    r15 = 0x%llx\n", frame->r15);
    printf("    r14 = 0x%llx\n", frame->r14);
    printf("    r13 = 0x%llx\n", frame->r13);
    printf("    r12 = 0x%llx\n", frame->r12);
    printf("    r11 = 0x%llx\n", frame->r11);
    printf("    r10 = 0x%llx\n", frame->r10);
    printf("    r9 = 0x%llx\n", frame->r9);
    printf("    r8 = 0x%llx\n", frame->r8);
    
    printf("    rdi = 0x%llx\n", frame->rdi);
    printf("    rsi = 0x%llx\n", frame->rsi);
    printf("    rbp = 0x%llx\n", frame->rbp);
    printf("    rbx = 0x%llx\n", frame->rbx);
    printf("    rdx = 0x%llx\n", frame->rdx);
    printf("    rcx = 0x%llx\n", frame->rcx);
    printf("    rax = 0x%llx\n", frame->rax);


    printf("    rip = 0x%llx\n", frame->rip);
    printf("    cs = 0x%llx\n", frame->cs);
    printf("    rflags = 0x%llx\n", frame->rflags);
    printf("    rsp = 0x%llx\n", frame->rsp);
    printf("    ss = 0x%llx\n", frame->ss);    

    if(vector < 0x20) {
        if(vector == 0x0e) {
            if (errorCode & 0b00000001) {
                printf("Page protection violation\n");
            }

            if (errorCode & 0b00000010) {
                printf("Write access\n");
            }

            if (errorCode & 0b00000100) {
                printf("User mode\n");
            }

            if (errorCode & 0b00001000) {
                printf("Resevered bit\n");
            }

            if (errorCode & 0b00010000) {
                printf("Instruction fetch\n");
            }

            printf("Caused at 0x%llx\n", __read_cr2());
            
            platform_kpanic("PAGE FAULT");
        }
        platform_kpanic("CPU Execption");
    }
}

void setIdtEntry(idt_t* idt, int vector, void (*isr)(), uint8_t type_attr) {
    uintptr_t isr_addr = (uintptr_t)isr;

    idt->entries[vector] = (idt_entry_t){
        .base_low = isr_addr & 0xFFFF,
        .base_mid = (isr_addr >> 16) & 0xFFFF,
        .selector = 0x08,
        .ist = 0,
        .type_attr = type_attr,
        .base_high = (isr_addr >> 32) & 0xFFFFFFFF
    };
}

void idt_init() {
    idtr.size = sizeof(idt_t) - 1;
    idtr.address = (uintptr_t)&idt;

    for (int i = 0; i < 255; ++i) {
        void (*handler)() = isr_stub_table[i];
        setIdtEntry(&idt, i, handler, 0x8E);    
    }

    setIDT(&idtr);
}