#include "pmm.h"
#include "console.h"
#include "string.h"

/* Placed by the linker script at the very end of the kernel image. */
extern uint8_t kernel_end;

static uint32_t *bitmap;         /* one bit per frame: 1 = used, 0 = free */
static uint32_t  total_frames;
static uint32_t  used_frames;

static inline void bitmap_set(uint32_t frame)   { bitmap[frame >> 5] |=  (1u << (frame & 31)); }
static inline void bitmap_clear(uint32_t frame) { bitmap[frame >> 5] &= ~(1u << (frame & 31)); }
static inline int  bitmap_test(uint32_t frame)  { return bitmap[frame >> 5] & (1u << (frame & 31)); }

static inline uint32_t align_up(uint32_t x, uint32_t a) {
    return (x + a - 1) & ~(a - 1);
}

void pmm_init(const struct multiboot_info *mbi) {
    /* Size the frame table from the reported amount of upper memory. */
    uint32_t mem_upper_bytes = 0;
    if (mbi->flags & MULTIBOOT_FLAG_MEM)
        mem_upper_bytes = mbi->mem_upper * 1024;

    uint32_t max_addr = 0x100000 + mem_upper_bytes;   /* 1 MiB + upper memory */
    total_frames = max_addr / PMM_FRAME_SIZE;

    /* Put the bitmap immediately after the kernel, page-aligned. */
    bitmap = (uint32_t *)align_up((uint32_t)&kernel_end, PMM_FRAME_SIZE);
    uint32_t bitmap_bytes = align_up(total_frames / 8, PMM_FRAME_SIZE);

    /* Start with everything reserved, then free what the loader marks usable. */
    memset(bitmap, 0xFF, bitmap_bytes);
    used_frames = total_frames;

    if (mbi->flags & MULTIBOOT_FLAG_MMAP) {
        uint32_t offset = 0;
        while (offset < mbi->mmap_length) {
            const struct multiboot_mmap_entry *e =
                (const struct multiboot_mmap_entry *)(mbi->mmap_addr + offset);

            if (e->type == MULTIBOOT_MEMORY_AVAILABLE) {
                uint32_t start = (uint32_t)e->addr;
                uint32_t end   = (uint32_t)(e->addr + e->len);
                for (uint32_t a = align_up(start, PMM_FRAME_SIZE);
                     a + PMM_FRAME_SIZE <= end; a += PMM_FRAME_SIZE) {
                    uint32_t frame = a / PMM_FRAME_SIZE;
                    if (frame < total_frames && bitmap_test(frame)) {
                        bitmap_clear(frame);
                        used_frames--;
                    }
                }
            }
            offset += e->size + sizeof(e->size);
        }
    }

    /* Reserve everything below the end of the bitmap: real-mode/BIOS area,
       the kernel image, and the bitmap itself must never be handed out. */
    uint32_t reserved_end = (uint32_t)bitmap + bitmap_bytes;
    for (uint32_t a = 0; a < reserved_end; a += PMM_FRAME_SIZE) {
        uint32_t frame = a / PMM_FRAME_SIZE;
        if (frame < total_frames && !bitmap_test(frame)) {
            bitmap_set(frame);
            used_frames++;
        }
    }

    kprintf("[pmm]  %u frames total (%u MiB), %u reserved at boot\n",
            total_frames, (total_frames * PMM_FRAME_SIZE) >> 20, used_frames);
}

uint32_t pmm_alloc_frame(void) {
    for (uint32_t frame = 0; frame < total_frames; frame++) {
        if (!bitmap_test(frame)) {
            bitmap_set(frame);
            used_frames++;
            return frame * PMM_FRAME_SIZE;
        }
    }
    return 0;  /* out of physical memory */
}

void pmm_free_frame(uint32_t addr) {
    uint32_t frame = addr / PMM_FRAME_SIZE;
    if (frame < total_frames && bitmap_test(frame)) {
        bitmap_clear(frame);
        used_frames--;
    }
}

uint32_t pmm_total_frames(void) { return total_frames; }
uint32_t pmm_used_frames(void)  { return used_frames;  }
