#include "pit.h"

#include "idt.h"
#include "io.h"

#define PIT_HZ 1000

static volatile uint64_t ticks = 0;

static void pit_irq(void)
{
    ticks++;
}

void pit_init(void)
{
    uint32_t divisor = 1193182 / PIT_HZ;
    io_outb(0x43, 0x36);
    io_outb(0x40, (uint8_t)(divisor & 0xFF));
    io_outb(0x40, (uint8_t)(divisor >> 8));
    irq_install(32, pit_irq);
}

uint64_t pit_ticks(void)
{
    return ticks;
}
