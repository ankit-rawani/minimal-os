#include "timer.h"
#include "isr.h"
#include "io.h"
#include "console.h"

#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_BASE_HZ  1193182u   /* PIT input clock frequency */

static volatile uint32_t ticks;

static void timer_callback(registers_t *regs) {
    (void)regs;
    ticks++;
    /* Emit a couple of markers so an automated boot test can confirm the
       timer IRQ is firing, without flooding the log forever. */
    if (ticks == 1)
        kputs("[timer] IRQ0 fired: PIT is ticking\n");
    if (ticks == 100)
        kputs("[timer] reached 100 ticks\n");
}

void timer_init(uint32_t frequency_hz) {
    register_irq_handler(0, timer_callback);

    uint32_t divisor = PIT_BASE_HZ / frequency_hz;
    outb(PIT_COMMAND, 0x36);                       /* channel 0, lo/hi, mode 3 */
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));
}

uint32_t timer_ticks(void) {
    return ticks;
}
