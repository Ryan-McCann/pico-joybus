#ifndef JOYBUS_GC_PIO_H
#define JOYBUS_GC_PIO_H

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus_gc.pio.h"

typedef struct
{
    PIO pio;
    uint sm;
    uint pin;
    uint offset;
} JoybusGCPIO;

static inline void joybuspio_gc_init(JoybusGCPIO* jb, PIO pio, uint sm, uint pin)
{
    jb->pio = pio;
    jb->sm = sm;
    jb->pin = pin;

    jb->offset = pio_add_program(pio, &joybus_gc_program);

    joybus_gc_init(pio, sm, jb->offset, pin, clock_get_hz(clk_sys));
}

#endif
