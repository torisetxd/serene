; SPDX-License-Identifier: MIT
; Copyright (c) 2025 Water bottle

section .text
bits 64
extern setIDT
extern isr_dispatch

setIDT:
   cli
   lidt [rdi]
   sti
   ret

%macro pushall 0
   push rax
   push rcx
   push rdx
   push rbx
   push rbp
   push rsi
   push rdi
   push r8
   push r9
   push r10
   push r11
   push r12
   push r13
   push r14
   push r15
%endmacro

%macro popall 0
   pop r15
   pop r14
   pop r13
   pop r12
   pop r11
   pop r10
   pop r9
   pop r8
   pop rdi
   pop rsi
   pop rbp
   pop rbx
   pop rdx
   pop rcx
   pop rax
%endmacro


%macro basicisr 1
   global isr_%1
   isr_%1:
      pushall

      mov rdx, rsp          ; 1st: interrupt_frame_t* frame
      mov rsi, 0            ; 2nd: error code
      mov rdi, %1           ; 3rd: interrupt vector
      call isr_dispatch

      popall
      iretq
%endmacro

%macro basicisr_error 1
   global isr_%1
   isr_%1:
      add rsp, 8
      pushall
      
      mov rdx, rsp          ; 1st: interrupt_frame_t* frame
      mov rsi, [rsp + (19*8)] ; 2nd: error code (20 qwords)
      mov rdi, %1           ; 3rd: interrupt vector
      call isr_dispatch

      popall
      iretq
%endmacro

                  ; Type      | Has code | Name
basicisr       0  ; Fault 	   | No       | Divide Error 	    
basicisr       1  ; Trap 	   | No       | Debug Exception 	 
basicisr       2  ; Interrupt | No       | NMI Interrupt 	    
basicisr       3  ; Trap 	   | No       | Breakpoint       
basicisr       4  ; Trap 	   | No       | Overflow         
basicisr       5  ; Fault 	   | No       | BOUND Range Exceeded
basicisr       6  ; Fault 	   | No       | Undefined Opcode
basicisr       7  ; Fault 	   | No       | Device Not Available (No Math Coprocessor)
basicisr_error 8  ; Abort 	   | Yeszero  | Double Fault
basicisr       9  ; Fault 	   | No       | Coprocessor Segment Overrun
basicisr_error 10 ; Fault 	   | Yes 	  | Invalid TSS
basicisr_error 11 ; Fault 	   | Yes 	  | Segment Not Present
basicisr_error 12 ; Fault 	   | Yes 	  | Stack-Segment Fault
basicisr_error 13 ; Fault 	   | Yes 	  | General Protection 
basicisr_error 14 ; Fault 	   | Yes 	  | Page Fault
basicisr 15       ; Reserved
basicisr 16 	   ; Fault 	   | No       | x87 FPU Floating-Point Error
basicisr_error 17 ; Fault 	   | Yeszero  | Alignment Check
basicisr 18 	   ; Abort 	   | No       | Machine Check
basicisr 19 	   ; Fault 	   | No       | SIMD Floating-Point Exception
basicisr 20 	   ; Fault 	   | No       | Virtualization Exception
basicisr_error 21 ; Fault 	   | Yes 	  | Control Protection Exception


%assign i 21
%rep 255 - 21
   %assign i i + 1
   basicisr i
%endrep
