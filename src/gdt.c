#include "gdt.h"
#include <stdint.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#define GDT_ENTRIES 5
static struct gdt_entry gdt[GDT_ENTRIES];
static struct gdt_ptr   gdt_ptr;

/* Defined in gdt_flush.S: loads the GDT register and reloads the segment
   selectors so the new descriptors take effect. */
extern void gdt_flush(uint32_t gdt_ptr_addr);

static void gdt_set_entry(int i, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t gran) {
    gdt[i].base_low    = base & 0xFFFF;
    gdt[i].base_mid    = (base >> 16) & 0xFF;
    gdt[i].base_high   = (base >> 24) & 0xFF;
    gdt[i].limit_low   = limit & 0xFFFF;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[i].access      = access;
}

void gdt_init(void) {
    gdt_ptr.limit = sizeof(gdt) - 1;
    gdt_ptr.base  = (uint32_t)&gdt;

    /* access byte: present | ring | type | rw ; gran: 4 KiB pages, 32-bit */
    gdt_set_entry(0, 0, 0, 0, 0);                 /* null descriptor        */
    gdt_set_entry(1, 0, 0xFFFFF, 0x9A, 0xCF);     /* kernel code (ring 0)   */
    gdt_set_entry(2, 0, 0xFFFFF, 0x92, 0xCF);     /* kernel data (ring 0)   */
    gdt_set_entry(3, 0, 0xFFFFF, 0xFA, 0xCF);     /* user code   (ring 3)   */
    gdt_set_entry(4, 0, 0xFFFFF, 0xF2, 0xCF);     /* user data   (ring 3)   */

    gdt_flush((uint32_t)&gdt_ptr);
}
