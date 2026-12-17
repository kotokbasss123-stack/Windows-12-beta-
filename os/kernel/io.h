#pragma once

#include <stdint.h>

static inline void io_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port) : "memory");
}

static inline uint8_t io_inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}

static inline void io_wait(void)
{
    io_outb(0x80, 0);
}

static inline void io_halt(void)
{
    for (;;)
        __asm__ volatile("hlt");
}
