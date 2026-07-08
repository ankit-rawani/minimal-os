/* Link the kernel as a flat multiboot binary loaded at 1 MiB (the conventional
   load address GRUB/QEMU use for multiboot kernels). The .multiboot header must
   sit within the first 8 KiB of the image so the boot loader can find it. */
ENTRY(_start)

SECTIONS
{
    . = 1M;

    .text BLOCK(4K) : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    }

    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    }

    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }

    /* First address past the kernel image; the physical memory manager marks
       everything below this as reserved so it never hands out kernel memory. */
    kernel_end = .;
}
