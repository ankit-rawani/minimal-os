/* pmm.h — physical memory manager: a bitmap frame allocator.
 *
 * Divides physical RAM into 4 KiB frames and tracks each as free or used in a
 * bitmap. The usable regions come from the multiboot memory map; the kernel
 * image and the bitmap itself are reserved up front. */
#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include "multiboot.h"

#define PMM_FRAME_SIZE 4096

void     pmm_init(const struct multiboot_info *mbi);
uint32_t pmm_alloc_frame(void);          /* returns a physical address, or 0 */
void     pmm_free_frame(uint32_t addr);

uint32_t pmm_total_frames(void);
uint32_t pmm_used_frames(void);

#endif /* PMM_H */
