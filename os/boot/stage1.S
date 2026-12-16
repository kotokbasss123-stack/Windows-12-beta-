# W12 stage 1: boot sector. Loads stage2 (8 sectors from LBA 1) to 0x8000.
    .code16
    .text
    .globl _stage1

boot_drive:
    .byte 0

    .align 8
dap:
    .byte 0x10, 0
    .word 8
    .word 0x8000, 0
    .quad 1

_stage1:
    cli
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov $0x7C00, %sp
    sti

    mov %dl, boot_drive

    mov $dap, %si
    mov boot_drive, %dl
    mov $0x42, %ah
    int $0x13
    jc .fail

    ljmp $0, $0x8000

    .fail:
    mov $'1', %al
    mov $0x3F8, %dx
    out %al, %dx
    movb $'!', %al
    mov $0x0E, %ah
    mov $0x07, %bh
    int $0x10
.halt:
    hlt
    jmp .halt

    .org 510
    .word 0xAA55
