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

# LBA of the partition this stage1 was booted from (0 for a plain USB image).
# Patched by the dual-boot builder; also stored at 0x0500 for stage 2.
part_off:
    .long 0

_stage1:
    cli
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov $0x7C00, %sp
    sti

    mov %dl, boot_drive

    mov part_off, %eax
    mov %eax, 0x0500
    or %eax, %eax
    jz .nooff
    add %eax, dap+8
.nooff:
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
    mov %ah, %al
    shr $4, %al
    call .nib
    mov %ah, %al
    and $0x0F, %al
    call .nib
    mov $' ', %al
    out %al, %dx
    mov boot_drive, %al
    shr $4, %al
    call .nib
    mov boot_drive, %al
    and $0x0F, %al
    call .nib
    movb $'!', %al
    mov $0x0E, %ah
    mov $0x07, %bh
    int $0x10
.halt:
    hlt
    jmp .halt

    .nib:
    cmp $10, %al
    jb .dig
    add $'A'-10, %al
    out %al, %dx
    ret
.dig:
    add $'0', %al
    out %al, %dx
    ret

    .org 510
    .word 0xAA55
