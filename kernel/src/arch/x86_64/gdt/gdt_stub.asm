; SPDX-License-Identifier: MIT
; Copyright (c) 2025 Water bottle

section .text
bits 64

extern setGDT
extern reloadSegments

setGDT:
   cli
   lgdt [rdi]
   ret

reloadSegments:
   ; Reload CS register:
   push rdi
   lea  rax, .reload_CS       ; Load address of .reload_CS into RAX
   push rax                   ; Push this value to the stack
   retfq                      ; Perform a far return, RETFQ or LRETQ depending on syntax
.reload_CS:
   ; Reload data segment registers
   mov  ax, si
   mov  ss, ax
   xor ax, ax
   mov  ds, ax
   mov  es, ax
   mov  fs, ax
   mov  gs, ax
   ret