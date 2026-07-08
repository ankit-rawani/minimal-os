/* multiboot.h — the pieces of the Multiboot 1 information structure the kernel
 * actually reads: the memory map the boot loader hands us. */
#ifndef MULTIBOOT_H
#define MULTIBOOT_H

#include <stdint.h>

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

#define MULTIBOOT_FLAG_MEM  (1 << 0)   /* mem_lower / mem_upper valid */
#define MULTIBOOT_FLAG_MMAP (1 << 6)   /* mmap_length / mmap_addr valid */

#define MULTIBOOT_MEMORY_AVAILABLE 1

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;      /* KiB of memory above 1 MiB */
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
} __attribute__((packed));

struct multiboot_mmap_entry {
    uint32_t size;           /* size of this entry, not counting `size` itself */
    uint64_t addr;
    uint64_t len;
    uint32_t type;           /* MULTIBOOT_MEMORY_AVAILABLE == usable RAM */
} __attribute__((packed));

#endif /* MULTIBOOT_H */
