# W12 kernel entry, 32-bit protected mode.
    .code32
    .section .text.entry, "ax"
    .globl _start

_start:
    mov $0x70000, %esp
    xor %ebp, %ebp
    mov $'K', %al
    mov $0x3F8, %dx
    out %al, %dx
    call kmain

.halt:
    cli
    hlt
    jmp .halt
