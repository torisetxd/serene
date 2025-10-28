#include "../../port.h"
#include "clib/tiny_printf.h"
#include <stdbool.h>

#define COMMAND_PORT 0x64
#define DATA_PORT 0x60

#define PS2_CMD_SET_LEDS 0xED
#define PS2_CMD_ENABLE_SCANNING 0xF4
#define PS2_CMD_SET_SCANCODE_SET 0xF0
#define PS2_SCANCODE_SET_2 0x02

int ps2kbd_data_available() {
    return inb(COMMAND_PORT) & 1;
}

static void ps2kbd_wait_write() {
    while ((inb(COMMAND_PORT) & 2) != 0) {}
}

static void ps2kbd_wait_read() {
    while ((inb(COMMAND_PORT) & 1) == 0) {}
}

static void ps2kbd_send_cmd(uint8_t cmd) {
    ps2kbd_wait_write();
    outb(DATA_PORT, cmd);
}

void ps2kbd_init() {
    // Clear input buffer
    while(ps2kbd_data_available()) {
        inb(DATA_PORT);
    }

    // This code should work but doesn't
    // // Disable both ports
    // outb(COMMAND_PORT, 0xAD); // Disable first PS/2 port
    // outb(COMMAND_PORT, 0xA7); // Disable second PS/2 port
    
    // // Flush output buffer
    // while(ps2kbd_data_available()) {
    //     inb(DATA_PORT);
    // }

    // // Configure PS/2 controller
    // outb(COMMAND_PORT, 0x20); // Read configuration byte
    // ps2kbd_wait_read();
    // uint8_t config = inb(DATA_PORT);
    // config |= 0x01;  // Enable first PS/2 port interrupt
    // config &= ~0x20; // Enable first PS/2 port translation
    // outb(COMMAND_PORT, 0x60); // Write configuration byte
    // ps2kbd_wait_write();
    // outb(DATA_PORT, config);
    
    // // Re-enable first PS/2 port
    // outb(COMMAND_PORT, 0xAE);
    
    // // Initialize keyboard
    // ps2kbd_wait_write();
    // outb(DATA_PORT, 0xFF);  // Reset keyboard
    // ps2kbd_wait_read();
    // if(inb(DATA_PORT) != 0xFA) {
    //     printf("[PS/2] Keyboard reset failed\n");
    //     return;
    // }
    
    // // Disable scanning
    // ps2kbd_send_cmd(0xF5);
    // ps2kbd_wait_read();
    // inb(DATA_PORT); // Read ACK
    
    // // Set scancode set 2
    // ps2kbd_send_cmd(PS2_CMD_SET_SCANCODE_SET);
    // ps2kbd_wait_read();
    // inb(DATA_PORT); // Read ACK
    
    // ps2kbd_send_cmd(PS2_SCANCODE_SET_2);
    // ps2kbd_wait_read();
    // inb(DATA_PORT); // Read ACK
    
    // // Enable scanning
    // ps2kbd_send_cmd(PS2_CMD_ENABLE_SCANNING);
    // ps2kbd_wait_read();
    // inb(DATA_PORT); // Read ACK
}

static bool shift_pressed = false;

static char scancode_to_ascii(uint8_t scancode) {
    static const char ascii_table[] = {
        0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
        '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
        0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
        0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
        '*', 0, ' '
    };

    static const char upper_ascii_table[] = {
        0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
        '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '[', ']', '\n',
        0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
        0, '\\', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
        '*', 0, ' '
    };
    
    if (scancode < sizeof(ascii_table)) {
        if(shift_pressed) {
            return upper_ascii_table[scancode];
        }
        return ascii_table[scancode];
    }
    return 0;
}

#define SCANCODE_CTRL 0x1D
#define SCANCODE_CTRL_RELEASE 0x9D

#define SCANCODE_SHIFT 0x2A
#define SCANCODE_SHIFT_RELEASE 0xAA

void ps2kbd_on_interrupt() {
    uint8_t scancode = inb(DATA_PORT);

    if (scancode == SCANCODE_SHIFT) {
        shift_pressed = true;
        return;
    } else if (scancode == SCANCODE_SHIFT_RELEASE) {
        shift_pressed = false;
        return;
    }
    
    if (scancode < 0x80) {  
        char c = scancode_to_ascii(scancode);
        if (c) {
            printf("[PS2 KBD]: %c\n", c);
        }
    }
}