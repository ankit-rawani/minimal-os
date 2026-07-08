/* shell.h — a tiny interactive command shell.
 *
 * Reads lines from the PS/2 keyboard or the serial console and runs built-in
 * commands against the kernel's own subsystems. Never returns. */
#ifndef SHELL_H
#define SHELL_H

void shell_run(void);

#endif /* SHELL_H */
