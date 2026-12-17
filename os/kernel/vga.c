#include "vga.h"

#include "serial.h"

static size_t row = 0;
static size_t col = 0;
static uint8_t attr = (VGA_BLACK << 4) | VGA_LIGHT_CYAN;
static int serial_on = 0;

void vga_enable_serial(void)
{
    serial_init();
    serial_on = 1;
}

static void scroll(void)
{
    for (size_t r = 1; r < VGA_ROWS; r++) {
        for (size_t c = 0; c < VGA_COLS; c++)
            VGA_MEMORY[(r - 1) * VGA_COLS + c] = VGA_MEMORY[r * VGA_COLS + c];
    }
    for (size_t c = 0; c < VGA_COLS; c++)
        VGA_MEMORY[(VGA_ROWS - 1) * VGA_COLS + c] = ((uint16_t)attr << 8) | ' ';
}

void vga_init(void)
{
    vga_clear();
}

void vga_clear(void)
{
    for (size_t i = 0; i < VGA_COLS * VGA_ROWS; i++)
        VGA_MEMORY[i] = ((uint16_t)attr << 8) | ' ';
    row = 0;
    col = 0;
}

void vga_set_color(enum vga_color fg, enum vga_color bg)
{
    attr = ((uint8_t)bg << 4) | (uint8_t)fg;
}

void vga_putc(char c)
{
    if (c == '\n') {
        col = 0;
        row++;
    } else if (c == '\r') {
        col = 0;
    } else if (c == '\t') {
        col = (col + 8) & ~(size_t)7;
    } else {
        VGA_MEMORY[row * VGA_COLS + col] = ((uint16_t)attr << 8) | (uint8_t)c;
        col++;
    }
    if (serial_on && c != '\r')
        serial_putc(c);
    if (col >= VGA_COLS) {
        col = 0;
        row++;
    }
    if (row >= VGA_ROWS) {
        scroll();
        row = VGA_ROWS - 1;
    }
}

void vga_write(const char *s)
{
    while (*s)
        vga_putc(*s++);
}

void vga_write_line(const char *s)
{
    vga_write(s);
    vga_putc('\n');
}

void vga_write_dec(int64_t value)
{
    char buf[21];
    int i = 0;
    uint64_t v;

    if (value < 0) {
        vga_putc('-');
        v = (uint64_t)(-(value + 1)) + 1;
    } else {
        v = (uint64_t)value;
    }
    if (v == 0) {
        vga_putc('0');
        return;
    }
    while (v > 0) {
        buf[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i > 0)
        vga_putc(buf[--i]);
}
