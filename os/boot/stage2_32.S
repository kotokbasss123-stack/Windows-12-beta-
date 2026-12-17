# W12 stage 2, 32-bit: loads kernel to 0x10000, enters protected mode
# (no paging), jumps to the 32-bit kernel entry point.
    .code16
    .text
    .globl _stage2

_stage2:
    cli
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov $0x7000, %sp

    mov $dap_kernel, %si
    mov $0x80, %dl
    mov $0x42, %ah
    int $0x13
    jc .fail

    lgdt gdt_desc

    mov $'2', %al
    mov $0x3F8, %dx
    out %al, %dx

    mov %cr0, %eax
    or $0x01, %eax
    mov %eax, %cr0

    ljmp $0x08, $pm_mode

.fail:
    movb $'!', %al
    mov $0x0E, %ah
    mov $0x07, %bh
    int $0x10
.halt:
    hlt
    jmp .halt

    .code32
pm_mode:
    mov $'P', %al
    mov $0x3F8, %dx
    out %al, %dx
    xor %ax, %ax
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    mov $0x70000, %esp
    mov $0x10000, %eax
    jmp *%eax

.halt32:
    cli
    hlt
    jmp .halt32

    .align 16
gdt:
    .quad 0
    .quad 0x00CF9A000000FFFF
    .quad 0x00CF92000000FFFF
gdt_desc:
    .word gdt_desc - gdt - 1
    .word gdt, 0

    .align 8
dap_kernel:
    .byte 0x10, 0
    .word 64
    .word 0x0000, 0x1000
    .quad 16
