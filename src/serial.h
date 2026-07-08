/* serial.h — 16550 UART (COM1) driver.
 *
 * Used for logging: under QEMU `-serial stdio` this appears on the host
 * terminal, which makes the kernel observable in an automated boot test. */
#ifndef SERIAL_H
#define SERIAL_H

void serial_init(void);
void serial_putc(char c);
void serial_write(const char *s);
int  serial_getc_nonblock(void);   /* received byte, or -1 if none pending */

#endif /* SERIAL_H */
