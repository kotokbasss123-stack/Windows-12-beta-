#include "rtc.h"

#include "io.h"

static int bcd(int v)
{
    return (v & 0x0F) + (v >> 4) * 10;
}

void rtc_read(int *hour, int *minute, int *second)
{
    uint8_t h = 0, m = 0, s = 0;

    for (int guard = 0; guard < 1000000; guard++) {
        io_outb(0x70, 0x0A);
        if (!(io_inb(0x71) & 0x80))
            break;
    }

    io_outb(0x70, 0x00);
    s = io_inb(0x71);
    io_outb(0x70, 0x02);
    m = io_inb(0x71);
    io_outb(0x70, 0x04);
    h = io_inb(0x71);
    io_outb(0x70, 0x0B);
    uint8_t status = io_inb(0x71);

    if (!(status & 0x04)) {
        s = (uint8_t)bcd(s);
        m = (uint8_t)bcd(m);
        h = (uint8_t)bcd(h & 0x7F);
        if (status & 0x02 && h < 12)
            h += 12;
        else if (status & 0x02 && h == 12)
            h = 0;
    }

    *hour = h % 24;
    *minute = m % 60;
    *second = s % 60;
}
