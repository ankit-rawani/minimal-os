/* idt_load.S — load the IDT register.
 * void idt_load(uint32_t idt_ptr_addr); */
.section .text
.global idt_load
.type idt_load, @function
idt_load:
    mov 4(%esp), %eax
    lidt (%eax)
    ret
.size idt_load, . - idt_load
