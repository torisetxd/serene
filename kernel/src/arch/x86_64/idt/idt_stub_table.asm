; SPDX-License-Identifier: MIT
;
; kernel/arch/x86_64/idt/idt_stub_table.asm - isr pointer table
; Copyright (c) 2025 Water bottle
;

section .text
global isr_stub_table

isr_stub_table:
%assign i 0
%rep 255
    extern isr_%+i
    dq isr_%+i
    %assign i i+1
%endrep