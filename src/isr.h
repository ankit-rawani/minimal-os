/* isr.h — interrupt service routines and IRQ dispatch.
 *
 * registers_t mirrors, field for field, the stack frame built by the assembly
 * stubs in interrupt.S. Drivers register a callback per IRQ line with
 * register_irq_handler(). */
#ifndef ISR_H
#define ISR_H

#include <stdint.h>

typedef struct registers {
    uint32_t ds;                                     /* saved data segment    */
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; /* pusha                 */
    uint32_t int_no, err_code;                       /* pushed by the stubs   */
    uint32_t eip, cs, eflags, useresp, ss;           /* pushed by the CPU     */
} registers_t;

typedef void (*irq_handler_t)(registers_t *);

/* IRQ lines are delivered on vectors 32-47. */
#define IRQ0  32
#define IRQ1  33

void isr_install(void);                    /* wire vectors 0-47 into the IDT  */
void register_irq_handler(uint8_t irq, irq_handler_t handler);

#endif /* ISR_H */
