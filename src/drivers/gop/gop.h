#ifndef GOP_H
#define GOP_H

#include <stdint.h>
#include <limine.h>

typedef struct {
    uint32_t screen_width;
    uint32_t screen_height;

    uint32_t screen_bpp;
    uint32_t screen_pitch;

    uint32_t *lfb_address;
    uint32_t *back_buffer;
} lfb_t;

extern lfb_t g_lfb;

void init_lfb(struct limine_framebuffer *framebuffer);

void draw_pixel(uint32_t x, uint32_t y, uint32_t color);

void draw_char(int x, int y, char c, uint32_t color);
void draw_string(int x, int y, const char* s, uint32_t color);

void draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color);
void draw_rect_filled(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color);

void clear_screen(uint32_t color);
void swap_buffers();

#endif /* GOP_H */