#include "gfx.h"

#include "lib.h"

#define VBE_INFO ((const uint32_t *)0x6800)

static gfx_info_t gfx;
static int ready = 0;

int gfx_init(void)
{
    gfx.lfb = VBE_INFO[0] | ((uint64_t)VBE_INFO[1] << 32);
    gfx.width = VBE_INFO[2];
    gfx.height = VBE_INFO[3];
    gfx.bpp = VBE_INFO[4];
    gfx.pitch = VBE_INFO[5];

#ifdef W12_ULTRA
    {
        extern void serial_write(const char *);
        char msg[48];
        char *p = msg;
        *p++ = 'g';
        *p++ = 'f';
        *p++ = 'x';
        *p++ = ':';
        *p++ = ' ';
        uint32_t vals[3] = { gfx.width, gfx.height, gfx.bpp };
        const char *seps = "x x\n";
        for (int v = 0; v < 3; v++) {
            char tmp[12];
            int n = 0;
            uint32_t x = vals[v];
            do {
                tmp[n++] = (char)('0' + x % 10);
                x /= 10;
            } while (x);
            while (n)
                *p++ = tmp[--n];
            *p++ = seps[v];
        }
        *p++ = ' ';
        *p++ = 'L';
        *p++ = '=';
        uint64_t lf = gfx.lfb;
        for (int k = 60; k >= 0; k -= 4) {
            uint32_t d = (uint32_t)((lf >> k) & 0xF);
            *p++ = d < 10 ? (char)('0' + d) : (char)('A' + d - 10);
        }
        *p = 0;
        serial_write(msg);
    }
#endif

    if (!gfx.lfb || gfx.width == 0 || gfx.height == 0 || gfx.pitch == 0)
        return -1;
    ready = 1;
    return 0;
}

void gfx_putpixel(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    if (!ready || x < 0 || y < 0 || x >= (int)gfx.width || y >= (int)gfx.height)
        return;
    uint8_t *fb = (uint8_t *)(uintptr_t)gfx.lfb;
    uint8_t *px = fb + (size_t)y * gfx.pitch + (size_t)x * (gfx.bpp / 8);
    px[0] = b;
    px[1] = g;
    px[2] = r;
    if (gfx.bpp >= 32)
        px[3] = 0;
}

void gfx_fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b)
{
    for (int row = 0; row < h; row++)
        for (int col = 0; col < w; col++)
            gfx_putpixel(x + col, y + row, r, g, b);
}

void gfx_panel(int x, int y, int w, int h)
{
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int px = x + col;
            int py = y + row;
            if (px < 0 || py < 0 || px >= (int)gfx.width || py >= (int)gfx.height)
                continue;
            uint8_t *fb = (uint8_t *)(uintptr_t)gfx.lfb;
            uint8_t *p = fb + (size_t)py * gfx.pitch + (size_t)px * (gfx.bpp / 8);
            p[0] = (uint8_t)(p[0] * 30 / 100);
            p[1] = (uint8_t)(p[1] * 30 / 100);
            p[2] = (uint8_t)(p[2] * 35 / 100);
            if (gfx.bpp >= 32)
                p[3] = 0;
        }
    }
}

void gfx_wallpaper(void)
{
    for (int y = 0; y < (int)gfx.height; y++) {
        for (int x = 0; x < (int)gfx.width; x++) {
            int t = (x + y) * 255 / (gfx.width + gfx.height);
            uint8_t r = (uint8_t)(12 + t / 5);
            uint8_t gr = (uint8_t)(10 + t / 8);
            uint8_t b = (uint8_t)(42 + t * 3 / 4);
            gfx_putpixel(x, y, r, gr, b);
        }
    }
}

#define SEG_W 26
#define SEG_H 96
#define SEG_T 18

static void seg(int x, int y, int horiz)
{
    if (horiz)
        gfx_fill_rect(x, y, SEG_W, SEG_T, 240, 244, 255);
    else
        gfx_fill_rect(x, y, SEG_T, SEG_H, 240, 244, 255);
}

static void digit(int x, int y, int d, const int segs[10][7])
{
    if (segs[d][0]) seg(x + SEG_T / 2, y, 1);
    if (segs[d][1]) seg(x + SEG_W, y + SEG_T / 2, 0);
    if (segs[d][2]) seg(x + SEG_W, y + SEG_H / 2 + SEG_T / 2, 0);
    if (segs[d][3]) seg(x + SEG_T / 2, y + SEG_H + SEG_T, 1);
    if (segs[d][4]) seg(x, y + SEG_H / 2 + SEG_T / 2, 0);
    if (segs[d][5]) seg(x, y + SEG_T / 2, 0);
    if (segs[d][6]) seg(x + SEG_T / 2, y + (SEG_H + SEG_T) / 2, 1);
}

static const int SEG[10][7] = {
    {1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 0, 0, 0, 0},
    {1, 1, 0, 1, 1, 0, 1},
    {1, 1, 1, 1, 0, 0, 1},
    {0, 1, 1, 0, 0, 1, 1},
    {1, 0, 1, 1, 0, 1, 1},
    {1, 0, 1, 1, 1, 1, 1},
    {1, 1, 1, 0, 0, 0, 0},
    {1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 0, 1, 1},
};

static void two_digits(int x, int y, int value)
{
    digit(x, y, value / 10, SEG);
    digit(x + SEG_W + SEG_T * 2, y, value % 10, SEG);
}

void gfx_draw_clock(int hour, int minute, int second)
{
    int cx = ((int)gfx.width - (6 * (SEG_W + SEG_T * 2) + 2 * SEG_T)) / 2;
    int cy = ((int)gfx.height - (SEG_H + SEG_T)) / 2;

    two_digits(cx, cy, hour % 24);

    int dot_x = cx + 2 * (SEG_W + SEG_T * 2);
    gfx_fill_rect(dot_x, cy + SEG_H / 3, SEG_T, SEG_T, 120, 200, 255);
    gfx_fill_rect(dot_x, cy + 2 * SEG_H / 3, SEG_T, SEG_T, 120, 200, 255);

    two_digits(dot_x + SEG_T, cy, minute % 60);

    dot_x += SEG_W + SEG_T * 2 + SEG_T;
    if (second % 2 == 0) {
        gfx_fill_rect(dot_x, cy + SEG_H / 3, SEG_T, SEG_T, 120, 200, 255);
        gfx_fill_rect(dot_x, cy + 2 * SEG_H / 3, SEG_T, SEG_T, 120, 200, 255);
    }

    two_digits(dot_x + SEG_T, cy, second % 60);
}
