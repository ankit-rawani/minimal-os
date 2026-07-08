/* timer.h — Programmable Interval Timer (PIT) on IRQ0. */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void     timer_init(uint32_t frequency_hz);
uint32_t timer_ticks(void);

#endif /* TIMER_H */
