/* boot.S — multiboot entry point.
 *
 * Declares the multiboot header so a multiboot-compliant loader (GRUB, or
 * `qemu-system-i386 -kernel`) recognises and loads the kernel. On entry the
 * loader leaves the multiboot magic in %eax and a pointer to the multiboot
 * information structure in %ebx; we hand both to kernel_main() as arguments.
 */

.set ALIGN,    1 << 0              /* align loaded modules on page boundaries */
.set MEMINFO,  1 << 1              /* ask the loader for a memory map         */
.set FLAGS,    ALIGN | MEMINFO
.set MAGIC,    0x1BADB002          /* multiboot 1 magic                       */
.set CHECKSUM, -(MAGIC + FLAGS)    /* header checksum must sum to zero        */

.section .multiboot
.align 4
    .long MAGIC
    .long FLAGS
    .long CHECKSUM

/* 16 KiB of stack. The System V ABI wants the stack 16-byte aligned. */
.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .text
.global _start
.type _start, @function
_start:
    mov $stack_top, %esp           /* set up the stack before touching C     */

    push %ebx                      /* arg 2: multiboot info pointer           */
    push %eax                      /* arg 1: multiboot magic                  */
    call kernel_main

    /* kernel_main should never return; if it does, hang the CPU. */
    cli
.hang:
    hlt
    jmp .hang
.size _start, . - _start
