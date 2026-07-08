#include "keyboard.h"
#include "isr.h"
#include "io.h"
#include "console.h"

#define KBD_DATA_PORT 0x60

/* US QWERTY scancode set 1, make codes only, for the printable keys. Index is
   the scancode; value is the ASCII character (0 = ignore). */
static const char scancode_map[128] = {
    0,   0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'','`', 0,   '\\','z',
    'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,   ' ',
};

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    uint8_t scancode = inb(KBD_DATA_PORT);

    if (scancode & 0x80)
        return;  /* key release (break code) — ignore */

    char c = scancode_map[scancode & 0x7F];
    if (c)
        kputc(c);
}

void keyboard_init(void) {
    register_irq_handler(1, keyboard_callback);
}
