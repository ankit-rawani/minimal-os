#include "pic.h"
#include "io.h"

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1
#define PIC_EOI   0x20

#define ICW1_INIT 0x11  /* initialise + expect ICW4 */
#define ICW4_8086 0x01  /* 8086/88 mode              */

void pic_remap(void) {
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);

    outb(PIC1_CMD, ICW1_INIT); io_wait();
    outb(PIC2_CMD, ICW1_INIT); io_wait();
    outb(PIC1_DATA, 0x20);     io_wait();  /* master offset -> vector 32 */
    outb(PIC2_DATA, 0x28);     io_wait();  /* slave  offset -> vector 40 */
    outb(PIC1_DATA, 0x04);     io_wait();  /* tell master slave is on IRQ2 */
    outb(PIC2_DATA, 0x02);     io_wait();  /* tell slave its cascade identity */
    outb(PIC1_DATA, ICW4_8086); io_wait();
    outb(PIC2_DATA, ICW4_8086); io_wait();

    outb(PIC1_DATA, mask1);    /* restore saved masks */
    outb(PIC2_DATA, mask2);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8)
        outb(PIC2_CMD, PIC_EOI);
    outb(PIC1_CMD, PIC_EOI);
}
