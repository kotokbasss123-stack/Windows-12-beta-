# W12 kernel entry: control arrives here from stage2 in long mode.
    .code64
    .text
    .globl _start

_start:
    mov $0x70000, %rsp
    xor %bp, %bp
    call kmain

.halt:
    cli
    hlt
    jmp .halt
