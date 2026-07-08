# Architecture

This document covers the parts worth explaining beyond the source comments: the
boot handoff, the interrupt frame, and the memory layout.

## Execution environment

- **Target:** IA-32 (i686), 32-bit protected mode.
- **Toolchain:** host `gcc -m32` in freestanding mode (no cross compiler), GNU
  `as` for assembly, GNU `ld` with a custom linker script.
- **Machine:** QEMU `qemu-system-i386`, booted via the Multiboot `-kernel`
  interface with 64 MiB of RAM.

The kernel links at physical address **1 MiB** (`. = 1M` in `linker.ld`), the
conventional load address for Multiboot kernels, keeping clear of the low 640
KiB of real-mode/BIOS memory and the VGA framebuffer at `0xB8000`.

## Boot handoff

`boot.S` places the Multiboot 1 header (magic `0x1BADB002`) in its own
`.multiboot` section, which the linker script puts first so it falls inside the
required first 8 KiB. On entry the loader passes:

- `%eax` = `0x2BADB002`, confirming a Multiboot-compliant loader.
- `%ebx` = physical address of the Multiboot information structure (memory map,
  etc.).

The entry stub sets `%esp` to a 16 KiB stack reserved in `.bss`, pushes both
values, and calls `kernel_main(magic, mbi_addr)`.

## Interrupts

### Descriptor tables

The GDT (`gdt.c`) installs five descriptors — null, ring-0 code/data, ring-3
code/data — all spanning the full 4 GiB. Segmentation is flattened so paging
handles memory protection. `gdt_flush.S` loads the register and far-jumps to
reload `CS`.

The IDT (`idt.c`) fills all 256 entries. `isr.c` points vectors 0–31 at the CPU
exception stubs and 32–47 at the IRQ stubs, all as ring-0 interrupt gates
(`0x8E`).

### The common stub and register frame

Each vector has a tiny stub in `interrupt.S`. Exceptions that the CPU pushes an
error code for (8, 10–14, 17) are handled specially; every other vector pushes a
dummy `0` so the stack frame is identical in all cases. Each stub pushes the
vector number and jumps to a common tail that saves all registers with `pusha`,
saves the data segment, switches to the kernel data segment, and calls the C
handler with a pointer to the frame:

```
             higher addresses
   ss, useresp, eflags, cs, eip   <- pushed by the CPU on interrupt
   err_code, int_no               <- pushed by the per-vector stub
   eax, ecx, edx, ebx,            <- pusha
   esp, ebp, esi, edi
   ds                             <- saved segment  (registers_t* points here)
             lower addresses
```

`registers_t` in `isr.h` mirrors this exactly. CPU exceptions print the fault
name and halt; IRQs dispatch to a registered handler and then send the PIC an
end-of-interrupt.

### PIC and IRQs

The two 8259 PICs are remapped (`pic.c`) so IRQ0–15 arrive on vectors 32–47.
Without this, timer/keyboard IRQs would arrive on vectors 8–15 and be
indistinguishable from CPU exceptions like the double fault. Drivers call
`register_irq_handler(line, fn)`; the timer takes IRQ0 and the keyboard IRQ1.

## Memory management

### Physical frame allocator (`pmm.c`)

Physical RAM is split into 4 KiB frames tracked by a bitmap (1 bit/frame). The
bitmap is sized from the Multiboot `mem_upper` field and placed immediately
after the kernel image (the linker exports `kernel_end`). Initialisation marks
everything reserved, frees the regions the Multiboot memory map reports as
available, then re-reserves everything below the end of the bitmap so the BIOS
area, kernel, and bitmap itself are never handed out.

### Paging (`paging.c`)

A single page directory using 4 MiB pages (PSE) identity-maps the low 64 MiB
(virtual == physical). The sequence is: set `CR4.PSE`, load the directory into
`CR3`, set `CR0.PG`. 4 MiB pages keep the setup to one table with no second
level — the minimal way to put the CPU into paged mode.

### Kernel heap (`kheap.c`)

A bump allocator over a fixed 256 KiB arena: `kmalloc` advances a watermark,
with an optional 4 KiB-aligned variant. There is no `free` — enough for the
kernel's small, permanent boot-time allocations.

## Testing

`scripts/boot-test.sh` boots the kernel headless (`-display none`), captures the
serial log to a file, and greps for the milestone lines each subsystem prints —
including the timer-IRQ marker, which proves the whole interrupt path works end
to end. QEMU is killed after a few seconds since a healthy kernel idles on `hlt`
forever. The script exits non-zero if any milestone is missing, so it works as a
CI smoke test.
