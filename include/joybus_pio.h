#ifndef JOYBUS_PIO_H
#define JOYBUS_PIO_H

#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "joybus.pio.h"

typedef struct
{
    PIO pio;
    uint sm;
    uint pin;
    uint offset;
} JoybusPIO;

static inline void joybuspio_init(JoybusPIO* jb, PIO pio, uint sm, uint pin)
{
    jb->pio = pio;
    jb->sm = sm;
    jb->pin = pin;
    
    jb->offset = pio_add_program(pio, &joybus_program);
}

#endif
