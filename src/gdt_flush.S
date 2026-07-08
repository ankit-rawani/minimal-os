/* gdt_flush.S — load the GDT and reload segment registers.
 * void gdt_flush(uint32_t gdt_ptr_addr); */
.section .text
.global gdt_flush
.type gdt_flush, @function
gdt_flush:
    mov 4(%esp), %eax     /* pointer to the gdt_ptr struct */
    lgdt (%eax)

    mov $0x10, %ax        /* 0x10 = kernel data segment selector */
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    ljmp $0x08, $.reload_cs   /* 0x08 = kernel code selector; far jump reloads CS */
.reload_cs:
    ret
.size gdt_flush, . - gdt_flush
