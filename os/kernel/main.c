#include "idt.h"
#include "keyboard.h"
#include "mem.h"
#include "pit.h"
#include "shell.h"
#include "vga.h"

#ifdef W12_LIGHT
static void disk_subsystem(void)
{
    vga_write_line("light edition: disk subsystem disabled");
}
#else
#include "ata.h"
#include "fat16.h"

static int disk_read(uint32_t lba, uint32_t count, void *buf)
{
    return ata_read_sectors(ATA_SLAVE, lba, count, buf);
}

static void disk_subsystem(void)
{
    ata_init();

    if (fat16_mount(disk_read) == 0)
        vga_write_line("data disk ready (FAT16)");
    else
        vga_write_line("data disk: not found, ls/cat disabled");
}
#endif

void kmain(void)
{
    vga_init();
    vga_enable_serial();

    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
#ifdef W12_LIGHT
    vga_write_line("  ##  #  #  #### #     ####    GOMIOS light");
#else
    vga_write_line("  ##  #  #  #### #     ####    GOMIOS core");
#endif
    vga_write_line(" #  # #  # #    #     #        the OS that");
    vga_write_line(" #  # #  #  ##  #     #  ##    stays out of");
    vga_write_line("  ##   ##  ####  ####  ####    your way");
    vga_set_color(VGA_WHITE, VGA_BLACK);

    idt_init();
    pit_init();
    keyboard_init();
    mem_init();

    disk_subsystem();

    vga_write_line("core ready. type help");
    vga_putc('\n');

    shell_run();
}
