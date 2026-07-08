/* gdt.h — Global Descriptor Table.
 *
 * Sets up a flat memory model: kernel/user code and data segments that each
 * span the full 4 GiB address space. Segmentation is effectively bypassed so
 * that paging can do the real memory management. */
#ifndef GDT_H
#define GDT_H

void gdt_init(void);

#endif /* GDT_H */
