# minimal-os

A small 32-bit x86 operating system kernel written from scratch in C and
assembly, built to work through the core concepts of low-level systems
programming: booting, hardware I/O, interrupt handling, and memory management.
It boots as a [Multiboot](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html)
kernel under QEMU with no bootloader of its own.

```
  minimal-os  --  a tiny x86 kernel in C and assembly
  ==================================================

[boot] multiboot magic verified
[gdt]  flat segments loaded
[idt]  256 gates installed, PIC remapped to 32-47
[pmm]  16352 frames total (63 MiB), 333 reserved at boot
[paging] enabled: identity-mapped low 64 MiB with 4 MiB pages
[pmm]  allocated frames at 0x14d000 and 0x14e000
[pmm]  freed one; 334/16352 frames now in use
[heap] kmalloc(16) -> 0x106000 holds "heap-ok" (16 bytes used)
[irq]  timer (IRQ0) and keyboard (IRQ1) registered
[timer] IRQ0 fired: PIT is ticking

[boot] interrupts enabled. Waiting for the timer...
[boot] an interactive shell starts once boot completes.
[timer] reached 100 ticks
[boot] boot complete: 101 timer ticks elapsed.

interactive shell ready. type 'help'.
minimal-os> mem
frames: 334/16352 used, 64072 KiB free
heap:   16 bytes used
minimal-os>
```

## Features

**Boot & output**
- Multiboot 1 header; loads directly via `qemu-system-i386 -kernel`.
- 80×25 VGA text-mode driver with scrolling.
- 16550 UART (COM1) serial driver, used as a log sink for automated testing.
- A small `kprintf` supporting `%s %c %d %u %x %p`.

**Interrupt handling**
- Global Descriptor Table with a flat kernel/user segment model.
- Interrupt Descriptor Table with all 256 gates; handlers for the 32 CPU
  exceptions (which print the fault and halt).
- 8259 PIC remapped so hardware IRQs land on vectors 32–47 instead of colliding
  with the exception vectors.
- Interrupt-driven **PIT timer** (IRQ0, 100 Hz) and **PS/2 keyboard** (IRQ1,
  with Shift/Caps Lock and a buffered scancode→ASCII translation).

**Interactive shell**
- A small command shell reads lines from either the keyboard or the serial
  port, so it works both in the QEMU window and over `-serial stdio`.
- Line editing with backspace and a blinking hardware cursor.
- Built-ins that exercise the kernel's own subsystems: `help`, `clear`, `mem`,
  `uptime`, `echo`, `reboot`.

**Memory management**
- Physical memory manager: a bitmap frame allocator built from the Multiboot
  memory map, with `pmm_alloc_frame` / `pmm_free_frame`.
- Paging enabled with 4 MiB pages (PSE), identity-mapping low memory.
- A minimal bump-allocator kernel heap (`kmalloc`).

## Building and running

Requires a 32-bit-capable GCC, GNU `ld`, and QEMU. On Debian/Ubuntu:

```bash
sudo apt install build-essential gcc-multilib qemu-system-x86
```

```bash
make        # build build/minimal-os.bin
make run    # boot in QEMU (serial mirrored to your terminal)
make test   # headless boot test: asserts the kernel hit every milestone
make clean
```

`make run` opens a QEMU window and drops you at the `minimal-os>` shell prompt
once boot finishes; type `help` to list commands. The shell is also live on the
serial terminal, so you can drive it straight from the console `make run` runs in.

## How it boots

1. **`boot.S`** exposes the Multiboot header. QEMU loads the kernel at 1 MiB,
   sets up the stack, and calls `kernel_main` with the Multiboot magic and info
   pointer.
2. **`kernel_main`** (`kernel.c`) brings subsystems up in dependency order:
   console → GDT → IDT + ISRs + PIC → physical memory → paging → timer +
   keyboard → `sti`.
3. It runs a short self-check (allocate/free a frame, `kmalloc` a string), waits
   on `hlt` until the timer IRQ has clearly been firing, then hands off to the
   interactive shell (`shell.c`).

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the register-frame layout,
the memory map, and per-module detail.

## Project layout

```
src/
  boot.S            Multiboot header + entry point
  kernel.c          C entry point and boot sequence
  vga.c  serial.c   text-mode + serial output
  console.c         unified output and kprintf
  gdt.c  gdt_flush.S    Global Descriptor Table
  idt.c  idt_load.S     Interrupt Descriptor Table
  isr.c  interrupt.S    exception/IRQ stubs and C dispatch
  pic.c             8259 PIC remap
  timer.c keyboard.c    IRQ-driven drivers
  shell.c           interactive command shell
  pmm.c             physical frame allocator
  paging.c          paging (4 MiB pages)
  kheap.c           bump-allocator kernel heap
  string.c          freestanding mem*/strlen
linker.ld           1 MiB load address, section layout
scripts/boot-test.sh   headless QEMU boot test
```

## Scope and limitations

Deliberately minimal — it demonstrates the fundamentals rather than aiming to be
a usable OS. There is no scheduler, no user mode, no system calls, and no
filesystem; the heap allocator does not free, and paging uses a fixed identity
map. These are the natural next steps rather than existing features.

## License

MIT — see [LICENSE](LICENSE).
