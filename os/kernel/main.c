#include "idt.h"
#include "keyboard.h"
#include "pit.h"
#include "shell.h"
#include "vga.h"

void kmain(void)
{
    vga_init();

    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write_line("  ##  #  #  #### #     ####    W12 core");
    vga_write_line(" #  # #  # #    #     #        the OS that");
    vga_write_line(" #  # #  #  ##  #     #  ##    stays out of");
    vga_write_line("  ##   ##  ####  ####  ####    your way");
    vga_set_color(VGA_WHITE, VGA_BLACK);

    idt_init();
    pit_init();
    keyboard_init();

    vga_write_line("core ready. type help");
    vga_putc('\n');

    shell_run();
}
