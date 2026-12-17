#include "keyboard.h"
#include "mem.h"
#include "pit.h"
#include "shell.h"
#include "vga.h"

#ifdef W12_ULTRA
#include "activation.h"
#include "gfx.h"
#include "lib.h"
#include "rtc.h"
#include "serial.h"

static char user_name[32];

static void ultra_first_boot(void)
{
    char buf[64];
    for (;;) {
        serial_write("\n== Gomios Ultra activation ==\n");
        serial_write("enter the promo code from your gift card:\n> ");
        serial_readline(buf, sizeof(buf));
        if (activation_check(buf)) {
            activation_mark_used();
            serial_write("code accepted.\n");
            break;
        }
        serial_write("invalid or already used code.\n");
    }
    serial_write("create your user: type a name (password optional)\n> name: ");
    serial_readline(user_name, sizeof(user_name));
    serial_write("> password (Enter to skip): ");
    serial_readline(buf, sizeof(buf));
    serial_write("\nuser '");
    serial_write(user_name);
    serial_write(buf[0] ? "' created (password set).\n" : "' created (no password).\n");
    serial_write("welcome to Gomios.\n");
}

void kmain(void)
{
    serial_init();
    ultra_first_boot();

    if (gfx_init() != 0) {
        serial_write("gfx: framebuffer not available\n");
        for (;;)
            ;
    }
    serial_write("Gomios Ultra 64: graphics online\n");
    serial_write("keys: w=wallpaper s=sleep n=notes t=table h=help\n");

    int sleep_mode = 0;
    int last_second = -1;
    int panel = 0;

    for (;;) {
        int h, m, s;
        rtc_read(&h, &m, &s);

        if (s != last_second) {
            last_second = s;
            if (sleep_mode)
                gfx_fill_rect(0, 0, 4096, 4096, 0, 0, 0);
            else
                gfx_wallpaper();
            gfx_draw_clock(h, m, s);
            if (!sleep_mode) {
                if (panel == 1) {
                    gfx_panel(40, 40, 200, 140);
                    serial_write("notes: dark translucent panel on screen\n");
                } else if (panel == 2) {
                    gfx_panel(400, 40, 200, 140);
                    serial_write("table: dark translucent panel on screen\n");
                }
            }
        }

        int c = serial_getchar();
        if (c == 'w') {
            sleep_mode = 0;
            serial_write("mode: wallpaper\n");
        } else if (c == 's') {
            sleep_mode = 1;
            serial_write("mode: sleep (black + clock)\n");
        } else if (c == 'n') {
            panel = (panel == 1) ? 0 : 1;
            serial_write(panel ? "notes panel on\n" : "notes panel off\n");
        } else if (c == 't') {
            panel = (panel == 2) ? 0 : 2;
            serial_write(panel ? "table panel on\n" : "table panel off\n");
        } else if (c == 'h') {
            serial_write("Gomios Ultra: w=wallpaper s=sleep n=notes t=table h=help\n");
        }
    }
}

#else

#include "idt.h"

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
#endif
