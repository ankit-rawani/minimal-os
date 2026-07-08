#include "idt.h"
#include "string.h"
#include <stdint.h>

struct idt_entry {
    uint16_t base_low;    /* handler address bits 0-15  */
    uint16_t selector;    /* code segment selector      */
    uint8_t  always0;
    uint8_t  flags;       /* type and attributes        */
    uint16_t base_high;   /* handler address bits 16-31 */
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#define IDT_ENTRIES 256
static struct idt_entry idt[IDT_ENTRIES];
static struct idt_ptr   idt_ptr;

extern void idt_load(uint32_t idt_ptr_addr);

void idt_set_gate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags) {
    idt[num].base_low  = handler & 0xFFFF;
    idt[num].base_high = (handler >> 16) & 0xFFFF;
    idt[num].selector  = selector;
    idt[num].always0   = 0;
    idt[num].flags     = flags;
}

void idt_init(void) {
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base  = (uint32_t)&idt;
    memset(&idt, 0, sizeof(idt));
    idt_load((uint32_t)&idt_ptr);
}
