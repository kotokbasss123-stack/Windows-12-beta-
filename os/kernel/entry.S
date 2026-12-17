# W12 kernel entry: control arrives here from stage2 in long mode.
    .code64
    .section .text.entry, "ax"
    .globl _start

_start:
    mov $0x70000, %rsp
    xor %bp, %bp
    mov $'K', %al
    mov $0x3F8, %dx
    out %al, %dx
    call kmain

.halt:
    cli
    hlt
    jmp .halt
