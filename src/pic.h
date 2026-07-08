/* pic.h — 8259 Programmable Interrupt Controller. */
#ifndef PIC_H
#define PIC_H

#include <stdint.h>

/* Remap the master/slave PICs so hardware IRQs 0-15 arrive on interrupt
   vectors 32-47 instead of colliding with the CPU exception vectors 0-31. */
void pic_remap(void);

/* Signal end-of-interrupt so the PIC will deliver further IRQs. */
void pic_send_eoi(uint8_t irq);

#endif /* PIC_H */
