// SPDX-License-Identifier: MIT
// Copyright (c) 2025 Water bottle

#include "pic.h"
#include "../../port.h"

#define MASTER_PIC_BASE		0x20		// IO base address for master PIC
#define SLAVE_PIC_BASE		0xA0		// IO base address for slave PIC

#define MASTER_PIC_COMMAND	MASTER_PIC_BASE
#define MASTER_PIC_DATA	    (MASTER_PIC_BASE+1)

#define SLAVE_PIC_COMMAND	SLAVE_PIC_BASE
#define SLAVE_PIC_DATA	    (SLAVE_PIC_BASE+1)

#define PIC_EOI 0x20	

#define ICW1_ICW4	   0x01	// Indicates that ICW4 will be present
#define ICW1_SINGLE	   0x02	// Single (cascade) mode
#define ICW1_INTERVAL4 0x04 // Call address interval 4 (8)
#define ICW1_LEVEL	   0x08	// Level triggered (edge) mode
#define ICW1_INIT	   0x10	// Initialization - required!

#define ICW4_8086	    0x01 // 8086/88 (MCS-80/85) mode
#define ICW4_AUTO	    0x02 // Auto (normal) EOI
#define ICW4_BUF_SLAVE	0x08 // Buffered mode/slave
#define ICW4_BUF_MASTER	0x0C // Buffered mode/master
#define ICW4_SFNM	    0x10 // Special fully nested (not)

void pic_remap_and_disable(uint8_t offset1, uint8_t offset2) {
	outb(MASTER_PIC_COMMAND, ICW1_INIT | ICW1_ICW4);  // starts the initialization sequence (in cascade mode)
	io_wait();
	outb(SLAVE_PIC_COMMAND, ICW1_INIT | ICW1_ICW4);
	io_wait();
	outb(MASTER_PIC_DATA, offset1);   // ICW2: Master PIC vector offset
	io_wait();
	outb(SLAVE_PIC_DATA, offset2);    // ICW2: Slave PIC vector offset
	io_wait();
	outb(MASTER_PIC_DATA, 4);         // ICW3: tell Master PIC that there is a slave PIC at IRQ2 (0000 0100)
	io_wait();
	outb(SLAVE_PIC_DATA, 2);          // ICW3: tell Slave PIC its cascade identity (0000 0010)
	io_wait();
	
	outb(MASTER_PIC_DATA, ICW4_8086); // ICW4: have the PICs use 8086 mode (and not 8080 mode)
	io_wait();
	outb(SLAVE_PIC_DATA, ICW4_8086);
	io_wait();

    // we use apic only
	outb(MASTER_PIC_DATA, 0xff);
	outb(SLAVE_PIC_DATA,  0xff);
}
