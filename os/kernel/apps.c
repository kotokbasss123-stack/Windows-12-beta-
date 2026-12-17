#include "apps.h"

#include "keyboard.h"
#include "util.h"
#include "vga.h"
#include "remind.h"
#ifndef W12_LIGHT
#include "srv_fs.h"
#endif

static long parse_long(const char *s)
{
    long v = 0;
    int neg = 0;
    if (*s == '-') {
        neg = 1;
        s++;
    }
    while (*s >= '0' && *s <= '9')
        v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

void apps_calc(const char *a, char op, const char *b)
{
    long x = parse_long(a);
    long y = parse_long(b);
    long r;

    switch (op) {
    case '+': r = x + y; break;
    case '-': r = x - y; break;
    case 'x': r = x * y; break;
    case '/':
        if (y == 0) {
            vga_write_line("division by zero");
            return;
        }
        r = x / y;
        break;
    default:
        vga_write_line("operators: + - x /");
        return;
    }
    vga_write_dec(r);
    vga_putc('\n');
}

void apps_edit(void)
{
    static char buf[10][80];
    int lines = 0;

    vga_write_line("edit: type lines, a single '.' finishes");

    for (;;) {
        vga_write("> ");
        char cur[80];
        int n = 0;
        for (;;) {
            int c = keyboard_getchar();
            if (c < 0)
                continue;
            if (c == '\n')
                break;
            if (c == '\b') {
                if (n > 0) {
                    n--;
                    vga_write("\b \b");
                }
                continue;
            }
            if (n < 79)
                cur[n++] = (char)c;
            vga_putc((char)c);
        }
        vga_putc('\n');
        cur[n] = 0;
        if (n == 1 && cur[0] == '.')
            break;
        if (lines < 10) {
            for (int i = 0; i <= n; i++)
                buf[lines][i] = cur[i];
            lines++;
        }
    }

    vga_write_line("---");
    for (int i = 0; i < lines; i++)
        vga_write_line(buf[i]);
    vga_write_line("---");
}

#ifdef W12_LIGHT
void apps_remind(const char *text)
{
    (void)text;
    vga_write_line("unavailable in light edition");
}

void apps_remind_list(void)
{
    vga_write_line("unavailable in light edition");
}
#else
void apps_remind(const char *text)
{
    reminders_add(text);
}

void apps_remind_list(void)
{
    reminders_list();
}
#endif

#ifdef W12_LIGHT
void apps_ls(void)
{
    vga_write_line("unavailable in light edition");
}

void apps_cat(const char *name)
{
    (void)name;
    vga_write_line("unavailable in light edition");
}
#else
void apps_ls(void)
{
    static char names[16][13];
    int n = fs_client_list(names, 16);
    if (n <= 0) {
        vga_write_line("data disk not ready or empty");
        return;
    }
    for (int i = 0; i < n; i++)
        vga_write_line(names[i]);
}

void apps_cat(const char *name)
{
    static char buf[4096];
    int n = fs_client_read(name, buf, sizeof(buf));
    if (n < 0) {
        vga_write("no such file: ");
        vga_write_line(name);
        return;
    }
    vga_write_line(buf);
}
#endif
