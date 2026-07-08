#include "kheap.h"
#include <stdint.h>

#define KHEAP_SIZE (256 * 1024)   /* 256 KiB arena */

static uint8_t arena[KHEAP_SIZE] __attribute__((aligned(4096)));
static size_t  offset;

static void *bump(size_t size, size_t align) {
    size_t aligned = (offset + (align - 1)) & ~(align - 1);
    if (aligned + size > KHEAP_SIZE)
        return NULL;  /* arena exhausted */
    offset = aligned + size;
    return &arena[aligned];
}

void *kmalloc(size_t size) {
    return bump(size, 4);
}

void *kmalloc_aligned(size_t size) {
    return bump(size, 4096);
}

size_t kheap_used(void) {
    return offset;
}
