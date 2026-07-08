#include "console.h"
#include "vga.h"
#include "serial.h"
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

void console_init(void) {
    serial_init();
    vga_init();
}

void kputc(char c) {
    vga_putc(c);
    serial_putc(c == '\n' ? '\n' : c);
    if (c == '\n')
        serial_putc('\r');  /* keep host terminals happy on serial */
}

void kputs(const char *s) {
    for (size_t i = 0; s[i]; i++)
        kputc(s[i]);
}

static void print_uint(unsigned int value, unsigned int base, int uppercase) {
    static const char *lower = "0123456789abcdef";
    static const char *upper = "0123456789ABCDEF";
    const char *digits = uppercase ? upper : lower;
    char buf[32];
    int i = 0;

    if (value == 0) {
        kputc('0');
        return;
    }
    while (value > 0) {
        buf[i++] = digits[value % base];
        value /= base;
    }
    while (i > 0)
        kputc(buf[--i]);
}

static void print_int(int value) {
    if (value < 0) {
        kputc('-');
        print_uint((unsigned int)(-value), 10, 0);
    } else {
        print_uint((unsigned int)value, 10, 0);
    }
}

void kprintf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    for (size_t i = 0; fmt[i]; i++) {
        if (fmt[i] != '%') {
            kputc(fmt[i]);
            continue;
        }
        switch (fmt[++i]) {
        case 's': kputs(va_arg(args, const char *)); break;
        case 'c': kputc((char)va_arg(args, int)); break;
        case 'd': print_int(va_arg(args, int)); break;
        case 'u': print_uint(va_arg(args, unsigned int), 10, 0); break;
        case 'x': print_uint(va_arg(args, unsigned int), 16, 0); break;
        case 'p':
            kputs("0x");
            print_uint(va_arg(args, unsigned int), 16, 0);
            break;
        case '%': kputc('%'); break;
        default:  kputc('%'); kputc(fmt[i]); break;
        }
    }
    va_end(args);
}
