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

void serial_readline(char *buf, int max)
{
    int n = 0;
    for (;;) {
        int c = serial_getchar();
        if (c < 0)
            continue;
        if (c == '\r')
            continue;
        if (c == '\n') {
            serial_write("\n");
            buf[n] = 0;
            return;
        }
        if (c == 8 || c == 127) {
            if (n > 0) {
                n--;
                serial_write("\b \b");
            }
            continue;
        }
        if (n < max - 1) {
            buf[n++] = (char)c;
            serial_putc((char)c);
        }
    }
}
