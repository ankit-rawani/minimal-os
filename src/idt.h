/* idt.h — Interrupt Descriptor Table. */
#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* Install one of the 256 IDT gates. `selector` is the code segment (0x08 for
   the kernel), `flags` the type/attribute byte (0x8E for a ring-0 interrupt
   gate). */
void idt_set_gate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags);
void idt_init(void);

#endif /* IDT_H */
