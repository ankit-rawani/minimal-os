/* keyboard.h — PS/2 keyboard driver on IRQ1.
 *
 * The IRQ handler translates scancodes (honouring Shift and Caps Lock) into
 * ASCII and buffers them; keyboard_poll() drains that buffer. */
#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_init(void);
int  keyboard_poll(void);   /* next buffered char, or -1 if none */

#endif /* KEYBOARD_H */
