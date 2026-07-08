#include "serial.h"
#include "io.h"
#include <stddef.h>

#define COM1 0x3F8

void serial_init(void) {
    outb(COM1 + 1, 0x00);  /* disable interrupts                         */
    outb(COM1 + 3, 0x80);  /* enable DLAB to set the baud divisor        */
    outb(COM1 + 0, 0x03);  /* divisor low  byte: 3 => 38400 baud         */
    outb(COM1 + 1, 0x00);  /* divisor high byte                          */
    outb(COM1 + 3, 0x03);  /* 8 bits, no parity, one stop bit            */
    outb(COM1 + 2, 0xC7);  /* enable + clear FIFO, 14-byte threshold     */
    outb(COM1 + 4, 0x0B);  /* IRQs enabled, RTS/DSR set                  */
}

static int serial_tx_empty(void) {
    return inb(COM1 + 5) & 0x20;  /* line status: transmit holding empty */
}

void serial_putc(char c) {
    while (!serial_tx_empty())
        ;
    outb(COM1, (uint8_t)c);
}

void serial_write(const char *s) {
    for (size_t i = 0; s[i]; i++) {
        if (s[i] == '\n')
            serial_putc('\r');
        serial_putc(s[i]);
    }
}

/* Non-blocking receive: return a byte from COM1, or -1 if none pending. Lets
   the shell be driven over the serial console (and from the boot test). */
int serial_getc_nonblock(void) {
    if (!(inb(COM1 + 5) & 0x01))   /* line status: data ready */
        return -1;
    return inb(COM1);
}
