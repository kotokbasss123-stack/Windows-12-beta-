#include "keyboard.h"

#include <stddef.h>

#include "idt.h"
#include "io.h"
#include "serial.h"

#define RING_SIZE 128

static volatile char ring[RING_SIZE];
static volatile size_t head = 0;
static volatile size_t tail = 0;
static int shift = 0;

static const char scancode_ascii[128] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

static void push(char c)
{
    size_t next = (head + 1) % RING_SIZE;
    if (next == tail)
        return;
    ring[head] = c;
    head = next;
}

static void keyboard_irq(void)
{
    uint8_t sc = io_inb(0x60);

    if (sc & 0x80) {
        uint8_t released = sc & 0x7F;
        if (released == 0x2A || released == 0x36)
            shift = 0;
        return;
    }
    if (sc == 0x2A || sc == 0x36) {
        shift = 1;
        return;
    }
    if (sc == 0xE0)
        return;

    char c = scancode_ascii[sc];
    if (!c)
        return;
    if (shift && c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');
    else if (shift && c >= '1' && c <= '9')
        c = "!@#$%^&*("[c - '1'];
    push(c);
}

void keyboard_init(void)
{
    irq_install(33, keyboard_irq);
    io_outb(0x64, 0xAE);
}

int keyboard_getchar(void)
{
    int c = serial_getchar();
    if (c >= 0)
        return c;

    if (tail == head)
        return -1;
    char ch = ring[tail];
    tail = (tail + 1) % RING_SIZE;
    return ch;
}
