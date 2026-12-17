#include "idt.h"

#include "io.h"
#include "vga.h"

#define IDT_ENTRIES 256

#ifdef __x86_64__
typedef struct {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} idt_entry_t;

typedef struct {
    uint16_t limit;
    uint64_t base;
} idt_ptr_t;

#else
typedef struct {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} idt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idt_ptr_t;

#endif

static idt_entry_t idt[IDT_ENTRIES];
static irq_handler_t handlers[IDT_ENTRIES];

#ifdef __x86_64__
static void set_gate(uint8_t vector, uintptr_t handler)
{
    idt[vector].offset_low = (uint16_t)(handler & 0xFFFF);
    idt[vector].offset_mid = (uint16_t)((handler >> 16) & 0xFFFF);
    idt[vector].offset_high = (uint32_t)(handler >> 32);
    idt[vector].selector = 0x08;
    idt[vector].ist = 0;
    idt[vector].type_attr = 0x8E;
    idt[vector].zero = 0;
}
#else
static void set_gate(uint8_t vector, uintptr_t handler)
{
    idt[vector].offset_low = (uint16_t)(handler & 0xFFFF);
    idt[vector].offset_high = (uint16_t)((handler >> 16) & 0xFFFF);
    idt[vector].selector = 0x08;
    idt[vector].zero = 0;
    idt[vector].type_attr = 0x8E;
}
#endif

static const char *exception_name(uint8_t vector)
{
    static const char *names[32] = {
        "#DE divide", "#DB debug", "NMI", "#BP breakpoint", "#OF overflow",
        "#BR bound", "#UD invalid opcode", "#NM no FPU", "#DF double fault",
        "#CSO coproc overrun", "#TS invalid TSS", "#NP segment", "#SS stack",
        "#GP general protection", "#PF page fault", "reserved", "x87",
        "#AC alignment", "#MC machine check", "#XM SIMD", "#VE virt", "#CP control",
        "reserved", "reserved", "reserved", "reserved", "reserved",
        "reserved", "reserved", "reserved", "reserved", "reserved",
    };
    return names[vector];
}

void isr_handler(uintptr_t vector)
{
    if (vector < 32) {
        vga_write_line(exception_name((uint8_t)vector));
        io_halt();
        return;
    }
    if (handlers[vector]) {
        handlers[vector]();
        io_outb(0xA0, 0x20);
    }
    io_outb(0x20, 0x20);
}

void irq_install(uint8_t vector, irq_handler_t handler)
{
    handlers[vector] = handler;
}

void idt_init(void)
{
#ifdef __x86_64__
    extern const uint64_t isr_stubs[IDT_ENTRIES];
#else
    extern const uintptr_t isr_stubs[IDT_ENTRIES];
#endif
    for (int i = 0; i < IDT_ENTRIES; i++)
        set_gate((uint8_t)i, (uintptr_t)isr_stubs[i]);

    io_outb(0x20, 0x11);
    io_outb(0xA0, 0x11);
    io_outb(0x21, 0x20);
    io_outb(0xA1, 0x28);
    io_outb(0x21, 0x04);
    io_outb(0xA1, 0x02);
    io_outb(0x21, 0x01);
    io_outb(0xA1, 0x01);
    io_outb(0x21, 0x00);
    io_outb(0xA1, 0x00);

    idt_ptr_t idtr = { .limit = sizeof(idt) - 1, .base = (uint64_t)idt };
    __asm__ volatile("lidt %0" : : "m"(idtr) : "memory");
}
