#include "vga.h"
#include "string.h"
#include "io.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((uint16_t *)0xB8000)

static size_t   row;
static size_t   col;
static uint8_t  color;
static uint16_t *buffer;

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return fg | (bg << 4);
}

static inline uint16_t vga_entry(char c, uint8_t col_attr) {
    return (uint16_t)c | ((uint16_t)col_attr << 8);
}

/* Move the blinking hardware cursor to (row, col) via the CRTC registers. */
static void vga_update_cursor(void) {
    uint16_t pos = (uint16_t)(row * VGA_WIDTH + col);
    outb(0x3D4, 0x0F); outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E); outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            buffer[y * VGA_WIDTH + x] = vga_entry(' ', color);
    row = 0;
    col = 0;
    vga_update_cursor();
}

void vga_init(void) {
    buffer = VGA_MEMORY;
    color  = vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_clear();
}

void vga_set_color(enum vga_color fg, enum vga_color bg) {
    color = vga_entry_color(fg, bg);
}

/* Scroll the screen up by one line when the cursor runs off the bottom. */
static void vga_scroll(void) {
    memmove(buffer, buffer + VGA_WIDTH,
            (VGA_HEIGHT - 1) * VGA_WIDTH * sizeof(uint16_t));
    for (size_t x = 0; x < VGA_WIDTH; x++)
        buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', color);
    row = VGA_HEIGHT - 1;
}

void vga_putc(char c) {
    switch (c) {
    case '\n':
        col = 0;
        if (++row == VGA_HEIGHT)
            vga_scroll();
        break;
    case '\r':
        col = 0;
        break;
    case '\b':                       /* move cursor left one cell */
        if (col > 0)
            col--;
        else if (row > 0)
            row--, col = VGA_WIDTH - 1;
        break;
    default:
        buffer[row * VGA_WIDTH + col] = vga_entry(c, color);
        if (++col == VGA_WIDTH) {
            col = 0;
            if (++row == VGA_HEIGHT)
                vga_scroll();
        }
    }
    vga_update_cursor();
}

void vga_write(const char *s) {
    for (size_t i = 0; s[i]; i++)
        vga_putc(s[i]);
}
