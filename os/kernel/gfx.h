#pragma once

#include <stdint.h>

typedef struct {
    uint64_t lfb;
    uint32_t width;
    uint32_t height;
    uint32_t bpp;
    uint32_t pitch;
} gfx_info_t;

int gfx_init(void);
void gfx_putpixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
void gfx_fill_rect(int x, int y, int w, int h, uint8_t r, uint8_t g, uint8_t b);
void gfx_wallpaper(void);
void gfx_panel(int x, int y, int w, int h);
void gfx_draw_clock(int hour, int minute, int second);
