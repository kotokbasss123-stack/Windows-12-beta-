# W12 stage 2: linked at 0x8000. Loads kernel (64 sectors from LBA 16) to
# 0x10000, identity-maps the first GiB (2 MiB pages at 0x1000-0x3FFF),
# enters long mode and jumps to the kernel entry point.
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

    mov 0x0500, %eax
    or %eax, %eax
    jz .nooff
    add %eax, dap_kernel+8
.nooff:
    mov $dap_kernel, %si
    mov $0x80, %dl
    mov $0x42, %ah
    int $0x13
    jc .fail

    mov $0x1000, %ebx
    xor %eax, %eax
    mov $3072, %ecx
.zero_tables:
    mov %eax, (%ebx)
    add $4, %ebx
    loop .zero_tables

    mov $0x2000, %eax
    or $0x03, %eax
    mov %eax, 0x1000
    mov $0x3000, %eax
    or $0x03, %eax
    mov %eax, 0x2000

    mov $0x3000, %ebx
    mov $0x83, %edx
    mov $512, %cx
.fill_pd:
    mov %edx, (%ebx)
    movl $0, 4(%ebx)
    add $0x200000, %edx
    add $8, %ebx
    loop .fill_pd

    lgdt gdt_desc

    mov $'2', %al
    mov $0x3F8, %dx
    out %al, %dx

    mov %cr4, %eax
    or $0x20, %eax
    mov %eax, %cr4

    mov $0x1000, %eax
    mov %eax, %cr3

    mov $0xC0000080, %ecx
    rdmsr
    or $0x100, %eax
    wrmsr

    mov %cr0, %eax
    or $0x80010001, %eax
    mov %eax, %cr0

    ljmp $0x08, $long_mode

.fail:
    movb $'!', %al
    mov $0x0E, %ah
    mov $0x07, %bh
    int $0x10
.halt:
    hlt
    jmp .halt

    .code64
long_mode:
    mov $'L', %al
    mov $0x3F8, %dx
    out %al, %dx
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    mov $0x70000, %esp
    mov $0x10000, %eax
    jmp *%rax

.halt64:
    cli
    hlt
    jmp .halt64

    .align 16
gdt:
    .quad 0
    .quad 0x00AF9A000000FFFF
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
