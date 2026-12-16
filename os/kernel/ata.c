#include "ata.h"

#include "io.h"

static int wait_not_busy(void)
{
    for (int spin = 0; spin < 1000000; spin++) {
        if (!(io_inb(0x1F7) & 0x80))
            return 0;
    }
    return -1;
}

static int wait_drq(void)
{
    for (int spin = 0; spin < 1000000; spin++) {
        uint8_t st = io_inb(0x1F7);
        if (st & 0x01)
            return -1;
        if (st & 0x08)
            return 0;
    }
    return -1;
}

void ata_init(void)
{
    io_inb(0x1F7);
    io_inb(0x3F6);
}

int ata_read_sectors(uint8_t drive, uint32_t lba, uint32_t count, void *buf)
{
    if (drive > 1 || count == 0 || lba + count >= (1u << 28))
        return -1;

    uint8_t *out = buf;
    for (uint32_t s = 0; s < count; s++) {
        if (wait_not_busy())
            return -1;

        io_outb(0x1F6, (uint8_t)(0xE0 | (drive << 4) | ((lba >> 24) & 0x0F)));
        io_outb(0x1F2, 1);
        io_outb(0x1F3, (uint8_t)(lba & 0xFF));
        io_outb(0x1F4, (uint8_t)((lba >> 8) & 0xFF));
        io_outb(0x1F5, (uint8_t)((lba >> 16) & 0xFF));
        io_outb(0x1F7, 0x20);

        if (wait_not_busy() || wait_drq())
            return -1;

        __asm__ volatile("rep insw"
                         : "+D"(out)
                         : "c"(256), "d"(0x1F0)
                         : "memory", "cc");
        io_inb(0x3F6);
        lba++;
    }
    return 0;
}
