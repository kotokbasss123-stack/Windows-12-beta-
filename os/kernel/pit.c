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

static uint64_t div64u(uint64_t n, uint32_t d)
{
    uint64_t q = 0;
    uint64_t r = 0;
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1);
        if (r >= d) {
            r -= d;
            q |= (uint64_t)1 << i;
        }
    }
    return q;
}

uint64_t pit_seconds(void)
{
    return div64u(ticks, 1000);
}

uint64_t pit_ticks(void)
{
    return ticks;
}
