#include "keyboard.h"
#include "isr.h"
#include "io.h"

#define KBD_DATA_PORT 0x60
#define KBD_BUF_SIZE  128   /* power of two not required; small ring buffer */

/* US QWERTY scancode set 1, make codes only. Index is the scancode; value is
   the ASCII character when no modifier is held (0 = ignore). */
static const char scancode_map[128] = {
    0,   0,   '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'','`', 0,   '\\','z',
    'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,   ' ',
};

/* Same layout, but the character produced while Shift is held. */
static const char scancode_map_shift[128] = {
    0,   0,   '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,   '|', 'Z',
    'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,   '*', 0,   ' ',
};

/* Single-producer (IRQ1) / single-consumer (shell) ring buffer. */
static volatile char    ring[KBD_BUF_SIZE];
static volatile uint8_t ring_head;   /* written by IRQ  */
static volatile uint8_t ring_tail;   /* written by shell */

static int  shift_down;
static int  caps_lock;

static void ring_push(char c) {
    uint8_t next = (uint8_t)((ring_head + 1) % KBD_BUF_SIZE);
    if (next == ring_tail)
        return;              /* buffer full — drop the keystroke */
    ring[ring_head] = c;
    ring_head = next;
}

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    uint8_t scancode = inb(KBD_DATA_PORT);

    switch (scancode) {
    case 0x2A: case 0x36: shift_down = 1; return;   /* shift make  */
    case 0xAA: case 0xB6: shift_down = 0; return;   /* shift break */
    case 0x3A: caps_lock ^= 1; return;              /* caps lock toggles */
    }

    if (scancode & 0x80)
        return;              /* any other break code — ignore */

    char c = (shift_down ? scancode_map_shift : scancode_map)[scancode & 0x7F];

    /* Caps Lock only affects letters, and inverts the shift decision for them. */
    if (caps_lock) {
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c >= 'A' && c <= 'Z') c += 32;
    }

    if (c)
        ring_push(c);
}

/* Non-blocking: return the next buffered character, or -1 if none. Must be
   called with interrupts enabled (the shell context); briefly masks them to
   dequeue atomically against IRQ1. */
int keyboard_poll(void) {
    int c = -1;
    __asm__ volatile("cli");
    if (ring_tail != ring_head) {
        c = (unsigned char)ring[ring_tail];
        ring_tail = (uint8_t)((ring_tail + 1) % KBD_BUF_SIZE);
    }
    __asm__ volatile("sti");
    return c;
}

void keyboard_init(void) {
    register_irq_handler(1, keyboard_callback);
}
