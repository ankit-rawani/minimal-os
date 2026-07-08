/* kheap.h — minimal kernel heap.
 *
 * A bump ("watermark") allocator over a fixed arena: allocation advances a
 * pointer, there is no free(). It is enough for the kernel's small, permanent
 * boot-time allocations. */
#ifndef KHEAP_H
#define KHEAP_H

#include <stddef.h>

void  *kmalloc(size_t size);           /* 4-byte aligned */
void  *kmalloc_aligned(size_t size);   /* 4 KiB (page) aligned */
size_t kheap_used(void);

#endif /* KHEAP_H */
