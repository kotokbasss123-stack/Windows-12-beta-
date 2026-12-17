#include "serial.h"

#include "io.h"

void serial_init(void)
{
    io_outb(0x3F8 + 1, 0x00);
    io_outb(0x3F8 + 3, 0x80);
    io_outb(0x3F8 + 0, 0x03);
    io_outb(0x3F8 + 1, 0x00);
    io_outb(0x3F8 + 3, 0x03);
    io_outb(0x3F8 + 2, 0xC7);
    io_outb(0x3F8 + 4, 0x0B);
}

void serial_putc(char c)
{
    while (!(io_inb(0x3FD) & 0x20))
        ;
    io_outb(0x3F8, (uint8_t)c);
}

void serial_write(const char *s)
{
    while (*s)
        serial_putc(*s++);
}

int serial_getchar(void)
{
    if (!(io_inb(0x3FD) & 0x01))
        return -1;
    return (char)io_inb(0x3F8);
}
