# W12 stage 2, Ultra edition: 64-bit like stage2, but first sets a VBE
# graphics mode (640x480x24 linear framebuffer) and stores the framebuffer
# info at 0x6800 for the kernel.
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

    # --- hardware gate: Ultra 64 needs a 64-bit CPU and >= 8 GiB RAM ---
    mov $0x80000001, %eax
    xor %ecx, %ecx
    cpuid
    test $0x20000000, %edx      # LM bit: long mode supported
    jz .gate_fail
    call .ram_total             # total bytes -> edx:eax (eax lo, edx hi)
    cmp $2, %edx                # 8 GiB = 0x2_0000_0000
    jb .gate_fail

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

    # --- graphics: Bochs/QEMU VBE dispi at ports 0x1CE/0x1CF, LFB via PCI BAR ---
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es

    mov $0x1CE, %dx
    xor %ax, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    in %dx, %ax
    cmp $0xB0C0, %ax
    jb .gfxfail
    cmp $0xFFFF, %ax
    je .gfxfail

    mov $0x1CE, %dx
    mov $1, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    mov $640, %ax
    out %ax, %dx

    mov $0x1CE, %dx
    mov $2, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    mov $480, %ax
    out %ax, %dx

    mov $0x1CE, %dx
    mov $3, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    mov $24, %ax
    out %ax, %dx

    mov $0x1CE, %dx
    mov $6, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    mov $640, %ax
    out %ax, %dx

    mov $0x1CE, %dx
    mov $4, %ax
    out %ax, %dx
    mov $0x1CF, %dx
    mov $0x41, %ax
    out %ax, %dx

    mov $0x80001010, %eax
    mov $0xCF8, %dx
    out %eax, %dx
    mov $0xCFC, %dx
    in %dx, %eax
    and $0xFFFFFFF0, %eax
    mov %eax, 0x6800
    movl $0, 0x6804
    movw $640, 0x6808
    movw $480, 0x680C
    movb $24, 0x6810
    movw $1920, 0x6814

    movb $'B', %al
    call .putc
    jmp .pgsetup

.putc:
    mov $0x3F8, %dx
    out %al, %dx
    ret

.ram_total:
    # sum usable e820 memory; result: eax = low dword, edx = high dword
    movl $0, 0x6A00
    movl $0, 0x6A04
    xor %ebx, %ebx
    mov $0x6B00, %di
    mov $0x534D4150, %edx
.e820_loop:
    mov $24, %ecx
    mov $0xE820, %eax
    int $0x15
    jc .e820_done
    cmp $0x534D4150, %eax
    jne .e820_done
    cmpl $1, 16(%di)
    jne .e820_next
    mov 4(%di), %eax
    add %eax, 0x6A04
    mov (%di), %eax
    add %eax, 0x6A00
    jnc .e820_next
    incl 0x6A04
.e820_next:
    add $24, %di
    test %ebx, %ebx
    jnz .e820_loop
.e820_done:
    mov 0x6A00, %eax
    mov 0x6A04, %edx
    ret

.gate_fail:
    # readable message on the default screen via BIOS teletype
    mov $msg_gate, %si
    xor %ax, %ax
    mov %ax, %ds
    mov $0x0E, %ah
    mov $0x07, %bh
1:  lodsb
    or %al, %al
    jz .gate_halt
    int $0x10
    jmp 1b
.gate_halt:
    hlt
    jmp .gate_halt

.pgsetup:
    mov $0x1000, %eax
    mov %eax, %cr3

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

    # map the framebuffer: PDPT[3] -> same PD, plus two 2MB pages at the LFB
    mov $0x3000, %eax
    or $0x03, %eax
    mov %eax, 0x2018
    mov $0x3000, %ebx
    mov 0x6800, %eax
    shr $21, %eax
    and $0x1FF, %eax
    shl $3, %eax
    add %eax, %ebx
    mov 0x6800, %eax
    and $0xFFE00000, %eax
    or $0x83, %eax
    mov %eax, (%ebx)
    movl $0, 4(%ebx)
    add $0x200000, %eax
    mov %eax, 8(%ebx)
    movl $0, 12(%ebx)

    lgdt gdt_desc

    mov %cr4, %eax
    or $0x20, %eax
    mov %eax, %cr4

    mov $0xC0000080, %ecx
    rdmsr
    or $0x100, %eax
    wrmsr

    mov %cr0, %eax
    or $0x80010001, %eax
    mov %eax, %cr0

    ljmp $0x08, $long_mode

.gfxfail:
    movb $'X', %al
    mov $0x3F8, %dx
    out %al, %dx
    jmp .pgsetup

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

msg_gate:
    .asciz "Gomios Ultra 64: needs a 64-bit CPU and at least 8 GB RAM.\r\nUse Light or Full instead. System halted."

    .align 4
list_off:
    .word 0
list_seg:
    .word 0
best_mode:
    .word 0
best_score:
    .long 0
