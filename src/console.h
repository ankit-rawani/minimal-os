/* console.h — unified kernel output over VGA text mode and the serial port,
 * plus a tiny formatted printer. Supports %s %c %d %u %x %p and %%. */
#ifndef CONSOLE_H
#define CONSOLE_H

void console_init(void);
void kputc(char c);
void kputs(const char *s);
void kprintf(const char *fmt, ...);

#endif /* CONSOLE_H */
