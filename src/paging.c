#include "paging.h"
#include "console.h"
#include <stdint.h>

/* Identity-map this many 4 MiB pages = the low 64 MiB of physical memory.
   The run target boots QEMU with 64 MiB, so this covers all of RAM. */
#define IDENTITY_MAPPED_PAGES 16

/* Page directory using 4 MiB pages (PSE). Must be page-aligned. */
static uint32_t page_directory[1024] __attribute__((aligned(4096)));

#define PDE_PRESENT   0x001
#define PDE_WRITABLE  0x002
#define PDE_PAGE_SIZE 0x080   /* PS bit: this entry maps a single 4 MiB page */

void paging_init(void) {
    for (int i = 0; i < 1024; i++)
        page_directory[i] = 0;  /* not present */

    for (int i = 0; i < IDENTITY_MAPPED_PAGES; i++)
        page_directory[i] = (i * 0x400000) | PDE_PRESENT | PDE_WRITABLE | PDE_PAGE_SIZE;

    /* Enable 4 MiB pages (CR4.PSE), install the directory (CR3), then turn on
       paging (CR0.PG). */
    __asm__ volatile(
        "mov %%cr4, %%eax\n\t"
        "or  $0x00000010, %%eax\n\t"   /* CR4.PSE */
        "mov %%eax, %%cr4\n\t"
        "mov %0, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "or  $0x80000000, %%eax\n\t"   /* CR0.PG */
        "mov %%eax, %%cr0\n\t"
        :
        : "r"(page_directory)
        : "eax");

    kprintf("[paging] enabled: identity-mapped low %u MiB with 4 MiB pages\n",
            IDENTITY_MAPPED_PAGES * 4);
}
