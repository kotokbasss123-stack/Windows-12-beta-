#include "shell.h"

#include "apps.h"
#include "keyboard.h"
#include "pit.h"
#include "util.h"
#include "vga.h"

#define LINE_MAX 128

static char line[LINE_MAX];

static void prompt(void)
{
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write("* gomios > ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
}

static void about(void)
{
    vga_write_line("Gomios -- 'the OS that stays out of your way'");
    vga_write_line("C + C++ + Rust + asm. Educational core, not a Microsoft product.");
}

static void meminfo(void)
{
    vga_write_line("low mem: 640 KB, kernel @ 0x10000, free up to 0x9FBFF");
}

static void uptime(void)
{
    vga_write("uptime: ");
    vga_write_dec((int64_t)pit_seconds());
    vga_write_line(" s");
}

static int split(char *s, char **argv, int max)
{
    int argc = 0;
    while (*s && argc < max) {
        while (*s == ' ')
            s++;
        if (!*s)
            break;
        argv[argc++] = s;
        while (*s && *s != ' ')
            s++;
        if (*s)
            *s++ = 0;
    }
    return argc;
}

static void dispatch(char *input)
{
    char *argv[8];
    int argc = split(input, argv, 8);
    if (argc == 0)
        return;

    if (streq(argv[0], "help")) {
        vga_write_line("commands: help about clear echo uptime meminfo ls cat calc edit remind");
    } else if (streq(argv[0], "about")) {
        about();
    } else if (streq(argv[0], "clear")) {
        vga_clear();
    } else if (streq(argv[0], "echo")) {
        for (int i = 1; i < argc; i++) {
            vga_write(argv[i]);
            vga_putc(' ');
        }
        vga_putc('\n');
    } else if (streq(argv[0], "uptime")) {
        uptime();
    } else if (streq(argv[0], "meminfo")) {
        meminfo();
    } else if (streq(argv[0], "ls")) {
        apps_ls();
    } else if (streq(argv[0], "cat") && argc == 2) {
        apps_cat(argv[1]);
    } else if (streq(argv[0], "calc") && argc == 4) {
        apps_calc(argv[1], argv[2][0], argv[3]);
    } else if (streq(argv[0], "edit")) {
        apps_edit();
    } else if (streq(argv[0], "remind") && argc >= 2) {
        apps_remind(input + 7);
    } else if (streq(argv[0], "remind")) {
        apps_remind_list();
    } else {
        vga_write("no such command: ");
        vga_write_line(argv[0]);
        vga_write_line("type help");
    }
}

static void read_line(void)
{
    size_t n = 0;
    for (;;) {
        int c = keyboard_getchar();
        if (c < 0)
            continue;
        if (c == '\n') {
            vga_putc('\n');
            line[n] = 0;
            return;
        }
        if (c == '\b') {
            if (n > 0) {
                n--;
                vga_write("\b \b");
            }
            continue;
        }
        if (n < LINE_MAX - 1) {
            line[n++] = (char)c;
            vga_putc((char)c);
        }
    }
}

void shell_run(void)
{
    for (;;) {
        prompt();
        read_line();
        dispatch(line);
    }
}
