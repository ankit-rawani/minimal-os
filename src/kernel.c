/* kernel.c — C entry point, reached from boot.S.
 *
 * Brings up the machine in order: output, segmentation, interrupts, physical
 * memory, paging, then the timer and keyboard drivers. Finishes with a short
 * self-check that exercises the allocators and waits for the timer IRQ before
 * dropping into an idle loop. */

#include <stdint.h>
#include "multiboot.h"
#include "console.h"
#include "gdt.h"
#include "idt.h"
#include "isr.h"
#include "pmm.h"
#include "paging.h"
#include "kheap.h"
#include "timer.h"
#include "keyboard.h"
#include "vga.h"
#include "shell.h"

static void banner(void) {
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    kputs("\n  minimal-os  --  a tiny x86 kernel in C and assembly\n");
    kputs("  ==================================================\n\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
}

/* Exercise the physical frame allocator and the kernel heap so the boot log
   shows memory management actually working. */
static void memory_selfcheck(void) {
    uint32_t f1 = pmm_alloc_frame();
    uint32_t f2 = pmm_alloc_frame();
    kprintf("[pmm]  allocated frames at %p and %p\n", f1, f2);
    pmm_free_frame(f2);
    kprintf("[pmm]  freed one; %u/%u frames now in use\n",
            pmm_used_frames(), pmm_total_frames());

    char *msg = (char *)kmalloc(16);
    if (msg) {
        const char *src = "heap-ok";
        for (int i = 0; i < 8; i++)
            msg[i] = src[i];
        kprintf("[heap] kmalloc(16) -> %p holds \"%s\" (%u bytes used)\n",
                msg, msg, (uint32_t)kheap_used());
    }
}

void kernel_main(uint32_t magic, uint32_t mbi_addr) {
    console_init();
    banner();

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
        kprintf("[boot] warning: unexpected multiboot magic %p\n", magic);
    else
        kputs("[boot] multiboot magic verified\n");

    gdt_init();
    kputs("[gdt]  flat segments loaded\n");

    idt_init();
    isr_install();
    kputs("[idt]  256 gates installed, PIC remapped to 32-47\n");

    pmm_init((const struct multiboot_info *)mbi_addr);
    paging_init();
    memory_selfcheck();

    timer_init(100);      /* 100 Hz */
    keyboard_init();
    kputs("[irq]  timer (IRQ0) and keyboard (IRQ1) registered\n");

    __asm__ volatile("sti");
    kputs("\n[boot] interrupts enabled. Waiting for the timer...\n");
    kputs("[boot] an interactive shell starts once boot completes.\n\n");

    /* Block on HLT until the timer has clearly been firing (~1 second at
       100 Hz). Each HLT wakes on the next interrupt. */
    while (timer_ticks() < 101)
        __asm__ volatile("hlt");

    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    kprintf("[boot] boot complete: %u timer ticks elapsed.\n", timer_ticks());
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    shell_run();   /* hand off to the interactive shell; never returns */
}
