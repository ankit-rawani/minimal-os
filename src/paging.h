/* paging.h — enable 32-bit paging with 4 MiB pages.
 *
 * Identity-maps the low physical memory (virtual == physical) using large
 * pages, loads CR3, and turns on the paging bit in CR0. Minimal by design:
 * enough to switch the CPU into paged mode without relocating the kernel. */
#ifndef PAGING_H
#define PAGING_H

void paging_init(void);

#endif /* PAGING_H */
